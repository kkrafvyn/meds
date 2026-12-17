#include "mdp/mdp_profile.h"

static const struct mdp_sensor_requirement profile_requirements[] = {
    { .id = MDP_SENSOR_ID_NONE, .name = "Motion IMU", .measurement_role = "motion", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Force/load", .measurement_role = "force", .required = false, .requires_streaming = true, .requires_calibration = true },
};

const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-REHAB-ASSISTIVE",
    .product_name = "Rehab Assistive Technology",
    .profile_version = "0.1.0-development",
    .capabilities = MDP_CAP_MOTION | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY,
    .ai_required = false,
    .requires_audible_alarm = true,
    .requires_visual_alarm = true,
    .requires_hardware_watchdog = true,
    .ai_purpose = "Optional motion coaching only; never therapy actuation authority",
    .intended_use_class = MDP_USE_CLASS_REHAB_ASSISTIVE,
    .required_transport_mask = 0U,
    .safety_profile_id = "SAFE-REHAB-01",
    .alarm_policy_id = "ALARM-REHAB-01",
    .regulatory_notes = "Assistive device risk controls are product-owned",
    .evidence_pack_id = "docs/profiles/rehab_assistive/EVIDENCE_PACK.md"
};

const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(profile_requirements) / sizeof(profile_requirements[0]);
    }
    return profile_requirements;
}
