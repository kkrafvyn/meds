#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_zigbee.h"

#if defined(CONFIG_MDP_ZIGBEE)
K_MUTEX_DEFINE(zigbee_lock);
static struct mdp_zigbee_port_ops port_ops;
static void *port_context;
static bool port_registered;
static bool stack_started;
static enum mdp_zigbee_role active_role;
static bool port_busy;

int mdp_zigbee_register_port(const struct mdp_zigbee_port_ops *ops, void *context)
{
    if (ops == NULL || ops->start == NULL || ops->stop == NULL ||
        ops->commission == NULL || ops->leave_network == NULL ||
        ops->publish_device_status == NULL || ops->status_get == NULL) return -EINVAL;
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (port_registered || stack_started) { k_mutex_unlock(&zigbee_lock); return -EALREADY; }
    port_ops = *ops;
    port_context = context;
    port_registered = true;
    k_mutex_unlock(&zigbee_lock);
    return 0;
}

int mdp_zigbee_start(enum mdp_zigbee_role role)
{
    int rc;
    if ((unsigned int)role > (unsigned int)MDP_ZIGBEE_ROLE_COORDINATOR) return -EINVAL;
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered) { k_mutex_unlock(&zigbee_lock); return -ENODEV; }
    if (stack_started) { k_mutex_unlock(&zigbee_lock); return -EALREADY; }
    if (port_busy) { k_mutex_unlock(&zigbee_lock); return -EBUSY; }
    port_busy = true;
    k_mutex_unlock(&zigbee_lock);
    rc = port_ops.start(port_context, role);
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    port_busy = false;
    if (rc == 0) { active_role = role; stack_started = true; }
    k_mutex_unlock(&zigbee_lock);
    return rc;
}

int mdp_zigbee_stop(void)
{
    int rc;
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&zigbee_lock); return -EALREADY; }
    if (port_busy) { k_mutex_unlock(&zigbee_lock); return -EBUSY; }
    port_busy = true;
    k_mutex_unlock(&zigbee_lock);
    rc = port_ops.stop(port_context);
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    port_busy = false;
    if (rc == 0) stack_started = false;
    k_mutex_unlock(&zigbee_lock);
    return rc;
}

int mdp_zigbee_commission(uint16_t timeout_seconds, bool local_authorized)
{
    if (!local_authorized) return -EACCES;
    if (timeout_seconds == 0U || timeout_seconds > 900U) return -EINVAL;
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&zigbee_lock); return -ENOTCONN; }
    k_mutex_unlock(&zigbee_lock);
    return port_ops.commission(port_context, timeout_seconds);
}

int mdp_zigbee_leave_network(void)
{
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&zigbee_lock); return -ENOTCONN; }
    k_mutex_unlock(&zigbee_lock);
    return port_ops.leave_network(port_context);
}

int mdp_zigbee_publish_device_status(const struct mdp_zigbee_device_status *status)
{
    if (status == NULL || (status->battery_valid && status->battery_percent > 100U)) return -EINVAL;
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered || !stack_started) { k_mutex_unlock(&zigbee_lock); return -ENOTCONN; }
    k_mutex_unlock(&zigbee_lock);
    /* Only non-clinical device-maintenance metadata is exposed through this API. */
    return port_ops.publish_device_status(port_context, status);
}

int mdp_zigbee_status_get(struct mdp_zigbee_status *status)
{
    if (status == NULL) return -EINVAL;
    memset(status, 0, sizeof(*status));
    k_mutex_lock(&zigbee_lock, K_FOREVER);
    if (!port_registered) { k_mutex_unlock(&zigbee_lock); return -ENODEV; }
    status->stack_started = stack_started;
    status->role = active_role;
    k_mutex_unlock(&zigbee_lock);
    {
        int rc = port_ops.status_get(port_context, status);
        if (rc == 0) {
            k_mutex_lock(&zigbee_lock, K_FOREVER);
            status->stack_started = stack_started;
            status->role = active_role;
            k_mutex_unlock(&zigbee_lock);
        }
        return rc;
    }
}
#else
int mdp_zigbee_register_port(const struct mdp_zigbee_port_ops *ops, void *context)
{ (void)ops; (void)context; return -ENOTSUP; }
int mdp_zigbee_start(enum mdp_zigbee_role role) { (void)role; return -ENOTSUP; }
int mdp_zigbee_stop(void) { return -ENOTSUP; }
int mdp_zigbee_commission(uint16_t timeout_seconds, bool local_authorized)
{ (void)timeout_seconds; (void)local_authorized; return -ENOTSUP; }
int mdp_zigbee_leave_network(void) { return -ENOTSUP; }
int mdp_zigbee_publish_device_status(const struct mdp_zigbee_device_status *status)
{ (void)status; return -ENOTSUP; }
int mdp_zigbee_status_get(struct mdp_zigbee_status *status)
{ if (status != NULL) memset(status, 0, sizeof(*status)); return -ENOTSUP; }
#endif
