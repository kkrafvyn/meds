#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_sensor_plausibility.h"

int mdp_sensor_plausibility_check(float value,
                                  const struct mdp_plausibility_limits *limits,
                                  struct mdp_plausibility_state *state,
                                  enum mdp_plausibility_result *result)
{
    if (limits == NULL || state == NULL || result == NULL) {
        return -EINVAL;
    }

    if (value < limits->min_value || value > limits->max_value) {
        *result = MDP_PLAUSIBILITY_RANGE;
        return -ERANGE;
    }

    if (state->has_last) {
        float delta = value - state->last_value;
        if (delta < 0.0f) {
            delta = -delta;
        }
        if (delta > limits->max_rate_of_change) {
            *result = MDP_PLAUSIBILITY_RATE;
            return -EAGAIN;
        }
        if (delta == 0.0f) {
            state->stuck_count++;
            if (state->stuck_count >= limits->stuck_samples) {
                *result = MDP_PLAUSIBILITY_STUCK;
                return -EBUSY;
            }
        } else {
            state->stuck_count = 0U;
        }
    }

    state->last_value = value;
    state->has_last = true;
    *result = MDP_PLAUSIBILITY_OK;
    return 0;
}
