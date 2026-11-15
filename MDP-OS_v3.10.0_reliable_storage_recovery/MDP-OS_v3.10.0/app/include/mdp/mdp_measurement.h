#ifndef MDP_MEASUREMENT_H_
#define MDP_MEASUREMENT_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_parameter {
    MDP_PARAM_UNKNOWN = 0,
    MDP_PARAM_HEART_RATE,
    MDP_PARAM_SPO2,
    MDP_PARAM_RESPIRATORY_RATE,
    MDP_PARAM_SKIN_TEMPERATURE,
    MDP_PARAM_BODY_TEMPERATURE,
    MDP_PARAM_SYSTOLIC_BP,
    MDP_PARAM_DIASTOLIC_BP,
    MDP_PARAM_ECG_SAMPLE,
    MDP_PARAM_PPG_SAMPLE,
    MDP_PARAM_MOTION_SAMPLE,
    MDP_PARAM_AMBIENT_PRESSURE
};

enum mdp_quality {
    MDP_QUALITY_UNKNOWN = 0,
    MDP_QUALITY_INVALID,
    MDP_QUALITY_POOR,
    MDP_QUALITY_ACCEPTABLE,
    MDP_QUALITY_VALID,
    /* Synthetic test data only; never treat as a patient measurement. */
    MDP_QUALITY_SIMULATED
};

struct mdp_measurement {
    enum mdp_parameter parameter;
    enum mdp_quality quality;
    float value;
    const char *unit;
    const char *source;
    uint64_t timestamp_uptime_ms;
    uint32_t sequence;
};

int mdp_measurement_validate(const struct mdp_measurement *measurement);

#ifdef __cplusplus
}
#endif

#endif /* MDP_MEASUREMENT_H_ */
