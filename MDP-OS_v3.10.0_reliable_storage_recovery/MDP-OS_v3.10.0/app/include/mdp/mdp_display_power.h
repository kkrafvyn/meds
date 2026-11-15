#ifndef MDP_DISPLAY_POWER_H_
#define MDP_DISPLAY_POWER_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_display_power_state {
    MDP_DISPLAY_POWER_ACTIVE = 0,
    MDP_DISPLAY_POWER_DIMMED,
    MDP_DISPLAY_POWER_SLEEP
};

struct mdp_display_power_policy {
    bool enabled;
    bool wake_on_touch;
    uint32_t dim_after_ms;   /* 0 disables dimming */
    uint32_t sleep_after_ms; /* 0 disables sleep */
    uint8_t active_brightness;
    uint8_t dim_brightness;
};

int mdp_display_power_init(void);
int mdp_display_power_policy_set(const char *display_id,
                                 const struct mdp_display_power_policy *policy);
int mdp_display_power_policy_get(const char *display_id,
                                 struct mdp_display_power_policy *policy);
int mdp_display_power_activity(const char *display_id);
int mdp_display_power_alert_set(const char *display_id, bool active);
int mdp_display_power_state_get(const char *display_id,
                                enum mdp_display_power_state *state);

#ifdef __cplusplus
}
#endif

#endif /* MDP_DISPLAY_POWER_H_ */
