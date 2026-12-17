#include <errno.h>
#include <stdlib.h>

#include "mdp/mdp_actuator_guard.h"

static bool therapy_blocked;

int mdp_actuator_guard_reset(void)
{
    therapy_blocked = false;
    return 0;
}

int mdp_actuator_guard_validate(const struct mdp_actuator_command *cmd)
{
    if (cmd == NULL) {
        return -EINVAL;
    }
    if (cmd->id <= MDP_ACTUATOR_NONE || cmd->id > MDP_ACTUATOR_SAFE_STOP) {
        return -EINVAL;
    }
    if (cmd->max_abs_value > 0U) {
        const uint32_t abs_v =
            (cmd->commanded_value < 0) ? (uint32_t)(-(int64_t)cmd->commanded_value)
                                       : (uint32_t)cmd->commanded_value;
        if (abs_v > cmd->max_abs_value) {
            if (cmd->id == MDP_ACTUATOR_THERAPY_OUTPUT) {
                therapy_blocked = true;
            }
            return -ERANGE;
        }
    }
    if (therapy_blocked && cmd->id == MDP_ACTUATOR_THERAPY_OUTPUT) {
        return -EACCES;
    }
    return 0;
}

int mdp_actuator_guard_verify_feedback(const struct mdp_actuator_command *cmd,
                                       const struct mdp_actuator_feedback *fb)
{
    int64_t delta;

    if (cmd == NULL || fb == NULL) {
        return -EINVAL;
    }
    if (!cmd->requires_feedback) {
        return 0;
    }
    if (!fb->feedback_valid || fb->id != cmd->id) {
        if (cmd->id == MDP_ACTUATOR_THERAPY_OUTPUT) {
            therapy_blocked = true;
        }
        return -EIO;
    }
    delta = (int64_t)cmd->commanded_value - (int64_t)fb->measured_value;
    if (delta < 0) {
        delta = -delta;
    }
    /* Coarse mismatch threshold; product tunes per actuator. */
    if (delta > 5) {
        if (cmd->id == MDP_ACTUATOR_THERAPY_OUTPUT) {
            therapy_blocked = true;
        }
        return -EIO;
    }
    return 0;
}

bool mdp_actuator_guard_therapy_blocked(void)
{
    return therapy_blocked;
}
