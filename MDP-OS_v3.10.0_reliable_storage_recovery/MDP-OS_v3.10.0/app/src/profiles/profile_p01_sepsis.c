#include "mdp/mdp_profile.h"
#include "mdp/mdp_sensor.h"

/*
 * Capability declaration only. This profile does not configure physical pins,
 * enable sensor drivers, provide calibrated measurement algorithms, or load a
 * sepsis model. Those require the final schematic, exact sensor variants and
 * verified model package.
 */
const struct mdp_device_profile mdp_active_profile = {
    .product_id = "MDP-P01",
    .product_name = "Sepsis Early-Warning Bedside Monitor",
    .profile_version = "0.3.0-research",
    .capabilities = MDP_CAP_ECG | MDP_CAP_PPG | MDP_CAP_TEMPERATURE |
                    MDP_CAP_RESPIRATION | MDP_CAP_MOTION |
                    MDP_CAP_AI | MDP_CAP_LOCAL_STORAGE | MDP_CAP_CONNECTIVITY |
                    MDP_CAP_ENVIRONMENT,
    .ai_required = true,
    .requires_audible_alarm = true,
    .requires_visual_alarm = true,
    .requires_hardware_watchdog = true,
    .ai_purpose = "Research-only physiological pattern analysis; not for clinical decisions",
    .intended_use_class = MDP_USE_CLASS_PATIENT_MONITOR,
    .regulatory_notes = "Bench research only; no patient interface or qualified model",
    .evidence_pack_id = NULL
};

/* Expected hardware only. Actual drivers must be registered by a board layer. */
static const struct mdp_sensor_requirement p01_sensor_requirements[] = {
    { .id = MDP_SENSOR_ID_MAX30102, .name = "MAX30102 optical PPG", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_AD8232, .name = "AD8232 ECG front-end", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_MLX90614, .name = "MLX90614 infrared temperature", .required = true, .requires_streaming = false, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_ADXL355, .name = "ADXL355 respiratory motion", .required = true, .requires_streaming = true, .requires_calibration = true },
    { .id = MDP_SENSOR_ID_BMP390, .name = "BMP390 ambient pressure", .required = false, .requires_streaming = false, .requires_calibration = true }
};

const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(p01_sensor_requirements) / sizeof(p01_sensor_requirements[0]);
    }
    return p01_sensor_requirements;
}
