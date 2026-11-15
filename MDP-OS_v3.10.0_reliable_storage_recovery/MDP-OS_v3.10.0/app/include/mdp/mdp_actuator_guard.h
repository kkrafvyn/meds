#ifndef MDP_ACTUATOR_GUARD_H_
#define MDP_ACTUATOR_GUARD_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S03 SAFE-015 / SAFE-016 — actuator command validation + feedback verification. */

enum mdp_actuator_id {
    MDP_ACTUATOR_NONE = 0,
    MDP_ACTUATOR_ALARM_AUDIBLE,
    MDP_ACTUATOR_ALARM_VISUAL,
    MDP_ACTUATOR_THERAPY_OUTPUT,
    MDP_ACTUATOR_SAFE_STOP
};

struct mdp_actuator_command {
    enum mdp_actuator_id id;
    int32_t commanded_value;
    uint32_t max_abs_value;
    bool requires_feedback;
};

struct mdp_actuator_feedback {
    enum mdp_actuator_id id;
    int32_t measured_value;
    bool feedback_valid;
};

int mdp_actuator_guard_reset(void);
int mdp_actuator_guard_validate(const struct mdp_actuator_command *cmd);
int mdp_actuator_guard_verify_feedback(const struct mdp_actuator_command *cmd,
                                       const struct mdp_actuator_feedback *fb);
bool mdp_actuator_guard_therapy_blocked(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_ACTUATOR_GUARD_H_ */
