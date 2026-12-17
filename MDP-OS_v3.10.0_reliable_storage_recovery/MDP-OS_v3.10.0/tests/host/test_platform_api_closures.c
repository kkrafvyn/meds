#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_ai_monitor.h"
#include "mdp/mdp_appfw.h"
#include "mdp/mdp_meddata_context.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_meddata_observation.h"
#include "mdp/mdp_power.h"
#include "mdp/mdp_rbac.h"
#include "mdp/mdp_safe_state.h"
#include "mdp/mdp_schedule.h"
#include "mdp/mdp_sensor_fusion.h"
#include "mdp/mdp_service.h"

static int g_start_count;
static int g_stop_count;
static int g_mod_init;

static int svc_start(void)
{
    g_start_count++;
    return 0;
}

static int svc_stop(void)
{
    g_stop_count++;
    return 0;
}

static int mod_init(void)
{
    g_mod_init++;
    return 0;
}

static void test_service_lifecycle(void)
{
    struct mdp_service svc = {
        .name = "test",
        .requirement_id = "CORE-009",
        .start = svc_start,
        .stop = svc_stop,
        .state = MDP_SERVICE_STOPPED
    };

    mdp_service_reset_for_test();
    g_start_count = 0;
    g_stop_count = 0;
    assert(mdp_service_register(&svc) == 0);
    assert(mdp_service_register(&svc) == -EALREADY);
    assert(mdp_service_start_all() == 0);
    assert(g_start_count == 1);
    assert(svc.state == MDP_SERVICE_RUNNING);
    assert(mdp_service_stop_all() == 0);
    assert(g_stop_count == 1);
    assert(svc.state == MDP_SERVICE_STOPPED);
}

static void test_power_brownout(void)
{
    struct mdp_power_status st;

    mdp_power_reset();
    (void)mdp_safe_state_reset();
    assert(mdp_power_get_status(&st) == 0);
    assert(!st.battery_state_known && !st.input_telemetry_valid);
    assert(mdp_power_request_state((enum mdp_power_state)99) == -EINVAL);
    assert(mdp_power_set_input_telemetry(true, 12000, 500, 10) == 0);
    assert(mdp_power_get_status(&st) == 0);
    assert(st.input_telemetry_valid && st.input_bus_mv == 12000);
    assert(!st.battery_state_known);
    assert(mdp_power_set_input_telemetry(false, 0, 0, 11) == 0);
    assert(mdp_power_get_status(&st) == 0 && !st.input_telemetry_valid);
    assert(mdp_power_set_battery(true, 50U, 3700) == 0);
    assert(mdp_power_get_status(&st) == 0);
    assert(st.battery_present);
    assert(st.battery_percent == 50U);
    assert(mdp_power_note_brownout(true) == 0);
    assert(mdp_power_get_status(&st) == 0);
    assert(st.brownout_detected);
    assert(st.state == MDP_POWER_STATE_SAFE_SHUTDOWN);
    assert(mdp_power_request_state(MDP_POWER_STATE_RUN) == -EAGAIN);
    assert(mdp_safe_state_current() == MDP_SAFE_STATE_POWER_UNSAFE);
}

static void test_rbac(void)
{
    assert(!mdp_rbac_allow(MDP_RBAC_ROLE_NONE, MDP_RBAC_ACTION_VIEW));
    assert(mdp_rbac_allow(MDP_RBAC_ROLE_OPERATOR, MDP_RBAC_ACTION_VIEW));
    assert(!mdp_rbac_allow(MDP_RBAC_ROLE_OPERATOR, MDP_RBAC_ACTION_PROVISION));
    assert(mdp_rbac_allow(MDP_RBAC_ROLE_MANUFACTURING, MDP_RBAC_ACTION_PROVISION));
    assert(mdp_rbac_allow(MDP_RBAC_ROLE_ADMIN, MDP_RBAC_ACTION_UPDATE));
}

static void test_appfw(void)
{
    static const struct mdp_appfw_module mod = {
        .id = MDP_APPFW_ECG,
        .requirement_id = "APPFW-002",
        .evidence_pack_id = "patient_monitor",
        .init = mod_init
    };

    mdp_appfw_reset_for_test();
    g_mod_init = 0;
    assert(mdp_appfw_register(&mod) == 0);
    assert(mdp_appfw_count() == 1U);
    assert(mdp_appfw_init_all() == 0);
    assert(g_mod_init == 1);
    assert(mdp_appfw_unregister(MDP_APPFW_ECG) == 0);
    assert(mdp_appfw_count() == 0U);
    assert(mdp_appfw_unregister(MDP_APPFW_ECG) == -ENOENT);
}

