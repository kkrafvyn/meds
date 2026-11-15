#include <errno.h>

#include "mdp/mdp_safe_state.h"

static enum mdp_safe_state_id current_state = MDP_SAFE_STATE_NORMAL;
static enum mdp_fault_class latched_fault = MDP_FAULT_NONE;
static bool latched;

int mdp_safe_state_reset(void)
{
    current_state = MDP_SAFE_STATE_NORMAL;
    latched_fault = MDP_FAULT_NONE;
    latched = false;
    return 0;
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
    current_state = state;
    if (state == MDP_SAFE_STATE_LATCHED_FAULT ||
        state == MDP_SAFE_STATE_SECURITY_BLOCKED ||
        state == MDP_SAFE_STATE_POWER_UNSAFE) {
        latched = true;
        latched_fault = fault;
    }
    return 0;
}

int mdp_safe_state_clear_if(enum mdp_safe_state_id state)
{
    if (latched) {
        return -EACCES;
    }
    if (current_state != state) {
        return -EINVAL;
    }
    current_state = MDP_SAFE_STATE_NORMAL;
    return 0;
}

enum mdp_safe_state_id mdp_safe_state_current(void)
{
    return current_state;
}

enum mdp_fault_class mdp_safe_state_latched_fault(void)
{
    return latched_fault;
}

bool mdp_safe_state_is_latched(void)
{
    return latched;
}
