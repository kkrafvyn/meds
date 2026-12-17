#include <errno.h>
#include <zephyr/kernel.h>
#include "mdp/mdp_safe_state.h"

K_MUTEX_DEFINE(state_lock);
static enum mdp_safe_state_id current_state = MDP_SAFE_STATE_NORMAL;
static enum mdp_fault_class latched_fault = MDP_FAULT_NONE;
static bool latched;

/* Thread-context API. Reset is a service/boot operation, not automatic recovery. */
int mdp_safe_state_reset(void)
{
    k_mutex_lock(&state_lock, K_FOREVER);
    current_state = MDP_SAFE_STATE_NORMAL; latched_fault = MDP_FAULT_NONE; latched = false;
    k_mutex_unlock(&state_lock); return 0;
}
enum mdp_safe_state_id mdp_safe_state_for_fault(enum mdp_fault_class fault)
{
    switch (fault) {
    case MDP_FAULT_SENSOR: return MDP_SAFE_STATE_SENSOR_DEGRADED;
    case MDP_FAULT_COMMS: return MDP_SAFE_STATE_COMMS_DEGRADED;
    case MDP_FAULT_STORAGE: return MDP_SAFE_STATE_STORAGE_DEGRADED;
    case MDP_FAULT_SECURITY: return MDP_SAFE_STATE_SECURITY_BLOCKED;
    case MDP_FAULT_POWER: return MDP_SAFE_STATE_POWER_UNSAFE;
    default: return MDP_SAFE_STATE_NORMAL;
    }
}
int mdp_safe_state_enter(enum mdp_safe_state_id state, enum mdp_fault_class fault)
{
    if (state < MDP_SAFE_STATE_NORMAL || state > MDP_SAFE_STATE_LATCHED_FAULT ||
        fault < MDP_FAULT_NONE || fault > MDP_FAULT_POWER) return -EINVAL;
    k_mutex_lock(&state_lock, K_FOREVER);
    /* Enum order defines severity; retain the first cause at equal severity. */
    if (!latched || state > current_state) {
        current_state = state;
        if (state >= MDP_SAFE_STATE_SECURITY_BLOCKED) { latched = true; latched_fault = fault; }
    }
    k_mutex_unlock(&state_lock); return 0;
}
int mdp_safe_state_clear_if(enum mdp_safe_state_id state)
{
    int rc = 0; k_mutex_lock(&state_lock, K_FOREVER);
    if (latched) rc = -EACCES;
    else if (current_state != state) rc = -EINVAL;
    else current_state = MDP_SAFE_STATE_NORMAL;
    k_mutex_unlock(&state_lock); return rc;
}
enum mdp_safe_state_id mdp_safe_state_current(void)
{ k_mutex_lock(&state_lock,K_FOREVER); enum mdp_safe_state_id s=current_state; k_mutex_unlock(&state_lock); return s; }
enum mdp_fault_class mdp_safe_state_latched_fault(void)
{ k_mutex_lock(&state_lock,K_FOREVER); enum mdp_fault_class f=latched_fault; k_mutex_unlock(&state_lock); return f; }
bool mdp_safe_state_is_latched(void)
{ k_mutex_lock(&state_lock,K_FOREVER); bool l=latched; k_mutex_unlock(&state_lock); return l; }
