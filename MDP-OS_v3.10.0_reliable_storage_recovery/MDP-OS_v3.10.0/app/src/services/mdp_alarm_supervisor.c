#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_alarm_supervisor.h"

static struct mdp_alarm_supervisor_ops supervisor_ops;
static void *supervisor_context;
static struct mdp_alarm_supervisor_status supervisor_status;
static struct k_mutex supervisor_lock;

static bool heartbeat_fresh(uint64_t now_ms)
{
    if (!supervisor_status.heartbeat_seen ||
        now_ms < supervisor_status.last_heartbeat_ms) {
        return false;
    }
    return (now_ms - supervisor_status.last_heartbeat_ms) <=
           supervisor_status.heartbeat_timeout_ms;
}

static int assert_fallback(enum mdp_alarm_supervisor_fault fault)
{
    int rc;
    if (supervisor_ops.set_fallback == NULL) {
        supervisor_status.last_output_error = -ENODEV;
        return -ENODEV;
    }
    rc = supervisor_ops.set_fallback(supervisor_context, true, fault);
    if (rc == 0) {
        supervisor_status.fallback_asserted = true;
    } else {
        supervisor_status.last_output_error = rc;
    }
    return rc;
}

static int check_feedback(void)
{
    bool ok = true;
    int rc;
    if (supervisor_ops.feedback_ok == NULL) {
        return 0; /* No feedback circuit was supplied; report this in integration docs. */
    }
    rc = supervisor_ops.feedback_ok(supervisor_context, &ok);
    if (rc != 0) return rc;
    return ok ? 0 : -EIO;
}

int mdp_alarm_supervisor_init(const struct mdp_alarm_supervisor_ops *ops,
                              void *context, uint32_t heartbeat_timeout_ms)
{
    if (ops == NULL || ops->set_fallback == NULL || heartbeat_timeout_ms == 0U) {
        return -EINVAL;
    }
    k_mutex_init(&supervisor_lock);
    k_mutex_lock(&supervisor_lock, K_FOREVER);
    memset(&supervisor_status, 0, sizeof(supervisor_status));
    supervisor_ops = *ops;
    supervisor_context = context;
    supervisor_status.heartbeat_timeout_ms = heartbeat_timeout_ms;
    supervisor_status.initialized = true;
    k_mutex_unlock(&supervisor_lock);
    return 0;
}

int mdp_alarm_supervisor_heartbeat(uint64_t now_ms)
{
    if (!supervisor_status.initialized) return -EACCES;
    k_mutex_lock(&supervisor_lock, K_FOREVER);
    if (supervisor_status.heartbeat_seen &&
        now_ms < supervisor_status.last_heartbeat_ms) {
        k_mutex_unlock(&supervisor_lock);
        return -ERANGE;
    }
    supervisor_status.heartbeat_seen = true;
    supervisor_status.last_heartbeat_ms = now_ms;
    k_mutex_unlock(&supervisor_lock);
    return 0;
}

int mdp_alarm_supervisor_poll(uint64_t now_ms, int primary_output_error)
{
    enum mdp_alarm_supervisor_fault fault = MDP_ALARM_SUPERVISOR_FAULT_NONE;
    int feedback_rc;
    int rc = 0;

    if (!supervisor_status.initialized) return -EACCES;
    k_mutex_lock(&supervisor_lock, K_FOREVER);

    if (!heartbeat_fresh(now_ms)) {
        fault = MDP_ALARM_SUPERVISOR_FAULT_HEARTBEAT;
    } else if (primary_output_error != 0) {
        fault = MDP_ALARM_SUPERVISOR_FAULT_PRIMARY_OUTPUT;
    } else {
        feedback_rc = check_feedback();
        if (feedback_rc != 0) {
            fault = MDP_ALARM_SUPERVISOR_FAULT_FEEDBACK;
            supervisor_status.last_output_error = feedback_rc;
        }
    }

    if (fault != MDP_ALARM_SUPERVISOR_FAULT_NONE) {
        if (!supervisor_status.fault_latched) {
            supervisor_status.fault = fault;
        }
        supervisor_status.fault_latched = true;
        rc = assert_fallback(supervisor_status.fault);
        if (rc == 0) rc = -EHOSTDOWN;
    } else if (supervisor_status.fault_latched) {
        /* Never auto-clear a safety-path fault. */
        rc = -EALREADY;
    }

    k_mutex_unlock(&supervisor_lock);
    return rc;
}

int mdp_alarm_supervisor_recover(uint64_t now_ms, int primary_output_error)
{
    int rc;
    if (!supervisor_status.initialized) return -EACCES;
    k_mutex_lock(&supervisor_lock, K_FOREVER);
    if (!supervisor_status.fault_latched) {
        k_mutex_unlock(&supervisor_lock);
        return -EALREADY;
    }
    if (!heartbeat_fresh(now_ms) || primary_output_error != 0) {
        k_mutex_unlock(&supervisor_lock);
        return -EBUSY;
    }
    rc = check_feedback();
    if (rc != 0) {
        supervisor_status.last_output_error = rc;
        k_mutex_unlock(&supervisor_lock);
        return rc;
    }
    rc = supervisor_ops.set_fallback(supervisor_context, false,
                                     MDP_ALARM_SUPERVISOR_FAULT_NONE);
    if (rc == 0) {
        supervisor_status.fallback_asserted = false;
        supervisor_status.fault_latched = false;
        supervisor_status.fault = MDP_ALARM_SUPERVISOR_FAULT_NONE;
        supervisor_status.last_output_error = 0;
    } else {
        supervisor_status.last_output_error = rc;
    }
    k_mutex_unlock(&supervisor_lock);
    return rc;
}

int mdp_alarm_supervisor_get_status(struct mdp_alarm_supervisor_status *status)
{
    if (status == NULL) return -EINVAL;
    if (!supervisor_status.initialized) return -EACCES;
    k_mutex_lock(&supervisor_lock, K_FOREVER);
    *status = supervisor_status;
    k_mutex_unlock(&supervisor_lock);
    return 0;
}
