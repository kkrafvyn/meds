#include "mdp/mdp_profile.h"
/* Functional measurement requirements are SKU-neutral. Board/product BOMs
 * must bind each role to an exact qualified sensor and calibration method. */
static const struct mdp_sensor_requirement profile_requirements[] = {
    { .id = MDP_SENSOR_ID_NONE, .name = "Maternal ECG", .measurement_role = "ecg", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Maternal PPG", .measurement_role = "ppg", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Maternal temperature", .measurement_role = "body_temperature", .required = true, .requires_streaming = false, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Fetal heart-rate acquisition", .measurement_role = "fetal_heart_rate", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Uterine activity", .measurement_role = "uterine_activity", .required = false, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Neonatal temperature", .measurement_role = "neonatal_temperature", .required = false, .requires_streaming = false, .requires_calibration = true },
};


/* Functional roles are enforceable software requirements; exact SKUs, board
 * wiring, calibration coefficients and alarm risk controls remain product work. */
const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-MATERNAL-NEONATAL",
    .product_name = "Maternal and Neonatal Monitor",
    .profile_version = "0.1.0-development",
    .capabilities = MDP_CAP_ECG | MDP_CAP_PPG | MDP_CAP_TEMPERATURE | MDP_CAP_RESPIRATION | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY,
    .ai_required = false,
    .requires_audible_alarm = true,
    .requires_visual_alarm = true,
    .requires_hardware_watchdog = true,
    .ai_purpose = "Optional advisory inference only; never the sole safety or alarm path"
};

const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count)
{
    if (count != NULL) *count = sizeof(profile_requirements) / sizeof(profile_requirements[0]);
    return profile_requirements;
}
