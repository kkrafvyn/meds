#include "mdp/mdp_profile.h"
#include "mdp/mdp_sensor.h"

const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-REFERENCE",
    .product_name = "MDP-OS Reference Platform",
    .profile_version = "0.2.0",
    .capabilities = MDP_CAP_AI | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY,
    .ai_required = true,
    .requires_audible_alarm = false,
    .requires_visual_alarm = false,
    .requires_hardware_watchdog = false,
    .ai_purpose = "Reference AI-runtime integration test; no clinical model is installed"
};

const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count)
{
    if (count != NULL) {
        *count = 0U;
    }
    return NULL;
}
