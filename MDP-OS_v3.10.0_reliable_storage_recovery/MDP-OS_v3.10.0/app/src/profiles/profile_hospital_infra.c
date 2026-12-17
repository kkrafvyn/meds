#include "mdp/mdp_profile.h"

static const struct mdp_sensor_requirement profile_requirements[] = {
    { .id = MDP_SENSOR_ID_NONE, .name = "Environment temperature", .measurement_role = "environment_temperature", .required = false, .requires_streaming = false, .requires_calibration = true },
};

const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-HOSPITAL-INFRA",
    .product_name = "Hospital Infrastructure Node",
    .profile_version = "0.1.0-development",
    .capabilities = MDP_CAP_ENVIRONMENT | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY,
    .ai_required = false,
    .requires_audible_alarm = false,
    .requires_visual_alarm = true,
    .requires_hardware_watchdog = true,
    .ai_purpose = "Optional facility analytics only; no patient therapy control",
    .intended_use_class = MDP_USE_CLASS_HOSPITAL_INFRA,
    .required_transport_mask = 0U,
    .safety_profile_id = "SAFE-INFRA-01",
    .alarm_policy_id = "ALARM-INFRA-01",
    .regulatory_notes = "Infrastructure nodes still require product cybersecurity evidence",
    .evidence_pack_id = "docs/profiles/hospital_infra/EVIDENCE_PACK.md"
};

const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(profile_requirements) / sizeof(profile_requirements[0]);
    }
    return profile_requirements;
}
