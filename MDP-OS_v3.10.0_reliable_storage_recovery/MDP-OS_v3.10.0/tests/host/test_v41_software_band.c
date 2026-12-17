#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_ai_provenance.h"
#include "mdp/mdp_fleet_ops.h"
#include "mdp/mdp_hmi_policy.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_meddata_context.h"
#include "mdp/mdp_meddata_observation.h"
#include "mdp/mdp_proto_client.h"
#include "mdp/mdp_storage_policy.h"

static void test_meddata_hl7_11073(void)
{
    struct mdp_measurement m = {
        .parameter = MDP_PARAM_HEART_RATE,
        .quality = MDP_QUALITY_VALID,
        .value = 80.0f,
        .unit = "bpm",
        .source = "t",
        .timestamp_uptime_ms = 1U,
        .sequence = 1U
    };
    struct mdp_meddata_observation obs;
    uint8_t buf[256];
    size_t len = 0U;
    struct mdp_meddata_export_request req;

    mdp_meddata_reset_for_test();
    assert(mdp_meddata_observation_from_measurement(&m, "LOINC", "8867-4", &obs) == 0);
    req.observations = &obs;
    req.observation_count = 1U;
    req.format = MDP_MEDDATA_EXPORT_HL7;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == 0);
    assert(strstr((char *)buf, "ORU^R01") != NULL);
    req.format = MDP_MEDDATA_EXPORT_IEEE11073;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == 0);
    assert(strstr((char *)buf, "11073-METRIC-LIST") != NULL);
}

static void test_proto_clients(void)
{
    struct mdp_proto_endpoint ep = {
        .kind = MDP_PROTO_MQTT, .host = "broker.local", .port = 1883
    };

    assert(mdp_proto_reset(MDP_PROTO_MQTT) == 0);
    assert(mdp_proto_publish(MDP_PROTO_MQTT, "t", (const uint8_t *)"x", 1U) == -ENOTCONN);
    assert(mdp_proto_connect(&ep) == -ENOTSUP);
    assert(mdp_proto_state(MDP_PROTO_MQTT) == MDP_PROTO_IDLE);
    assert(mdp_proto_publish(MDP_PROTO_MQTT, "t", (const uint8_t *)"x", 1U) == -ENOTCONN);
    ep.kind = MDP_PROTO_HTTPS; assert(mdp_proto_connect(&ep) == -ENOTSUP);
    ep.kind = MDP_PROTO_WEBSOCKET; assert(mdp_proto_connect(&ep) == -ENOTSUP);
    ep.kind = MDP_PROTO_COAP; assert(mdp_proto_connect(&ep) == -ENOTSUP);
}

static void test_hmi_policy(void)
{
    struct mdp_hmi_responsiveness r;

    assert(mdp_hmi_policy_reset() == 0);
    assert(mdp_hmi_note_frame_time(10U, 16U, &r) == 0);
    assert(mdp_hmi_note_frame_time(30U, 16U, &r) == -ETIMEDOUT);
    assert(mdp_hmi_set_display_failed(true) == 0);
    assert(mdp_hmi_display_failure_fallback_active());
    assert(mdp_hmi_set_locale("de-DE") == 0);
    assert(strcmp(mdp_hmi_locale(), "de-DE") == 0);
}

static void test_storage_policy(void)
{
    struct mdp_storage_wear w;
    struct mdp_storage_retention pol = { .max_age_days = 30U, .max_records = 100U };

    assert(mdp_storage_policy_reset() == 0);
    assert(mdp_storage_policy_note_write(64U) == 0);
    assert(mdp_storage_policy_note_erase() == 0);
    assert(mdp_storage_policy_get_wear(&w) == 0);
    assert(w.bytes_written == 64U);
    assert(w.erase_cycles_est == 1U);
    assert(mdp_storage_policy_set_retention(&pol) == 0);
    assert(mdp_storage_policy_record_expired(31U, 0U));
    assert(!mdp_storage_policy_record_expired(10U, 5U));
}

static void test_fleet_ops(void)
{
    struct mdp_usage_stats u;

    assert(mdp_fleet_ops_reset() == 0);
    assert(mdp_fleet_ops_note_power_cycle() == 0);
    assert(mdp_fleet_ops_note_operating_hour() == 0);
    assert(mdp_fleet_ops_note_alarm() == 0);
    assert(mdp_fleet_ops_get_usage(&u) == 0);
    assert(u.power_cycles == 1U);
    assert(mdp_fleet_ops_remote_log_enqueue("boot") == 0);
    assert(mdp_fleet_ops_remote_log_pending() == 1U);
    assert(mdp_fleet_ops_set_decommissioned(true) == 0);
    assert(mdp_fleet_ops_note_power_cycle() == -EACCES);
    assert(mdp_fleet_ops_remote_log_enqueue("after") == -EACCES);
}

static void test_ai_provenance(void)
{
    struct mdp_ai_provenance p = {
        .model_id = "demo",
        .model_version = "1.0",
        .dataset_id = "ds1",
        .train_digest_hex = "abc",
        .schema_version = 3U
    };
    struct mdp_ai_provenance got;

    assert(mdp_ai_provenance_reset() == 0);
    assert(mdp_ai_provenance_set(&p) == 0);
    assert(mdp_ai_provenance_get(&got) == 0);
    assert(mdp_ai_provenance_compatible(3U));
    assert(!mdp_ai_provenance_compatible(2U));
    assert(mdp_ai_regression_check(1.0f, 1.05f, 0.1f) == 0);
    assert(mdp_ai_regression_check(1.0f, 1.5f, 0.1f) == -ERANGE);
}

int main(void)
{
    test_meddata_hl7_11073();
    test_proto_clients();
    test_hmi_policy();
    test_storage_policy();
    test_fleet_ops();
    test_ai_provenance();
    puts("v41_software_band: PASS");
    return 0;
}
