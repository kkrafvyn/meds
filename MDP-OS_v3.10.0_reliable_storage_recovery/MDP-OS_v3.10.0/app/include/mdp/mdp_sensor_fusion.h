#ifndef MDP_SENSOR_FUSION_H_
#define MDP_SENSOR_FUSION_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/* S02 ACQ-006 — sensor fusion interface (platform contract, not clinical algorithm). */

struct mdp_fusion_input {
    const struct mdp_measurement *measurements;
    size_t count;
    /* Maximum acquisition-time span; zero requires simultaneous samples. */
    uint32_t max_skew_ms;
};

struct mdp_fusion_result {
    struct mdp_measurement fused;
    float confidence;
    bool valid;
};

int mdp_sensor_fusion_reset(void);
int mdp_sensor_fusion_run(const struct mdp_fusion_input *in, struct mdp_fusion_result *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SENSOR_FUSION_H_ */
