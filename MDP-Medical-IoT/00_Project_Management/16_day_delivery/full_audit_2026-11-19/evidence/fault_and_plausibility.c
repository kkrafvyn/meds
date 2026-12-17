
#include <stdio.h>
#include <math.h>
#include <limits.h>
#include "mdp/mdp_safe_state.h"
#include "mdp/mdp_sensor_plausibility.h"
#include "mdp/mdp_actuator_guard.h"
int main(void) {
 mdp_safe_state_reset();
 mdp_safe_state_enter(MDP_SAFE_STATE_SECURITY_BLOCKED, MDP_FAULT_SECURITY);
 mdp_safe_state_enter(MDP_SAFE_STATE_STORAGE_DEGRADED, MDP_FAULT_STORAGE);
 printf("latched_security_then_storage: current=%d expected_security=%d latched=%d\n",mdp_safe_state_current(),MDP_SAFE_STATE_SECURITY_BLOCKED,mdp_safe_state_is_latched());
 struct mdp_plausibility_limits lim={.min_value=0,.max_value=100,.max_rate_of_change=10,.stuck_samples=5};
 struct mdp_plausibility_state state={0}; enum mdp_plausibility_result res;
 int rc=mdp_sensor_plausibility_check(NAN,&lim,&state,&res);
 printf("NaN_sample: rc=%d result=%d last_is_NaN=%d (expected rejection)\n",rc,res,isnan(state.last_value));
 mdp_actuator_guard_reset();
 struct mdp_actuator_command cmd={.id=MDP_ACTUATOR_THERAPY_OUTPUT,.commanded_value=INT_MAX,.requires_feedback=true,.max_abs_value=0};
 struct mdp_actuator_feedback fb={.id=MDP_ACTUATOR_THERAPY_OUTPUT,.measured_value=INT_MIN,.feedback_valid=true};
 printf("extreme_feedback: rc=%d (expected mismatch; subtraction overflows signed int32)\n",mdp_actuator_guard_verify_feedback(&cmd,&fb));
 return 0;
}