static void test_meddata_privacy_outbox(void)
{
    struct mdp_measurement m = {
        .parameter = MDP_PARAM_SPO2,
        .quality = MDP_QUALITY_VALID,
        .value = 98.0f,
        .unit = "%",
        .source = "test",
        .timestamp_uptime_ms = 1U,
        .sequence = 1U
    };
    struct mdp_meddata_observation obs;
    struct mdp_meddata_observation deq;
    uint8_t buf[128];
    size_t len = 0U;
    struct mdp_meddata_export_request req;

    mdp_meddata_reset_for_test();
    assert(mdp_meddata_observation_from_measurement(&m, "LOINC", "2708-6", &obs) == 0);
    assert(mdp_meddata_outbox_enqueue(&obs) == 0);
    assert(mdp_meddata_outbox_count() == 1U);
    assert(mdp_meddata_outbox_dequeue(&deq) == 0);
    assert(deq.observation_seq == obs.observation_seq);

    assert(mdp_meddata_privacy_set_export_allowed(false) == 0);
    req.format = MDP_MEDDATA_EXPORT_AUDIT_CSV;
    req.observations = &obs;
    req.observation_count = 1U;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == -EACCES);

    assert(mdp_meddata_privacy_set_export_allowed(true) == 0);
    assert(mdp_meddata_outbox_enqueue(&obs) == 0);
    assert(mdp_meddata_outbox_count() == 1U);
    assert(mdp_meddata_privacy_clear_context() == 0);
    assert(mdp_meddata_outbox_count() == 0U);
}

static void test_fusion(void)
{
    struct mdp_measurement ms[2] = {
        { .parameter = MDP_PARAM_HEART_RATE, .quality = MDP_QUALITY_VALID, .value = 70.0f,
          .unit = "bpm", .source = "a", .timestamp_uptime_ms = 1U, .sequence = 1U },
        { .parameter = MDP_PARAM_HEART_RATE, .quality = MDP_QUALITY_ACCEPTABLE, .value = 74.0f,
          .unit = "bpm", .source = "b", .timestamp_uptime_ms = 2U, .sequence = 2U }
    };
    struct mdp_fusion_input in = { .measurements = ms, .count = 2U, .max_skew_ms = 1U };
    struct mdp_fusion_result out;

    assert(mdp_sensor_fusion_reset() == 0);
    assert(mdp_sensor_fusion_run(&in, &out) == 0);
    assert(out.valid);
    assert(out.fused.value > 71.0f && out.fused.value < 73.0f);
}

static void test_schedule(void)
{
    struct mdp_schedule_entry out[2];
    uint32_t written = 0U;

    assert(mdp_schedule_reset() == 0);
    assert(mdp_schedule_set(MDP_SCHEDULE_CALIBRATION, 30U, 1000U) == 0);
    assert(mdp_schedule_set(MDP_SCHEDULE_MAINTENANCE, 90U, 1000U) == 0);
    assert(!mdp_schedule_any_overdue(1020U));
    assert(mdp_schedule_any_overdue(1040U));
    assert(mdp_schedule_evaluate(1040U, out, 2U, &written) == 0);
    assert(written == 2U);
}

static void test_ai_monitor(void)
{
    struct mdp_ai_latency_sample sample;

    assert(mdp_ai_monitor_reset() == 0);
    assert(mdp_ai_monitor_note_latency(5U, 10U, &sample) == 0);
    assert(!sample.over_budget);
    assert(mdp_ai_monitor_note_latency(20U, 10U, &sample) == -ETIMEDOUT);
    assert(mdp_ai_monitor_over_budget_count() == 1U);
    assert(mdp_ai_monitor_feature_in_distribution(0.5f, 0.0f, 1.0f));
    assert(!mdp_ai_monitor_feature_in_distribution(1.5f, 0.0f, 1.0f));
}

int main(void)
{
    test_service_lifecycle();
    test_power_brownout();
    test_rbac();
    test_appfw();
    test_meddata_privacy_outbox();
    test_fusion();
    test_schedule();
    test_ai_monitor();
    puts("platform_api_closures: PASS");
    return 0;
}
