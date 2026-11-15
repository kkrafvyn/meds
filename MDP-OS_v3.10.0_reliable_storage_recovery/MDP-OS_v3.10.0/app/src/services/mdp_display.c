#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_display.h"
#include "mdp/mdp_display_power.h"

LOG_MODULE_REGISTER(mdp_display, LOG_LEVEL_INF);

#if defined(CONFIG_MDP_DISPLAY)
#include <zephyr/drivers/display.h>

#if DT_HAS_CHOSEN(zephyr_display)
static const struct device *mdp_display_dev =
    DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
#else
static const struct device *mdp_display_dev;
#endif

static struct mdp_display_info cached_info;
static bool initialized;

int mdp_display_init(void)
{
    if (initialized) {
        return 0;
    }
#if !DT_HAS_CHOSEN(zephyr_display)
    LOG_INF("No zephyr,display chosen node in this board's Devicetree");
    return -ENODEV;
#else
    if (mdp_display_dev == NULL || !device_is_ready(mdp_display_dev)) {
        LOG_ERR("Chosen display device is not ready");
        return -ENODEV;
    }

    memset(&cached_info, 0, sizeof(cached_info));
    struct display_capabilities caps;
    memset(&caps, 0, sizeof(caps));
    display_get_capabilities(mdp_display_dev, &caps);

    if (caps.x_resolution == 0U || caps.y_resolution == 0U) {
        LOG_ERR("Display driver returned invalid resolution %ux%u",
                (unsigned int)caps.x_resolution, (unsigned int)caps.y_resolution);
        return -EINVAL;
    }

    cached_info.width = caps.x_resolution;
    cached_info.height = caps.y_resolution;
    cached_info.supported_pixel_formats = caps.supported_pixel_formats;
    cached_info.screen_info = caps.screen_info;
    cached_info.e_paper = (caps.screen_info & SCREEN_INFO_EPD) != 0U;
    cached_info.current_pixel_format = caps.current_pixel_format;
    cached_info.orientation = caps.current_orientation;
    cached_info.ready = true;

    const int rc = display_blanking_off(mdp_display_dev);
    if (rc != 0 && rc != -ENOSYS && rc != -ENOTSUP) {
        LOG_WRN("Display is ready but could not disable blanking: %d", rc);
    }

    initialized = true;
    const int registry_rc = mdp_display_register_device("primary", mdp_display_dev, true);
    if (registry_rc != 0) {
        LOG_WRN("Could not register primary display in MDP multi-display registry: %d",
                registry_rc);
    } else {
        (void)mdp_display_power_init();
    }
    /* Additional displays are explicit chosen nodes. A board must wire each
     * node in Devicetree and provide its driver; no generic scan is attempted. */
#if DT_HAS_CHOSEN(mdp_display_secondary)
    if (mdp_display_register_device("secondary",
            DEVICE_DT_GET(DT_CHOSEN(mdp_display_secondary)), false) == 0) {
        (void)mdp_display_select_route(MDP_DISPLAY_ROUTE_WAVEFORM, "secondary");
    }
#endif
#if DT_HAS_CHOSEN(mdp_display_tertiary)
    (void)mdp_display_register_device("tertiary",
            DEVICE_DT_GET(DT_CHOSEN(mdp_display_tertiary)), false);
#endif
#if DT_HAS_CHOSEN(mdp_display_alarm)
    if (mdp_display_register_device("alarm",
            DEVICE_DT_GET(DT_CHOSEN(mdp_display_alarm)), false) == 0) {
        (void)mdp_display_select_route(MDP_DISPLAY_ROUTE_ALARM, "alarm");
    }
#endif
#if DT_HAS_CHOSEN(mdp_display_configuration)
    (void)mdp_display_register_device("configuration",
            DEVICE_DT_GET(DT_CHOSEN(mdp_display_configuration)), false);
    (void)mdp_display_select_route(MDP_DISPLAY_ROUTE_CONFIGURATION, "configuration");
#endif
#if defined(CONFIG_MDP_DISPLAY_DIAGNOSTICS)
    LOG_INF("Display ready: %ux%u, formats=0x%08x, current=0x%08x",
            (unsigned int)cached_info.width, (unsigned int)cached_info.height,
            (unsigned int)cached_info.supported_pixel_formats,
            (unsigned int)cached_info.current_pixel_format);
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && !DT_HAS_CHOSEN(zephyr_touch)
    LOG_WRN("No zephyr,touch chosen node; MDP touch bridge receives all Input devices");
#endif
#endif
    return 0;
#endif
}

