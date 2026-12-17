#include "mdp/mdp_profile.h"
/* Functional measurement requirements are SKU-neutral. Board/product BOMs
 * must bind each role to an exact qualified sensor and calibration method. */
static const struct mdp_sensor_requirement profile_requirements[] = {
    { .id = MDP_SENSOR_ID_NONE, .name = "Infusion flow measurement", .measurement_role = "infusion_flow", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Infusion pressure measurement", .measurement_role = "infusion_pressure", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Air-in-line detection", .measurement_role = "air_in_line", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_NONE, .name = "Access/door state", .measurement_role = "door_state", .required = false, .requires_streaming = false, .requires_calibration = true },
};


/* Functional roles are enforceable software requirements; exact SKUs, board
 * wiring, calibration coefficients and alarm risk controls remain product work. */
const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-INFUSION-SURGICAL",
    .product_name = "Infusion and Surgical Support",
    .profile_version = "0.1.0-development",
    .capabilities = MDP_CAP_TEMPERATURE | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY,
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
