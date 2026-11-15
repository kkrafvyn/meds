#ifndef MDP_SENSOR_PLAUSIBILITY_H_
#define MDP_SENSOR_PLAUSIBILITY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_plausibility_limits {
    float min_value;
    float max_value;
    float max_rate_of_change;
    uint32_t stuck_samples;
};

struct mdp_plausibility_state {
    float last_value;
    bool has_last;
    uint32_t stuck_count;
};

enum mdp_plausibility_result {
    MDP_PLAUSIBILITY_OK = 0,
    MDP_PLAUSIBILITY_RANGE,
    MDP_PLAUSIBILITY_RATE,
    MDP_PLAUSIBILITY_STUCK
};

int mdp_sensor_plausibility_check(float value,
                                  const struct mdp_plausibility_limits *limits,
                                  struct mdp_plausibility_state *state,
                                  enum mdp_plausibility_result *result);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SENSOR_PLAUSIBILITY_H_ */