bool mdp_display_is_ready(void)
{
    return initialized && cached_info.ready;
}

int mdp_display_get_info(struct mdp_display_info *info)
{
    if (info == NULL) {
        return -EINVAL;
    }
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    *info = cached_info;
    return 0;
}

int mdp_display_blanking(bool blank)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    return blank ? display_blanking_on(mdp_display_dev)
                 : display_blanking_off(mdp_display_dev);
}

int mdp_display_set_brightness(uint8_t brightness)
{
    if (brightness > 100U) return -EINVAL;
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    return display_set_brightness(mdp_display_dev, brightness);
}

int mdp_display_set_contrast(uint8_t contrast)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    return display_set_contrast(mdp_display_dev, contrast);
}

int mdp_display_set_orientation(enum display_orientation orientation)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    const int rc = display_set_orientation(mdp_display_dev, orientation);
    if (rc == 0) {
        cached_info.orientation = orientation;
    }
    return rc;
}

int mdp_display_set_pixel_format(enum display_pixel_format format)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    if ((cached_info.supported_pixel_formats & (uint32_t)format) == 0U) {
        return -ENOTSUP;
    }
    const int rc = display_set_pixel_format(mdp_display_dev, format);
    if (rc == 0) {
        cached_info.current_pixel_format = format;
    }
    return rc;
}

int mdp_display_clear(void)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    return display_clear(mdp_display_dev);
}

int mdp_display_write(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                      uint16_t pitch_pixels, size_t buffer_size,
                      const void *pixels, bool frame_incomplete)
{
    if (!mdp_display_is_ready()) {
        return -ENODEV;
    }
    if (pixels == NULL || width == 0U || height == 0U || pitch_pixels < width) {
        return -EINVAL;
    }
    if (((uint32_t)x + width) > cached_info.width ||
        ((uint32_t)y + height) > cached_info.height) {
        return -ERANGE;
    }

    const uint32_t bits_per_pixel = DISPLAY_BITS_PER_PIXEL(
        cached_info.current_pixel_format);
    if (bits_per_pixel == 0U) {
        return -ENOTSUP;
    }
    const size_t bytes_per_row =
        (((size_t)pitch_pixels * bits_per_pixel) + 7U) / 8U;
    if (height > (SIZE_MAX / bytes_per_row) ||
        buffer_size < bytes_per_row * height ||
        buffer_size > UINT32_MAX) {
        return -EMSGSIZE;
    }

    struct display_buffer_descriptor desc = {
        .buf_size = (uint32_t)buffer_size,
        .width = width,
        .height = height,
        .pitch = pitch_pixels,
        .frame_incomplete = frame_incomplete,
    };
    return display_write(mdp_display_dev, x, y, &desc, pixels);
}

