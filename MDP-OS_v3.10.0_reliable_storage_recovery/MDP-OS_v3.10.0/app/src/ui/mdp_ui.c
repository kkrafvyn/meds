#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_display.h"
#include "mdp/mdp_display_power.h"
#include "mdp/mdp_ui.h"
#include "mdp/mdp_waveform_view.h"

LOG_MODULE_REGISTER(mdp_ui, LOG_LEVEL_INF);

static struct k_spinlock ui_state_lock;
static struct mdp_ui_alarm_state current_alarm;
static struct mdp_ui_alarm_policy alarm_policy = {
    .wake_all_displays = true,
    .use_dedicated_display_route = true,
    .color_independent_presentation = true,
};
static enum mdp_ui_product_layout current_layout = MDP_UI_LAYOUT_ENGINEERING;
static struct mdp_ui_accessibility accessibility = {
    .high_contrast = false,
    .large_text = false,
    .reduced_motion = true,
    .color_independent_alarms = true,
    .font_scale_percent = 100U,
    .minimum_touch_target_px = 44U,
};

#if defined(CONFIG_MDP_UI_LVGL)
#include <lvgl.h>
#include <lvgl_zephyr.h>

static bool ui_ready;
static lv_obj_t *status_screen;
#if defined(CONFIG_MDP_UI_WAVEFORM)
static lv_obj_t *waveform_screen;
#endif
static lv_obj_t *profile_label;
static lv_obj_t *sensor_label;
static lv_obj_t *network_label;
static lv_obj_t *alarm_label;
static lv_obj_t *footnote_label;
static lv_obj_t *display_label;
static lv_obj_t *layout_label;
static lv_obj_t *metrics_container;
static lv_obj_t *sensor_card;
static lv_obj_t *network_card;
static lv_obj_t *alarm_card;
#if defined(CONFIG_MDP_UI_WAVEFORM)
static lv_obj_t *waveform_chart;
static lv_obj_t *waveform_meta_label;
#endif
static lv_obj_t *alarm_overlay;
static lv_obj_t *alarm_title_label;
static lv_obj_t *alarm_detail_label;
#if defined(CONFIG_MDP_UI_WAVEFORM)
static lv_chart_series_t *waveform_series;
static enum mdp_waveform_channel selected_waveform = MDP_WAVEFORM_ECG_II;
#endif

#if defined(CONFIG_MDP_UI_WAVEFORM)
static struct k_work_delayable waveform_refresh_work;
static bool waveform_work_initialized;
#endif

static const char *layout_name(enum mdp_ui_product_layout layout)
{
    switch (layout) {
    case MDP_UI_LAYOUT_PATIENT_MONITOR: return "Patient monitor layout template";
    case MDP_UI_LAYOUT_WEARABLE: return "Wearable layout template";
    case MDP_UI_LAYOUT_DIAGNOSTICS: return "Diagnostics layout template";
    case MDP_UI_LAYOUT_NEONATAL: return "Neonatal layout template";
    case MDP_UI_LAYOUT_INFUSION: return "Infusion layout template";
    case MDP_UI_LAYOUT_ENGINEERING:
    default: return "Engineering layout";
    }
}

