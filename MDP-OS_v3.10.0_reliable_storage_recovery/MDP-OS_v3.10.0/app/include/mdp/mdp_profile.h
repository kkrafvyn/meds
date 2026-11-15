#ifndef MDP_PROFILE_H_
#define MDP_PROFILE_H_

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "mdp/mdp_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_capability {
    MDP_CAP_NONE          = 0U,
    MDP_CAP_ECG           = 1U << 0,
    MDP_CAP_PPG           = 1U << 1,
    MDP_CAP_TEMPERATURE   = 1U << 2,
    MDP_CAP_RESPIRATION   = 1U << 3,
    MDP_CAP_BLOOD_PRESSURE= 1U << 4,
    MDP_CAP_AUDIO         = 1U << 5,
    MDP_CAP_IMAGING       = 1U << 6,
    MDP_CAP_MOTION        = 1U << 7,
    MDP_CAP_ENVIRONMENT   = 1U << 8,
    MDP_CAP_AI            = 1U << 9,
    MDP_CAP_LOCAL_STORAGE = 1U << 10,
    MDP_CAP_CONNECTIVITY  = 1U << 11
};

enum mdp_intended_use_class {
    MDP_USE_CLASS_ENGINEERING = 0,
    MDP_USE_CLASS_PATIENT_MONITOR,
    MDP_USE_CLASS_DIAGNOSTIC_LAB,
    MDP_USE_CLASS_MATERNAL_NEONATAL,
    MDP_USE_CLASS_HOME_WEARABLE,
    MDP_USE_CLASS_EMERGENCY_RESPIRATORY,
    MDP_USE_CLASS_SURGICAL_INFUSION,
    MDP_USE_CLASS_REHAB_ASSISTIVE,
    MDP_USE_CLASS_HOSPITAL_INFRA
};

struct mdp_device_profile {
    const char *product_id;
    const char *product_name;
    const char *profile_version;
    uint32_t capabilities;
    bool ai_required;
    bool requires_audible_alarm;
    bool requires_visual_alarm;
    bool requires_hardware_watchdog;
    const char *ai_purpose;
    enum mdp_intended_use_class intended_use_class;
    uint32_t required_transport_mask;
    const char *safety_profile_id;
    const char *alarm_policy_id;
    const char *regulatory_notes;
    const char *evidence_pack_id;
};

const struct mdp_device_profile *mdp_profile_get(void);
const struct mdp_sensor_requirement *mdp_profile_sensor_requirements(size_t *count);
int mdp_profile_production_gate(const struct mdp_device_profile *profile,
                                bool security_ready,
                                bool safety_ready);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PROFILE_H_ */