#else /* CONFIG_MDP_DISPLAY */
int mdp_display_init(void) { return -ENOTSUP; }
bool mdp_display_is_ready(void) { return false; }
int mdp_display_get_info(struct mdp_display_info *info)
{
    if (info == NULL) { return -EINVAL; }
    memset(info, 0, sizeof(*info));
    return -ENOTSUP;
}
int mdp_display_blanking(bool blank) { ARG_UNUSED(blank); return -ENOTSUP; }
int mdp_display_set_brightness(uint8_t brightness)
{ ARG_UNUSED(brightness); return -ENOTSUP; }
int mdp_display_set_contrast(uint8_t contrast)
{ ARG_UNUSED(contrast); return -ENOTSUP; }
int mdp_display_set_orientation(int orientation)
{ ARG_UNUSED(orientation); return -ENOTSUP; }
int mdp_display_set_pixel_format(uint32_t format)
{ ARG_UNUSED(format); return -ENOTSUP; }
int mdp_display_clear(void) { return -ENOTSUP; }
int mdp_display_write(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                      uint16_t pitch_pixels, size_t buffer_size,
                      const void *pixels, bool frame_incomplete)
{
    ARG_UNUSED(x); ARG_UNUSED(y); ARG_UNUSED(width); ARG_UNUSED(height);
    ARG_UNUSED(pitch_pixels); ARG_UNUSED(buffer_size); ARG_UNUSED(pixels);
    ARG_UNUSED(frame_incomplete);
    return -ENOTSUP;
}
#endif /* CONFIG_MDP_DISPLAY */

/* Touch controllers are separate Zephyr Input devices. They are not inferred
 * from display panel IDs and are never probed using blind bus scans. */
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>

static struct mdp_touch_state touch_state;
static struct mdp_touch_calibration touch_calibration;
static const struct mdp_touch_calibration_storage_ops *touch_cal_storage;
static void *touch_cal_storage_context;
#define MDP_TOUCH_CAL_SCHEMA_VERSION 1U
static int32_t touch_raw_x;
static int32_t touch_raw_y;
static struct k_spinlock touch_lock;

static int32_t touch_map_axis(int32_t value, int32_t raw_min, int32_t raw_max,
                              uint16_t screen_extent)
{
    if (raw_max <= raw_min || screen_extent < 2U) return 0;
    if (value < raw_min) value = raw_min;
    if (value > raw_max) value = raw_max;
    const int64_t numerator = ((int64_t)value - raw_min) * (screen_extent - 1U);
    return (int32_t)(numerator / ((int64_t)raw_max - raw_min));
}

static void touch_apply_calibration(void)
{
    if (!touch_calibration.enabled) {
        touch_state.x = touch_raw_x;
        touch_state.y = touch_raw_y;
        return;
    }
    int32_t x;
    int32_t y;
    if (touch_calibration.affine_enabled) {
        const int64_t raw_x = touch_raw_x;
        const int64_t raw_y = touch_raw_y;
        const int64_t a = touch_calibration.affine_q16[0];
        const int64_t b = touch_calibration.affine_q16[1];
        const int64_t c = touch_calibration.affine_q16[2];
        const int64_t d = touch_calibration.affine_q16[3];
        const int64_t e = touch_calibration.affine_q16[4];
        const int64_t f = touch_calibration.affine_q16[5];
        const int64_t mapped_x = (a * raw_x + b * raw_y + c) / 65536LL;
        const int64_t mapped_y = (d * raw_x + e * raw_y + f) / 65536LL;
        x = (mapped_x < INT32_MIN) ? INT32_MIN :
            (mapped_x > INT32_MAX) ? INT32_MAX : (int32_t)mapped_x;
        y = (mapped_y < INT32_MIN) ? INT32_MIN :
            (mapped_y > INT32_MAX) ? INT32_MAX : (int32_t)mapped_y;
    } else if (touch_calibration.swap_xy) {
        x = touch_map_axis(touch_raw_y, touch_calibration.raw_y_min,
                           touch_calibration.raw_y_max,
                           touch_calibration.screen_width);
        y = touch_map_axis(touch_raw_x, touch_calibration.raw_x_min,
                           touch_calibration.raw_x_max,
                           touch_calibration.screen_height);
    } else {
        x = touch_map_axis(touch_raw_x, touch_calibration.raw_x_min,
                           touch_calibration.raw_x_max,
                           touch_calibration.screen_width);
        y = touch_map_axis(touch_raw_y, touch_calibration.raw_y_min,
                           touch_calibration.raw_y_max,
                           touch_calibration.screen_height);
    }
    if (touch_calibration.invert_x) x = (int32_t)touch_calibration.screen_width - 1 - x;
    if (touch_calibration.invert_y) y = (int32_t)touch_calibration.screen_height - 1 - y;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= touch_calibration.screen_width) x = touch_calibration.screen_width - 1;
    if (y >= touch_calibration.screen_height) y = touch_calibration.screen_height - 1;
    touch_state.x = x;
    touch_state.y = y;
}
static mdp_touch_callback_t touch_callback;
static void *touch_callback_user_data;