static void apply_product_layout(enum mdp_ui_product_layout layout)
{
    if (metrics_container == NULL) return;
    const bool two_column = (layout == MDP_UI_LAYOUT_PATIENT_MONITOR ||
                             layout == MDP_UI_LAYOUT_NEONATAL ||
                             layout == MDP_UI_LAYOUT_DIAGNOSTICS);
    const lv_flex_flow_t flow = two_column ? LV_FLEX_FLOW_ROW_WRAP
                                           : LV_FLEX_FLOW_COLUMN;
    lv_obj_set_flex_flow(metrics_container, flow);
    lv_obj_set_style_pad_row(metrics_container, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_column(metrics_container, 8, LV_PART_MAIN);
    const lv_coord_t card_width = two_column ? LV_PCT(48) : LV_PCT(100);
    if (sensor_card != NULL) lv_obj_set_width(sensor_card, card_width);
    if (network_card != NULL) lv_obj_set_width(network_card, card_width);
    if (alarm_card != NULL) lv_obj_set_width(alarm_card, card_width);
    if (layout == MDP_UI_LAYOUT_WEARABLE) {
        lv_obj_set_style_pad_all(metrics_container, 4, LV_PART_MAIN);
    } else {
        lv_obj_set_style_pad_all(metrics_container, 0, LV_PART_MAIN);
    }
}

static lv_color_t alarm_color(enum mdp_ui_alarm_priority priority)
{
    switch (priority) {
    case MDP_UI_ALARM_CRITICAL: return lv_color_hex(0x9f1d2d);
    case MDP_UI_ALARM_HIGH: return lv_color_hex(0xb64a20);
    case MDP_UI_ALARM_MEDIUM: return lv_color_hex(0x8b641b);
    case MDP_UI_ALARM_LOW: return lv_color_hex(0x315b83);
    case MDP_UI_ALARM_INFORMATIONAL:
    default: return lv_color_hex(0x315b53);
    }
}

static const char *alarm_priority_name(enum mdp_ui_alarm_priority priority)
{
    switch (priority) {
    case MDP_UI_ALARM_CRITICAL: return "CRITICAL";
    case MDP_UI_ALARM_HIGH: return "HIGH";
    case MDP_UI_ALARM_MEDIUM: return "MEDIUM";
    case MDP_UI_ALARM_LOW: return "LOW";
    case MDP_UI_ALARM_INFORMATIONAL:
    default: return "INFORMATION";
    }
}

static lv_obj_t *make_status_card(lv_obj_t *parent, const char *title,
                                  lv_color_t accent, lv_obj_t **value_label)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_width(card, LV_PCT(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x142238), LV_PART_MAIN);
    lv_obj_set_style_border_color(card, lv_color_hex(0x2a405a), LV_PART_MAIN);
    lv_obj_set_style_radius(card, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_all(card, 12, LV_PART_MAIN);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 5, LV_PART_MAIN);
    lv_obj_t *heading = lv_label_create(card);
    lv_label_set_text(heading, title);
    lv_obj_set_style_text_color(heading, lv_color_hex(0x9fb2c9), LV_PART_MAIN);
    *value_label = lv_label_create(card);
    lv_label_set_text(*value_label, "Not available");
    lv_obj_set_style_text_color(*value_label, accent, LV_PART_MAIN);
    return card;
}

static void set_accessible_text_style(lv_obj_t *object)
{
    if (object == NULL) return;
    struct mdp_ui_accessibility local;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    local = accessibility;
    k_spin_unlock(&ui_state_lock, key);
    if (local.high_contrast) {
        lv_obj_set_style_text_color(object, lv_color_hex(0xffffff), LV_PART_MAIN);
    }
#if defined(LVGL_VERSION_MAJOR) && (LVGL_VERSION_MAJOR >= 9)
    if (local.large_text || local.font_scale_percent > 100U) {
        const uint32_t requested_scale = (local.large_text && local.font_scale_percent == 100U)
                                             ? 125U : local.font_scale_percent;
        uint32_t zoom = (requested_scale * 256U) / 100U;
        if (zoom < 256U) zoom = 256U;
        if (zoom > 448U) zoom = 448U;
        lv_obj_set_style_transform_scale(object, (int32_t)zoom, LV_PART_MAIN);
    }
#endif
}

