#ifndef MDP_HMI_POLICY_H_
#define MDP_HMI_POLICY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S07 HMI-015…017 — responsiveness, display-failure fallback, locale stub. */

struct mdp_hmi_responsiveness {
    uint32_t last_frame_ms;
    uint32_t budget_ms;
    bool over_budget;
};

int mdp_hmi_policy_reset(void);
int mdp_hmi_note_frame_time(uint32_t frame_ms, uint32_t budget_ms,
                            struct mdp_hmi_responsiveness *out);
bool mdp_hmi_display_failure_fallback_active(void);
int mdp_hmi_set_display_failed(bool failed);
int mdp_hmi_set_locale(const char *locale_tag);
const char *mdp_hmi_locale(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_HMI_POLICY_H_ */
