#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

#include "mdp/mdp_alarm_supervisor.h"

struct fake_alarm_path {
    bool fallback_active;
    bool feedback_healthy;
    unsigned int assertions;
    unsigned int releases;
    enum mdp_alarm_supervisor_fault last_fault;
};

static int set_fallback(void *context, bool active,
                        enum mdp_alarm_supervisor_fault reason)
{
    struct fake_alarm_path *path = context;
    path->fallback_active = active;
    path->last_fault = reason;
    if (active) path->assertions++;
    else path->releases++;
    return 0;
}

static int feedback_ok(void *context, bool *ok)
{
    struct fake_alarm_path *path = context;
    *ok = path->feedback_healthy;
    return 0;
}

static const struct mdp_alarm_supervisor_ops ops = {
    .set_fallback = set_fallback,
    .feedback_ok = feedback_ok,
};

int main(void)
{
    struct fake_alarm_path path = { .feedback_healthy = true };
    struct mdp_alarm_supervisor_status status;

    assert(mdp_alarm_supervisor_init(&ops, &path, 100U) == 0);
    assert(mdp_alarm_supervisor_heartbeat(1000U) == 0);
    assert(mdp_alarm_supervisor_poll(1050U, 0) == 0);
    assert(!path.fallback_active);

    /* Stale main-loop heartbeat asserts and latches the fallback path. */
    assert(mdp_alarm_supervisor_poll(1101U, 0) == -EHOSTDOWN);
    assert(path.fallback_active);
    assert(path.last_fault == MDP_ALARM_SUPERVISOR_FAULT_HEARTBEAT);
    assert(mdp_alarm_supervisor_get_status(&status) == 0);
    assert(status.fault_latched && status.fallback_asserted);

    /* A fresh heartbeat alone must not clear a latched fault. */
    assert(mdp_alarm_supervisor_heartbeat(1200U) == 0);
    assert(mdp_alarm_supervisor_poll(1201U, 0) == -EALREADY);
    assert(mdp_alarm_supervisor_recover(1201U, 0) == 0);
    assert(!path.fallback_active);

    /* Primary alarm-output failure independently asserts fallback. */
    assert(mdp_alarm_supervisor_heartbeat(1300U) == 0);
    assert(mdp_alarm_supervisor_poll(1301U, -EIO) == -EHOSTDOWN);
    assert(path.last_fault == MDP_ALARM_SUPERVISOR_FAULT_PRIMARY_OUTPUT);
    assert(mdp_alarm_supervisor_heartbeat(1400U) == 0);
    assert(mdp_alarm_supervisor_recover(1401U, 0) == 0);

    /* Failed physical feedback also asserts fallback and prevents recovery. */
    path.feedback_healthy = false;
    assert(mdp_alarm_supervisor_heartbeat(1500U) == 0);
    assert(mdp_alarm_supervisor_poll(1501U, 0) == -EHOSTDOWN);
    assert(path.last_fault == MDP_ALARM_SUPERVISOR_FAULT_FEEDBACK);
    assert(mdp_alarm_supervisor_heartbeat(1600U) == 0);
    assert(mdp_alarm_supervisor_recover(1601U, 0) == -EIO);

    puts("alarm_supervisor: PASS");
    return 0;
}
