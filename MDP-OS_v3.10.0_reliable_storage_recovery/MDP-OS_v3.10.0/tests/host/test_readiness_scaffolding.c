#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_ai_model_deploy.h"
#include "mdp/mdp_ai_preprocess.h"
#include "mdp/mdp_cellular_modem.h"
#include "mdp/mdp_connectivity_manager.h"
#include "mdp/mdp_crypto.h"
#include "mdp/mdp_fleet_rdm.h"
#include "mdp/mdp_power_recovery.h"
#include "mdp/mdp_profile.h"
#include "mdp/mdp_safe_state.h"
#include "mdp/mdp_sensor_plausibility.h"

static void test_connectivity_and_cellular(void)
{
    struct mdp_connectivity_health health;

    assert(mdp_connectivity_manager_reset() == 0);
    assert(mdp_connectivity_manager_set_preferred_link(3U) == 0);
    assert(mdp_connectivity_manager_select_active() == 0);
    assert(mdp_connectivity_manager_note_connect_attempt() == 0);
    assert(mdp_connectivity_manager_note_auth_failure() == 0);
    assert(mdp_connectivity_manager_next_backoff_s() >= 2U);
    assert(mdp_connectivity_manager_get_health(&health) == 0);
    assert(health.connect_attempts == 1U);
    assert(health.auth_failures == 1U);

    assert(mdp_cellular_modem_reset() == 0);
    assert(mdp_cellular_modem_request_attach() == 0);
    assert(mdp_cellular_modem_request_data() == 0);
    assert(mdp_cellular_modem_get_state() == MDP_CELLULAR_STATE_DATA_READY);
}

static void test_safety_and_power(void)
{
    struct mdp_plausibility_limits limits = {
        .min_value = 0.0f,
        .max_value = 100.0f,
        .max_rate_of_change = 10.0f,
        .stuck_samples = 3U
    };
    struct mdp_plausibility_state state;
    enum mdp_plausibility_result result;
    struct mdp_power_recovery_report report;

    memset(&state, 0, sizeof(state));
    assert(mdp_safe_state_reset() == 0);
    assert(mdp_safe_state_for_fault(MDP_FAULT_SECURITY) == MDP_SAFE_STATE_SECURITY_BLOCKED);
    assert(mdp_safe_state_enter(MDP_SAFE_STATE_SECURITY_BLOCKED, MDP_FAULT_SECURITY) == 0);
    assert(mdp_safe_state_is_latched());
    assert(mdp_safe_state_clear_if(MDP_SAFE_STATE_SECURITY_BLOCKED) == -EACCES);

    assert(mdp_sensor_plausibility_check(50.0f, &limits, &state, &result) == 0);
    assert(mdp_sensor_plausibility_check(150.0f, &limits, &state, &result) == -ERANGE);

    assert(mdp_power_recovery_reset() == 0);
    assert(mdp_power_recovery_mark(MDP_POWER_RECOVERY_STORAGE_OK, 0) == 0);
    assert(mdp_power_recovery_mark(MDP_POWER_RECOVERY_CONFIG_OK, 0) == 0);
    assert(!mdp_power_recovery_is_complete(MDP_POWER_RECOVERY_STORAGE_OK |
                                           MDP_POWER_RECOVERY_CONFIG_OK |
                                           MDP_POWER_RECOVERY_OTA_OK));
    assert(mdp_power_recovery_mark(MDP_POWER_RECOVERY_OTA_OK, 0) == 0);
    assert(mdp_power_recovery_is_complete(MDP_POWER_RECOVERY_STORAGE_OK |
                                          MDP_POWER_RECOVERY_CONFIG_OK |
                                          MDP_POWER_RECOVERY_OTA_OK));
    assert(mdp_power_recovery_get(&report) == 0);
    assert(report.complete);
}

static void test_ai_and_fleet(void)
{
    struct mdp_ai_preprocess_config cfg = {
        .schema_version = 1U,
        .feature_count = 2U,
        .scale = 2.0f,
        .offset = 1.0f
    };
    float in[2] = { 1.0f, 2.0f };
    float out[2];
    uint8_t payload[] = { 9, 8, 7, 6 };
    uint8_t digest[MDP_CRYPTO_SHA256_BYTES];
    struct mdp_ai_model_artifact artifact;
    struct mdp_fleet_inventory inv;
    struct mdp_device_profile engineering = {
        .product_id = "ENG",
        .intended_use_class = MDP_USE_CLASS_ENGINEERING
    };
    struct mdp_device_profile clinical = {
        .product_id = "CLIN",
        .intended_use_class = MDP_USE_CLASS_PATIENT_MONITOR,
        .evidence_pack_id = "pack"
    };

    assert(mdp_ai_preprocess_normalize(in, 2U, &cfg, 1U, out, 2U) == 0);
    assert(out[0] == 3.0f);
    assert(mdp_ai_preprocess_normalize(in, 2U, &cfg, 2U, out, 2U) == -ENOTSUP);

    assert(mdp_crypto_sha256(payload, sizeof(payload), digest) == 0);
    memset(&artifact, 0, sizeof(artifact));
    artifact.model_id = "m1";
    artifact.model_version = "1";
    artifact.payload = payload;
    artifact.payload_length = sizeof(payload);
    artifact.sha256 = digest;
    artifact.input_schema_version = 1U;
    assert(mdp_ai_model_deploy_reset() == 0);
    assert(mdp_ai_model_deploy_stage(&artifact) == 0);
    assert(mdp_ai_model_deploy_activate_staged() == 0);
    assert(mdp_ai_model_deploy_has_active());
    digest[0] ^= 1U;
    assert(mdp_ai_model_deploy_stage(&artifact) == -EBADMSG);

    assert(mdp_fleet_rdm_reset() == 0);
    assert(mdp_fleet_rdm_set_update_eligible(true) == -EACCES);
    assert(mdp_fleet_rdm_set_session_authenticated(true) == 0);
    assert(mdp_fleet_rdm_set_update_eligible(true) == 0);
    assert(mdp_fleet_rdm_set_inventory(4U, 313U) == 0);
    assert(mdp_fleet_rdm_get_inventory(&inv) == 0);
    assert(inv.update_eligible);

    assert(mdp_profile_production_gate(&engineering, false, false) == 0);
    assert(mdp_profile_production_gate(&clinical, false, true) == -EACCES);
    assert(mdp_profile_production_gate(&clinical, true, true) == 0);
}

int main(void)
{
    test_connectivity_and_cellular();
    test_safety_and_power();
    test_ai_and_fleet();
    puts("readiness_scaffolding: PASS");
    return 0;
}