#if defined(CONFIG_MDP_UI_ALARM_OVERLAY)
static void apply_alarm_overlay(void)
{
    struct mdp_ui_alarm_state state;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    state = current_alarm;
    k_spin_unlock(&ui_state_lock, key);
    if (alarm_overlay == NULL) return;
    if (!state.active) {
        lv_obj_add_flag(alarm_overlay, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_clear_flag(alarm_overlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(alarm_overlay, alarm_color(state.priority), LV_PART_MAIN);
    lv_label_set_text_fmt(alarm_title_label, "!!! %s ALARM  |  CODE #%u !!!",
                          alarm_priority_name(state.priority),
                          (unsigned int)state.alarm_code);
    lv_label_set_text(alarm_detail_label,
                      state.title[0] != '\0' ? state.title : "Active alarm");
    lv_obj_set_style_text_color(alarm_title_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_color(alarm_detail_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_move_foreground(alarm_overlay);
}
#endif

#if defined(CONFIG_MDP_UI_WAVEFORM)
static void waveform_open_event(lv_event_t *event)
{
    ARG_UNUSED(event);
    if (waveform_screen != NULL) lv_screen_load(waveform_screen);
}

static void status_open_event(lv_event_t *event)
{
    ARG_UNUSED(event);
    if (status_screen != NULL) lv_screen_load(status_screen);
}

static void create_nav_link(lv_obj_t *parent, const char *text,
                            lv_event_cb_t callback)
{
    lv_obj_t *link = lv_label_create(parent);
    lv_label_set_text(link, text);
    lv_obj_add_flag(link, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_width(link, LV_PCT(100));
    lv_obj_set_style_min_height(link, accessibility.minimum_touch_target_px,
                                LV_PART_MAIN);
    lv_obj_set_style_pad_all(link, 8, LV_PART_MAIN);
    lv_obj_set_style_bg_color(link, lv_color_hex(0x1c3653), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(link, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(link, 8, LV_PART_MAIN);
    lv_obj_add_event_cb(link, callback, LV_EVENT_CLICKED, NULL);
    set_accessible_text_style(link);
}
#endif /* CONFIG_MDP_UI_WAVEFORM */

#if defined(CONFIG_MDP_UI_WAVEFORM)
static const char *waveform_channel_name(enum mdp_waveform_channel channel)
{
    switch (channel) {
    case MDP_WAVEFORM_ECG_I: return "ECG I";
    case MDP_WAVEFORM_ECG_II: return "ECG II";
    case MDP_WAVEFORM_ECG_III: return "ECG III";
    case MDP_WAVEFORM_PPG_RED: return "PPG Red";
    case MDP_WAVEFORM_PPG_IR: return "PPG Infrared";
    case MDP_WAVEFORM_PLETH: return "Pleth";
    case MDP_WAVEFORM_RESPIRATION: return "Respiration";
    case MDP_WAVEFORM_AUXILIARY: return "Auxiliary";
    default: return "Unknown channel";
    }
}

static const char *waveform_unit_name(enum mdp_unit unit)
{
    switch (unit) {
    case MDP_UNIT_COUNT: return "counts";
    case MDP_UNIT_MICROVOLT: return "µV";
    case MDP_UNIT_CELSIUS: return "°C";
    case MDP_UNIT_PASCAL: return "Pa";
    case MDP_UNIT_M_PER_S2: return "m/s²";
    case MDP_UNIT_PERCENT: return "%";
    case MDP_UNIT_BPM: return "bpm";
    case MDP_UNIT_BREATHS_PER_MIN: return "breaths/min";
    case MDP_UNIT_RAD_PER_S: return "rad/s";
    case MDP_UNIT_BYTE: return "bytes";
    case MDP_UNIT_UNKNOWN:
    default: return "unknown unit";
    }
}

static const char *waveform_quality_name(enum mdp_quality quality)
{
    switch (quality) {
    case MDP_QUALITY_GOOD: return "good";
    case MDP_QUALITY_DEGRADED: return "degraded";
    case MDP_QUALITY_INVALID: return "invalid";
    case MDP_QUALITY_SIMULATED: return "simulated";
    case MDP_QUALITY_UNKNOWN:
    default: return "unknown";
    }
}

static void waveform_refresh_handler(struct k_work *work)
{
    ARG_UNUSED(work);
    if (!ui_ready || waveform_chart == NULL || waveform_series == NULL) return;

    int32_t samples[MDP_WAVEFORM_VIEW_POINTS];
    size_t count = 0U;
    struct mdp_waveform_metadata metadata;
    const int rc = mdp_waveform_view_snapshot(selected_waveform, samples,
                                               ARRAY_SIZE(samples), &count,
                                               &metadata);
    lvgl_lock();
    if (rc != 0 || count == 0U) {
        lv_label_set_text(waveform_meta_label, "No waveform data available");
        lv_chart_set_all_values(waveform_chart, waveform_series, 0);
        lvgl_unlock();
        return;
    }

    const int64_t span = (int64_t)metadata.maximum - metadata.minimum;
    const size_t points = 128U;
    for (size_t i = 0; i < points; ++i) {
        int32_t scaled = 0;
        if (count > 0U) {
            const size_t source_index = (count == 1U) ? 0U :
                (i * (count - 1U)) / (points - 1U);
            if (span == 0) {
                scaled = 0;
            } else {
                const int64_t normalized =
                    ((int64_t)samples[source_index] - metadata.minimum) * 2000LL / span;
                scaled = (int32_t)(normalized - 1000LL);
            }
        }
#if defined(LVGL_VERSION_MAJOR) && (LVGL_VERSION_MAJOR >= 9)
        lv_chart_set_series_value_by_id(waveform_chart, waveform_series,
                                        (uint32_t)i, scaled);
#else
        lv_chart_set_value_by_id(waveform_chart, waveform_series,
                                 (uint16_t)i, scaled);
#endif
    }
    lv_chart_refresh(waveform_chart);
    lv_label_set_text_fmt(waveform_meta_label,
                          "%s | %u Hz | %s | Quality: %s | %u samples | Seq gaps: %u | History: %s\nNormalized preview; not a calibrated diagnostic trace.",
                          waveform_channel_name(selected_waveform),
                          (unsigned int)metadata.sample_rate_hz,
                          waveform_unit_name(metadata.unit),
                          waveform_quality_name(metadata.quality),
                          (unsigned int)count,
                          (unsigned int)metadata.sequence_gap_count,
                          metadata.history_wrapped ? "rolling" : "collecting");
    lvgl_unlock();
}
#endif

int mdp_ui_init(void)
{
    if (ui_ready) return 0;
    if (!mdp_display_is_ready()) return -ENODEV;

    lvgl_lock();
    status_screen = lv_screen_active();
    lv_obj_set_style_bg_color(status_screen, lv_color_hex(0x08111f), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(status_screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_flex_flow(status_screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(status_screen, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_row(status_screen, 8, LV_PART_MAIN);

    lv_obj_t *header = lv_label_create(status_screen);
    lv_label_set_text(header, "MDP-OS  |  DEVICE STATUS");
    lv_obj_set_style_text_color(header, lv_color_hex(0x64d5cf), LV_PART_MAIN);
    layout_label = header;

    profile_label = lv_label_create(status_screen);
    lv_label_set_text(profile_label, "Profile: Initializing");
    lv_obj_set_style_text_color(profile_label, lv_color_hex(0xeaf1fb), LV_PART_MAIN);
    metrics_container = lv_obj_create(status_screen);
    lv_obj_set_width(metrics_container, LV_PCT(100));
    lv_obj_set_height(metrics_container, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(metrics_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(metrics_container, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(metrics_container, 0, LV_PART_MAIN);
    sensor_card = make_status_card(metrics_container, "REGISTERED SENSORS",
                                   lv_color_hex(0x68a9ff), &sensor_label);
    network_card = make_status_card(metrics_container, "NETWORK",
                                    lv_color_hex(0x55d6a1), &network_label);
    alarm_card = make_status_card(metrics_container, "ALARM OUTPUT HARDWARE",
                                  lv_color_hex(0xf4bd62), &alarm_label);
    apply_product_layout(current_layout);
    display_label = lv_label_create(status_screen);
    lv_label_set_text(display_label, "Display: primary panel ready");
    lv_obj_set_style_text_color(display_label, lv_color_hex(0x9fb2c9), LV_PART_MAIN);
    footnote_label = lv_label_create(status_screen);
    lv_label_set_text(footnote_label,
                      "Engineering template only. Not a clinical monitor.");
    lv_obj_set_style_text_color(footnote_label, lv_color_hex(0x99abc2), LV_PART_MAIN);
#if defined(CONFIG_MDP_UI_WAVEFORM)
    create_nav_link(status_screen, "Open measurement waveforms →", waveform_open_event);

    waveform_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(waveform_screen, lv_color_hex(0x08111f), LV_PART_MAIN);
    lv_obj_set_flex_flow(waveform_screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(waveform_screen, 10, LV_PART_MAIN);
    lv_obj_t *wave_header = lv_label_create(waveform_screen);
    lv_label_set_text(wave_header, "WAVEFORM VIEW  |  RAW / VALIDATED STREAM INPUT");
    waveform_meta_label = lv_label_create(waveform_screen);
    lv_label_set_text(waveform_meta_label, "No waveform data available");
    waveform_chart = lv_chart_create(waveform_screen);
    lv_obj_set_width(waveform_chart, LV_PCT(100));
    lv_obj_set_height(waveform_chart, LV_PCT(72));
    lv_chart_set_type(waveform_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(waveform_chart, 128U);
    lv_chart_set_range(waveform_chart, LV_CHART_AXIS_PRIMARY_Y, -1000, 1000);
    lv_chart_set_update_mode(waveform_chart, LV_CHART_UPDATE_MODE_CIRCULAR);
    waveform_series = lv_chart_add_series(waveform_chart,
                                          lv_palette_main(LV_PALETTE_GREEN),
                                          LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_all_values(waveform_chart, waveform_series, 0);
    create_nav_link(waveform_screen, "← Back to device status", status_open_event);
#endif /* CONFIG_MDP_UI_WAVEFORM */

#if defined(CONFIG_MDP_UI_ALARM_OVERLAY)
    alarm_overlay = lv_obj_create(lv_layer_top());
    lv_obj_set_width(alarm_overlay, LV_PCT(100));
    lv_obj_set_height(alarm_overlay, LV_SIZE_CONTENT);
    lv_obj_align(alarm_overlay, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(alarm_overlay, lv_color_hex(0x9f1d2d), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(alarm_overlay, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(alarm_overlay, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(alarm_overlay, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_pad_all(alarm_overlay, 12, LV_PART_MAIN);
    lv_obj_set_flex_flow(alarm_overlay, LV_FLEX_FLOW_COLUMN);
    alarm_title_label = lv_label_create(alarm_overlay);
    alarm_detail_label = lv_label_create(alarm_overlay);
    lv_obj_add_flag(alarm_overlay, LV_OBJ_FLAG_HIDDEN);
#endif

    set_accessible_text_style(profile_label);
    set_accessible_text_style(sensor_label);
    set_accessible_text_style(network_label);
    set_accessible_text_style(alarm_label);
    set_accessible_text_style(display_label);
    set_accessible_text_style(footnote_label);
#if defined(CONFIG_MDP_UI_ALARM_OVERLAY)
    apply_alarm_overlay();
#endif
    lvgl_unlock();

#if defined(CONFIG_MDP_UI_WAVEFORM)
    k_work_init_delayable(&waveform_refresh_work, waveform_refresh_handler);
    waveform_work_initialized = true;
#endif
    ui_ready = true;
    LOG_INF("MDP local UI initialized; status, waveform and top-layer alarm views ready");
    return 0;
}

int mdp_ui_set_system_state(const char *profile_name, uint32_t sensor_count,
                            bool network_ready, bool alarm_output_ready)
{
    if (!ui_ready) return -EAGAIN;
    lvgl_lock();
    lv_label_set_text_fmt(profile_label, "Profile: %s",
                          profile_name != NULL ? profile_name : "Unknown");
    lv_label_set_text_fmt(sensor_label, "%u sensor instance(s) registered",
                          (unsigned int)sensor_count);
    lv_label_set_text(network_label,
                      network_ready ? "Network interface available" :
                                      "Local operation / no uplink");
    lv_label_set_text(alarm_label,
                      alarm_output_ready ? "Independent alarm output registered" :
                                           "Independent alarm output NOT registered");
    struct mdp_display_info display_info;
    if (mdp_display_get_info(&display_info) == 0) {
        lv_label_set_text_fmt(display_label, "Display: %ux%u%s",
                              (unsigned int)display_info.width,
                              (unsigned int)display_info.height,
                              display_info.e_paper ? " · e-paper" : "");
    }
    lvgl_unlock();
    return 0;
}

#else /* CONFIG_MDP_UI_LVGL */
int mdp_ui_init(void) { return -ENOTSUP; }
int mdp_ui_set_system_state(const char *profile_name, uint32_t sensor_count,
                            bool network_ready, bool alarm_output_ready)
{
    ARG_UNUSED(profile_name); ARG_UNUSED(sensor_count);
    ARG_UNUSED(network_ready); ARG_UNUSED(alarm_output_ready);
    return -ENOTSUP;
}
#endif /* CONFIG_MDP_UI_LVGL */

int mdp_ui_set_product_layout(enum mdp_ui_product_layout layout)
{
    if (layout < 0 || layout >= MDP_UI_LAYOUT_COUNT) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    current_layout = layout;
    k_spin_unlock(&ui_state_lock, key);
#if defined(CONFIG_MDP_UI_LVGL)
    if (ui_ready) {
        lvgl_lock();
        if (layout_label != NULL) {
            lv_label_set_text_fmt(layout_label, "MDP-OS  |  %s", layout_name(layout));
        }
        apply_product_layout(layout);
        lvgl_unlock();
    }
#endif
    return 0;
}

int mdp_ui_product_layout_get(enum mdp_ui_product_layout *layout)
{
    if (layout == NULL) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    *layout = current_layout;
    k_spin_unlock(&ui_state_lock, key);
    return 0;
}

int mdp_ui_set_accessibility(const struct mdp_ui_accessibility *settings)
{
    if (settings == NULL || settings->font_scale_percent < 100U ||
        settings->font_scale_percent > 175U ||
        settings->minimum_touch_target_px < 32U ||
        settings->minimum_touch_target_px > 96U) {
        return -EINVAL;
    }
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    accessibility = *settings;
    k_spin_unlock(&ui_state_lock, key);
#if defined(CONFIG_MDP_UI_LVGL)
    if (ui_ready) {
        lvgl_lock();
        set_accessible_text_style(profile_label);
        set_accessible_text_style(sensor_label);
        set_accessible_text_style(network_label);
        set_accessible_text_style(alarm_label);
        set_accessible_text_style(display_label);
        set_accessible_text_style(footnote_label);
        set_accessible_text_style(alarm_title_label);
        set_accessible_text_style(alarm_detail_label);
        set_accessible_text_style(layout_label);
#if defined(CONFIG_MDP_UI_WAVEFORM)
        set_accessible_text_style(waveform_meta_label);
#endif
        lvgl_unlock();
    }
#endif
    return 0;
}

int mdp_ui_waveform_push(enum mdp_waveform_channel channel,
                         const int32_t *samples, size_t sample_count,
                         uint32_t sample_rate_hz, enum mdp_unit unit,
                         enum mdp_quality quality,
                         uint64_t first_sample_timestamp_us,
                         uint32_t sequence)
{
    int rc = mdp_waveform_view_push(channel, samples, sample_count,
                                    sample_rate_hz, unit, quality,
                                    first_sample_timestamp_us, sequence);
    if (rc != 0) return rc;
#if defined(CONFIG_MDP_UI_LVGL) && defined(CONFIG_MDP_UI_WAVEFORM)
    if (waveform_work_initialized) {
#if defined(CONFIG_MDP_UI_WAVEFORM_REFRESH_MS)
        (void)k_work_reschedule(&waveform_refresh_work,
                                K_MSEC(CONFIG_MDP_UI_WAVEFORM_REFRESH_MS));
#else
        (void)k_work_reschedule(&waveform_refresh_work, K_MSEC(40));
#endif
    }
#endif
    return 0;
}

int mdp_ui_waveform_select(enum mdp_waveform_channel channel)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT) return -EINVAL;
#if defined(CONFIG_MDP_UI_LVGL) && defined(CONFIG_MDP_UI_WAVEFORM)
    selected_waveform = channel;
    if (waveform_work_initialized) {
        (void)k_work_reschedule(&waveform_refresh_work, K_NO_WAIT);
    }
    return 0;
#else
    ARG_UNUSED(channel);
    return -ENOTSUP;
#endif
}

int mdp_ui_set_alarm_policy(const struct mdp_ui_alarm_policy *policy)
{
    if (policy == NULL) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    alarm_policy = *policy;
    k_spin_unlock(&ui_state_lock, key);
    return 0;
}

int mdp_ui_alarm_update(const struct mdp_ui_alarm_state *state)
{
    if (state == NULL || state->priority < MDP_UI_ALARM_INFORMATIONAL ||
        state->priority > MDP_UI_ALARM_CRITICAL) {
        return -EINVAL;
    }
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    current_alarm = *state;
    current_alarm.title[sizeof(current_alarm.title) - 1U] = '\0';
    current_alarm.detail[sizeof(current_alarm.detail) - 1U] = '\0';
    k_spin_unlock(&ui_state_lock, key);

    struct mdp_ui_alarm_policy policy;
    k_spinlock_key_t policy_key = k_spin_lock(&ui_state_lock);
    policy = alarm_policy;
    k_spin_unlock(&ui_state_lock, policy_key);
    if (policy.use_dedicated_display_route) {
        (void)mdp_display_present_alarm_route(state->active,
                                              (uint8_t)state->priority,
                                              state->alarm_code,
                                              state->title, state->detail);
    }
    if (policy.wake_all_displays) {
        for (size_t i = 0; i < mdp_display_count(); ++i) {
            char id[MDP_DISPLAY_ID_MAX];
            if (mdp_display_id_at(i, id, sizeof(id)) == 0) {
                (void)mdp_display_power_alert_set(id, state->active);
            }
        }
    } else {
        char alarm_display[MDP_DISPLAY_ID_MAX];
        if (mdp_display_get_route(MDP_DISPLAY_ROUTE_ALARM,
                                  alarm_display, sizeof(alarm_display)) == 0) {
            (void)mdp_display_power_alert_set(alarm_display, state->active);
        } else {
            (void)mdp_display_power_alert_set("primary", state->active);
        }
    }
#if defined(CONFIG_MDP_UI_LVGL) && defined(CONFIG_MDP_UI_ALARM_OVERLAY)
    if (ui_ready) {
        lvgl_lock();
        apply_alarm_overlay();
        lvgl_unlock();
    }
#endif
    return 0;
}

int mdp_ui_alarm_state_get(struct mdp_ui_alarm_state *state)
{
    if (state == NULL) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&ui_state_lock);
    *state = current_alarm;
    k_spin_unlock(&ui_state_lock, key);
    return 0;
}
