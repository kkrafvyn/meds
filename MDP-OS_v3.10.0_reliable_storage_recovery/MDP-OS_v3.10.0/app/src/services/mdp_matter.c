#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_matter.h"

#if defined(CONFIG_MDP_MATTER)
K_MUTEX_DEFINE(matter_lock);
static struct mdp_matter_port_ops port_ops;
static void *port_context;
static bool port_registered;
static bool stack_started;
static bool port_busy;

int mdp_matter_register_port(const struct mdp_matter_port_ops *ops, void *context)
{
    if (ops == NULL || ops->start == NULL || ops->stop == NULL ||
        ops->publish_operational_status == NULL ||
        ops->open_commissioning_window == NULL ||
        ops->close_commissioning_window == NULL || ops->status_get == NULL) return -EINVAL;

    k_mutex_lock(&matter_lock, K_FOREVER);
    if (port_registered || stack_started) { k_mutex_unlock(&matter_lock); return -EALREADY; }
    port_ops = *ops;
    port_context = context;
    port_registered = true;
    k_mutex_unlock(&matter_lock);
    return 0;
}

int mdp_matter_start(void)
{
    int rc;
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered) { k_mutex_unlock(&matter_lock); return -ENODEV; }
    if (stack_started) { k_mutex_unlock(&matter_lock); return -EALREADY; }
    if (port_busy) { k_mutex_unlock(&matter_lock); return -EBUSY; }
    port_busy = true;
    k_mutex_unlock(&matter_lock);
    rc = port_ops.start(port_context);
    k_mutex_lock(&matter_lock, K_FOREVER);
    port_busy = false;
    if (rc == 0) stack_started = true;
    k_mutex_unlock(&matter_lock);
    return rc;
}

int mdp_matter_stop(void)
{
    int rc;
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&matter_lock); return -EALREADY; }
    if (port_busy) { k_mutex_unlock(&matter_lock); return -EBUSY; }
    port_busy = true;
    k_mutex_unlock(&matter_lock);
    rc = port_ops.stop(port_context);
    k_mutex_lock(&matter_lock, K_FOREVER);
    port_busy = false;
    if (rc == 0) stack_started = false;
    k_mutex_unlock(&matter_lock);
    return rc;
}

int mdp_matter_publish_operational_status(
    const struct mdp_matter_operational_status *status)
{
    if (status == NULL || (status->battery_valid && status->battery_percent > 100U)) return -EINVAL;
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&matter_lock); return -ENOTCONN; }
    k_mutex_unlock(&matter_lock);
    /* Deliberately restricted to device-operational metadata, not patient measurements. */
    return port_ops.publish_operational_status(port_context, status);
}

int mdp_matter_open_commissioning_window(uint16_t timeout_seconds,
                                          bool local_authorized)
{
    if (!local_authorized) return -EACCES;
    if (timeout_seconds == 0U || timeout_seconds > 900U) return -EINVAL;
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&matter_lock); return -ENOTCONN; }
    k_mutex_unlock(&matter_lock);
    return port_ops.open_commissioning_window(port_context, timeout_seconds);
}

int mdp_matter_close_commissioning_window(void)
{
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&matter_lock); return -ENOTCONN; }
    k_mutex_unlock(&matter_lock);
    return port_ops.close_commissioning_window(port_context);
}

int mdp_matter_status_get(struct mdp_matter_status *status)
{
    if (status == NULL) return -EINVAL;
    memset(status, 0, sizeof(*status));
    k_mutex_lock(&matter_lock, K_FOREVER);
    if (!port_registered) { k_mutex_unlock(&matter_lock); return -ENODEV; }
    status->stack_started = stack_started;
    k_mutex_unlock(&matter_lock);
    {
        int rc = port_ops.status_get(port_context, status);
        if (rc == 0) {
            k_mutex_lock(&matter_lock, K_FOREVER);
            status->stack_started = stack_started;
            k_mutex_unlock(&matter_lock);
        }
        return rc;
    }
}
#else
int mdp_matter_register_port(const struct mdp_matter_port_ops *ops, void *context)
{ (void)ops; (void)context; return -ENOTSUP; }
int mdp_matter_start(void) { return -ENOTSUP; }
int mdp_matter_stop(void) { return -ENOTSUP; }
int mdp_matter_publish_operational_status(const struct mdp_matter_operational_status *status)
{ (void)status; return -ENOTSUP; }
int mdp_matter_open_commissioning_window(uint16_t timeout_seconds, bool local_authorized)
{ (void)timeout_seconds; (void)local_authorized; return -ENOTSUP; }
int mdp_matter_close_commissioning_window(void) { return -ENOTSUP; }
int mdp_matter_status_get(struct mdp_matter_status *status)
{ if (status != NULL) memset(status, 0, sizeof(*status)); return -ENOTSUP; }
#endif