static void mdp_input_callback(struct input_event *event, void *user_data)
{
    ARG_UNUSED(user_data);
    bool changed = false;
    k_spinlock_key_t key = k_spin_lock(&touch_lock);

    if (event->type == INPUT_EV_ABS) {
        if (event->code == INPUT_ABS_X) {
            touch_raw_x = event->value;
            changed = true;
        } else if (event->code == INPUT_ABS_Y) {
            touch_raw_y = event->value;
            changed = true;
        }
    } else if (event->type == INPUT_EV_KEY && event->code == INPUT_BTN_TOUCH) {
        touch_state.pressed = (event->value != 0);
        changed = true;
    }

    if (changed) {
        touch_apply_calibration();
        touch_state.valid = true;
        touch_state.timestamp_ms = (uint64_t)k_uptime_get();
    }

    const bool dispatch = changed && event->sync && touch_callback != NULL;
    const mdp_touch_callback_t callback = touch_callback;
    void *callback_data = touch_callback_user_data;
    struct mdp_touch_state snapshot = touch_state;
    k_spin_unlock(&touch_lock, key);

    if (dispatch) {
        (void)mdp_display_power_activity("primary");
        callback(&snapshot, callback_data);
    }
}

#if DT_HAS_CHOSEN(zephyr_touch)
/* Prefer the board's designated touchscreen. This prevents a keypad or other
 * pointer device from being merged into the MDP touch coordinate stream. */
INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_CHOSEN(zephyr_touch)),
                      mdp_input_callback, NULL);
#else
/* Fallback for systems with Input but no zephyr,touch chosen node. In that
 * case all input devices are observed; product builds should define the
 * chosen node to keep touch routing unambiguous. */
INPUT_CALLBACK_DEFINE(NULL, mdp_input_callback, NULL);
#endif
#endif

int mdp_display_touch_calibration_storage_register(
    const struct mdp_touch_calibration_storage_ops *ops, void *context)
{
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
    if (ops == NULL || ops->load == NULL || ops->save == NULL) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&touch_lock);
    if (touch_cal_storage != NULL) {
        k_spin_unlock(&touch_lock, key);
        return -EALREADY;
    }
    k_spin_unlock(&touch_lock, key);

    struct mdp_touch_calibration calibration;
    uint32_t schema = 0U;
    int rc = ops->load(context, &calibration, &schema);
    if (rc == 0) {
        if (schema != MDP_TOUCH_CAL_SCHEMA_VERSION) return -EPROTONOSUPPORT;
        /* Apply the loaded values before publishing the storage adapter so
         * registration never rewrites flash merely because the device booted. */
        rc = mdp_display_touch_calibration_set(&calibration);
        if (rc != 0 && rc != -ENOTSUP) return rc;
    } else if (rc != -ENOENT) {
        return rc;
    }

    key = k_spin_lock(&touch_lock);
    if (touch_cal_storage != NULL) {
        k_spin_unlock(&touch_lock, key);
        return -EALREADY;
    }
    touch_cal_storage = ops;
    touch_cal_storage_context = context;
    k_spin_unlock(&touch_lock, key);
    return 0;
