#ifndef MDP_UI_H_
#define MDP_UI_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_waveform_view.h"

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_ui_product_layout {
    MDP_UI_LAYOUT_ENGINEERING = 0,
    MDP_UI_LAYOUT_PATIENT_MONITOR,
    MDP_UI_LAYOUT_WEARABLE,
    MDP_UI_LAYOUT_DIAGNOSTICS,
    MDP_UI_LAYOUT_NEONATAL,
    MDP_UI_LAYOUT_INFUSION,
    MDP_UI_LAYOUT_COUNT
};

enum mdp_ui_alarm_priority {
    MDP_UI_ALARM_INFORMATIONAL = 0,
    MDP_UI_ALARM_LOW,
    MDP_UI_ALARM_MEDIUM,
    MDP_UI_ALARM_HIGH,
    MDP_UI_ALARM_CRITICAL
};

struct mdp_ui_accessibility {
    bool high_contrast;
    bool large_text;
    bool reduced_motion;
    bool color_independent_alarms;
    uint8_t font_scale_percent; /* 100..175, applied only when LVGL supports scaling */
    uint8_t minimum_touch_target_px; /* logical pixels; enforced by generated controls */
};

struct mdp_ui_alarm_policy {
    bool wake_all_displays;
    bool use_dedicated_display_route;
    bool color_independent_presentation;
};

struct mdp_ui_alarm_state {
    bool active;
    enum mdp_ui_alarm_priority priority;
    uint32_t alarm_code;
    uint64_t sequence;
    char title[48];
    char detail[96];
};

/* Engineering/local status UI. Product screens must bind validated application
 * measurements and complete product-specific usability/risk validation. */
int mdp_ui_init(void);
int mdp_ui_set_system_state(const char *profile_name, uint32_t sensor_count,
                            bool network_ready, bool alarm_output_ready);
int mdp_ui_set_product_layout(enum mdp_ui_product_layout layout);
int mdp_ui_product_layout_get(enum mdp_ui_product_layout *layout);
int mdp_ui_set_accessibility(const struct mdp_ui_accessibility *settings);
int mdp_ui_waveform_push(enum mdp_waveform_channel channel,
                         const int32_t *samples, size_t sample_count,
                         uint32_t sample_rate_hz, enum mdp_unit unit,
                         enum mdp_quality quality,
                         uint64_t first_sample_timestamp_us,
                         uint32_t sequence);
int mdp_ui_waveform_select(enum mdp_waveform_channel channel);
int mdp_ui_set_alarm_policy(const struct mdp_ui_alarm_policy *policy);
int mdp_ui_alarm_update(const struct mdp_ui_alarm_state *state);
int mdp_ui_alarm_state_get(struct mdp_ui_alarm_state *state);

#ifdef __cplusplus
}
#endif

#endif /* MDP_UI_H_ */
