#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "mdp/mdp_alarm.h"
#include "mdp/mdp_safety.h"

struct output_state {
    bool visual;
    bool audible;
    enum mdp_alarm_priority priority;
    unsigned int visual_calls;
    unsigned int audible_calls;
};

static int set_visual(void *context, bool active, enum mdp_alarm_priority priority)
{
    struct output_state *state = context;
    state->visual = active;
    state->priority = priority;
    state->visual_calls++;
    return 0;
}

static int set_audible(void *context, bool active)
{
    struct output_state *state = context;
    state->audible = active;
    state->audible_calls++;
    return 0;
}

static const struct mdp_alarm_output_ops output_ops = {
    .set_visual = set_visual,
    .set_audible = set_audible
};

static void test_alarm_lifecycle(void)
{
    struct output_state output = {0};
    struct mdp_alarm_status status;
    const struct mdp_alarm_definition ack_alarm = {
        .id = 1U,
        .name = "test-ack-alarm",
        .priority = MDP_ALARM_PRIORITY_HIGH,
        .latch_until_manual_clear = false,
        .audible_until_acknowledged = true,
        .silence_allowed = true,
        .max_silence_ms = 2000U
    };
    const struct mdp_alarm_definition latched_alarm = {
        .id = 2U,
        .name = "test-latched-alarm",
        .priority = MDP_ALARM_PRIORITY_CRITICAL,
        .latch_until_manual_clear = true,
        .audible_until_acknowledged = false,
        .silence_allowed = false,
        .max_silence_ms = 0U
    };

    assert(mdp_alarm_init(&output_ops, &output) == 0);
    assert(mdp_alarm_outputs_ready());
    assert(mdp_alarm_register(&ack_alarm) == 0);
    assert(mdp_alarm_register(&ack_alarm) == -EALREADY);
    assert(mdp_alarm_register(&latched_alarm) == 0);
    assert(mdp_alarm_count() == 2U);

    assert(mdp_alarm_set_condition(1U, true, 42, 100U) == 0);
    assert(output.visual && output.audible);
    assert(output.priority == MDP_ALARM_PRIORITY_HIGH);
    assert(mdp_alarm_get_status(1U, &status) == 0);
    assert(status.active && status.condition_active && !status.acknowledged);
    assert(status.source_value == 42);

    assert(mdp_alarm_acknowledge(1U, 110U) == 0);
    assert(!output.audible);
    assert(mdp_alarm_get_status(1U, &status) == 0);
    assert(status.acknowledged);

    assert(mdp_alarm_set_condition(1U, false, 0, 120U) == 0);
    assert(!output.visual && !output.audible);
    assert(mdp_alarm_clear(1U, 121U) == 0);

    assert(mdp_alarm_set_condition(2U, true, -7, 200U) == 0);
    assert(output.visual && output.audible);
    assert(output.priority == MDP_ALARM_PRIORITY_CRITICAL);
    assert(mdp_alarm_set_condition(2U, false, 0, 210U) == 0);
    assert(mdp_alarm_get_status(2U, &status) == 0);
    assert(status.active && !status.condition_active);
    assert(mdp_alarm_clear(2U, 220U) == 0);
    assert(!output.visual && !output.audible);
    assert(mdp_alarm_get_status(2U, &status) == 0);
    assert(!status.active);
}

static void test_alarm_silence_policy(void)
{
    struct output_state output = {0};
    struct mdp_alarm_status status;
    const struct mdp_alarm_definition definition = {
        .id = 3U,
        .name = "silence-test",
        .priority = MDP_ALARM_PRIORITY_MEDIUM,
        .latch_until_manual_clear = false,
        .audible_until_acknowledged = false,
        .silence_allowed = true,
        .max_silence_ms = 1000U
    };

    assert(mdp_alarm_init(&output_ops, &output) == 0);
    assert(mdp_alarm_register(&definition) == 0);
    assert(mdp_alarm_set_condition(3U, true, 1, 100U) == 0);
    assert(output.audible);
    assert(mdp_alarm_silence(3U, 1001U, 101U) == -EPERM);
    assert(mdp_alarm_silence(3U, 500U, 100U) == 0);
    assert(!output.audible);
    assert(mdp_alarm_get_status(3U, &status) == 0);
    assert(status.silenced && status.silence_until_ms == 600U);
    assert(mdp_alarm_poll(599U) == 0);
    assert(!output.audible);
    assert(mdp_alarm_poll(600U) == 0);
    assert(output.audible);
    assert(mdp_alarm_silence(3U, 0U, 601U) == -EINVAL);
    assert(mdp_alarm_set_condition(3U, false, 0, 602U) == 0);
    assert(!output.visual && !output.audible);
}

static void test_alarm_without_outputs(void)
{
    const struct mdp_alarm_definition definition = {
        .id = 4U,
        .name = "no-output-test",
        .priority = MDP_ALARM_PRIORITY_LOW,
        .latch_until_manual_clear = false,
        .audible_until_acknowledged = false,
        .silence_allowed = false,
        .max_silence_ms = 0U
    };
    assert(mdp_alarm_init(NULL, NULL) == 0);
    assert(!mdp_alarm_outputs_ready());
    assert(mdp_alarm_register(&definition) == 0);
    /* State is retained, but missing audible/visual outputs are not reported as success. */
    assert(mdp_alarm_set_condition(4U, true, 0, 10U) == -ENODEV);
    struct mdp_alarm_status status;
    assert(mdp_alarm_get_status(4U, &status) == 0);
    assert(status.active);
}

static void test_safety_heartbeat_supervisor(void)
{
    struct mdp_safety_snapshot snapshot;
    struct mdp_safety_task_status status;
    const struct mdp_safety_task_definition required = {
        .id = 1U, .name = "acquisition", .heartbeat_deadline_ms = 100U, .required = true
    };
    const struct mdp_safety_task_definition optional = {
        .id = 2U, .name = "telemetry", .heartbeat_deadline_ms = 500U, .required = false
    };

    assert(mdp_safety_init() == 0);
    assert(mdp_safety_register_task(&required) == 0);
    assert(mdp_safety_register_task(&optional) == 0);
    assert(mdp_safety_register_task(&required) == -EALREADY);
    assert(mdp_safety_check(100U, &snapshot) == -ETIMEDOUT);
    assert(!snapshot.all_required_healthy && snapshot.overdue_tasks == 2U);

    assert(mdp_safety_heartbeat(1U, 100U) == 0);
    assert(mdp_safety_check(200U, &snapshot) == 0);
    assert(snapshot.all_required_healthy && snapshot.overdue_tasks == 1U);

    assert(mdp_safety_check(201U, &snapshot) == -ETIMEDOUT);
    assert(!snapshot.all_required_healthy && snapshot.overdue_tasks == 2U);
    assert(mdp_safety_get_task_status(1U, &status) == 0);
    assert(status.overdue);
    assert(mdp_safety_heartbeat(999U, 202U) == -ENOENT);
    assert(mdp_safety_check(0U, NULL) == -EINVAL);
}

int main(void)
{
    test_alarm_lifecycle();
    test_alarm_silence_policy();
    test_alarm_without_outputs();
    test_safety_heartbeat_supervisor();
    puts("alarm_safety: PASS");
    return 0;
}