#else
    ARG_UNUSED(ops); ARG_UNUSED(context);
    return -ENOTSUP;
#endif
}

int mdp_display_touch_calibration_set(
    const struct mdp_touch_calibration *calibration)
{
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
    if (calibration == NULL) return -EINVAL;
    if (calibration->enabled &&
        (calibration->screen_width < 2U || calibration->screen_height < 2U ||
         (!calibration->affine_enabled &&
          (calibration->raw_x_max <= calibration->raw_x_min ||
           calibration->raw_y_max <= calibration->raw_y_min)))) {
        return -EINVAL;
    }
    if (calibration->enabled && calibration->affine_enabled) {
        /* Bound Q16.16 coefficients to keep intermediate products safely in
         * int64_t and reject degenerate (non-invertible) transforms. */
        const int64_t coeff_limit = 8LL * 65536LL;
        const int64_t offset_limit = 8192LL * 65536LL;
        const int64_t a = calibration->affine_q16[0];
        const int64_t b = calibration->affine_q16[1];
        const int64_t c = calibration->affine_q16[2];
        const int64_t d = calibration->affine_q16[3];
        const int64_t e = calibration->affine_q16[4];
        const int64_t f = calibration->affine_q16[5];
        if (a < -coeff_limit || a > coeff_limit ||
            b < -coeff_limit || b > coeff_limit ||
            d < -coeff_limit || d > coeff_limit ||
            e < -coeff_limit || e > coeff_limit ||
            c < -offset_limit || c > offset_limit ||
            f < -offset_limit || f > offset_limit ||
            (a * e - b * d) == 0) {
            return -EINVAL;
        }
    }
    k_spinlock_key_t key = k_spin_lock(&touch_lock);
    touch_calibration = *calibration;
    touch_apply_calibration();
    const struct mdp_touch_calibration_storage_ops *storage = touch_cal_storage;
    void *storage_context = touch_cal_storage_context;
    k_spin_unlock(&touch_lock, key);
    if (storage != NULL) {
        return storage->save(storage_context, calibration, MDP_TOUCH_CAL_SCHEMA_VERSION);
    }
    return -ENOTSUP;
#else
    ARG_UNUSED(calibration);
    return -ENOTSUP;
#endif
}

int mdp_display_touch_calibration_get(
    struct mdp_touch_calibration *calibration)
{
    if (calibration == NULL) return -EINVAL;
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
    k_spinlock_key_t key = k_spin_lock(&touch_lock);
    *calibration = touch_calibration;
    k_spin_unlock(&touch_lock, key);
    return 0;
#else
    memset(calibration, 0, sizeof(*calibration));
    return -ENOTSUP;
#endif
}

bool mdp_display_touch_source_is_explicit(void)
{
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
#if DT_HAS_CHOSEN(zephyr_touch)
    return true;
#else
    return false;
#endif
#else
    return false;
#endif
}

int mdp_display_touch_callback_set(mdp_touch_callback_t callback, void *user_data)
{
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
    k_spinlock_key_t key = k_spin_lock(&touch_lock);
    touch_callback = callback;
    touch_callback_user_data = user_data;
    k_spin_unlock(&touch_lock, key);
    return 0;
#else
    ARG_UNUSED(callback);
    ARG_UNUSED(user_data);
    return -ENOTSUP;
#endif
}

int mdp_display_touch_state_get(struct mdp_touch_state *state)
{
    if (state == NULL) {
        return -EINVAL;
    }
#if defined(CONFIG_MDP_DISPLAY_TOUCH) && defined(CONFIG_INPUT)
    k_spinlock_key_t key = k_spin_lock(&touch_lock);
    *state = touch_state;
    k_spin_unlock(&touch_lock, key);
    return state->valid ? 0 : -ENODATA;
#else
    memset(state, 0, sizeof(*state));
    return -ENOTSUP;
#endif
}
