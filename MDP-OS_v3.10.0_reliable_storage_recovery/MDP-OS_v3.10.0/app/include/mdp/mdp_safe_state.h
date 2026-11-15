#ifndef MDP_SAFE_STATE_H_
#define MDP_SAFE_STATE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_safe_state_id {
    MDP_SAFE_STATE_NORMAL = 0,
    MDP_SAFE_STATE_SENSOR_DEGRADED,
    MDP_SAFE_STATE_COMMS_DEGRADED,
    MDP_SAFE_STATE_STORAGE_DEGRADED,
    MDP_SAFE_STATE_SECURITY_BLOCKED,
    MDP_SAFE_STATE_POWER_UNSAFE,
    MDP_SAFE_STATE_LATCHED_FAULT
};

enum mdp_fault_class {
    MDP_FAULT_NONE = 0,
    MDP_FAULT_SENSOR,
    MDP_FAULT_COMMS,
    MDP_FAULT_STORAGE,
    MDP_FAULT_SECURITY,
    MDP_FAULT_POWER
};

int mdp_safe_state_reset(void);
int mdp_safe_state_enter(enum mdp_safe_state_id state, enum mdp_fault_class fault);
int mdp_safe_state_clear_if(enum mdp_safe_state_id state);
enum mdp_safe_state_id mdp_safe_state_current(void);
enum mdp_fault_class mdp_safe_state_latched_fault(void);
bool mdp_safe_state_is_latched(void);
enum mdp_safe_state_id mdp_safe_state_for_fault(enum mdp_fault_class fault);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SAFE_STATE_H_ */
