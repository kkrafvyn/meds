#include "mdp/mdp_actuator_guard.h"
#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_offline.h"
#include "mdp/mdp_safe_state.h"
#include "mdp/mdp_sensor_fusion.h"
#include "mdp/mdp_sensor_plausibility.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_ap.h"
#include <assert.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
int64_t mdp_test_uptime_ms;
int mdp_wifi_status_get(struct mdp_wifi_status *s) {
  memset(s, 0, sizeof(*s));
  return 0;
}
int mdp_wifi_ap_status_get(struct mdp_wifi_ap_status *s) {
  memset(s, 0, sizeof(*s));
  return 0;
}
int mdp_device_wifi_config_get_public(struct mdp_device_wifi_public *s) {
  memset(s, 0, sizeof(*s));
  return 0;
}
static void fault_precedence(void) {
  assert(mdp_safe_state_reset() == 0);
  assert(mdp_safe_state_enter(MDP_SAFE_STATE_SECURITY_BLOCKED,
                              MDP_FAULT_SECURITY) == 0);
  assert(mdp_safe_state_enter(MDP_SAFE_STATE_STORAGE_DEGRADED,
                              MDP_FAULT_STORAGE) == 0);
  assert(mdp_safe_state_current() == MDP_SAFE_STATE_SECURITY_BLOCKED);
  assert(mdp_safe_state_latched_fault() == MDP_FAULT_SECURITY);
  assert(mdp_safe_state_clear_if(MDP_SAFE_STATE_SECURITY_BLOCKED) == -EACCES);
  assert(mdp_safe_state_enter(MDP_SAFE_STATE_POWER_UNSAFE, MDP_FAULT_POWER) ==
         0);
  assert(mdp_safe_state_current() == MDP_SAFE_STATE_POWER_UNSAFE);
  assert(mdp_safe_state_enter((enum mdp_safe_state_id)99, MDP_FAULT_NONE) ==
         -EINVAL);
}
static void checked_values(void) {
  struct mdp_plausibility_limits lim = {0, 100, 10, 5};
  struct mdp_plausibility_state state = {0};
  enum mdp_plausibility_result result;
  assert(mdp_sensor_plausibility_check(NAN, &lim, &state, &result) == -EINVAL);
  assert(!state.has_last);
  assert(mdp_sensor_plausibility_check(INFINITY, &lim, &state, &result) ==
         -EINVAL);
  assert(mdp_sensor_plausibility_check(50, &lim, &state, &result) == 0);
  assert(mdp_sensor_plausibility_check(NAN, &lim, &state, &result) == -EINVAL);
  assert(state.last_value == 50);
  struct mdp_actuator_command cmd = {MDP_ACTUATOR_THERAPY_OUTPUT, INT_MAX,
                                     UINT32_MAX, true};
  struct mdp_actuator_feedback fb = {MDP_ACTUATOR_THERAPY_OUTPUT, INT_MIN,
                                     true};
  mdp_actuator_guard_reset();
  assert(mdp_actuator_guard_verify_feedback(&cmd, &fb) == -EIO);
  assert(mdp_actuator_guard_therapy_blocked());
  mdp_actuator_guard_reset();
  cmd.commanded_value = INT_MIN;
  cmd.max_abs_value = INT_MAX;
  assert(mdp_actuator_guard_validate(&cmd) == -ERANGE);
}
static void units_and_provenance(void) {
  struct mdp_measurement m[2] = {{.parameter = MDP_PARAM_BODY_TEMPERATURE,
                                  .quality = MDP_QUALITY_VALID,
                                  .value = 37,
                                  .unit = "Cel",
                                  .source = "a",
                                  .timestamp_uptime_ms = 1000,
                                  .sequence = 1},
                                 {.parameter = MDP_PARAM_BODY_TEMPERATURE,
                                  .quality = MDP_QUALITY_VALID,
                                  .value = 98.6f,
                                  .unit = "[degF]",
                                  .source = "b",
                                  .timestamp_uptime_ms = 1000,
                                  .sequence = 1}};
  struct mdp_fusion_input in = {m, 2};
  struct mdp_fusion_result out;
  assert(mdp_sensor_fusion_run(&in, &out) == -EINVAL);
  assert(!out.valid);
  m[1].unit = "Cel";
  m[1].value = 37.2f;
  assert(mdp_sensor_fusion_run(&in, &out) == 0);
  m[0].value = FLT_MAX;
  m[1].value = FLT_MAX;
  assert(mdp_sensor_fusion_run(&in, &out) == 0 && isfinite(out.fused.value));
  m[1].timestamp_uptime_ms = 2000;
  assert(mdp_sensor_fusion_run(&in, &out) == -EINVAL);
  in.count = 1;
  m[0].quality = MDP_QUALITY_SIMULATED;
  assert(mdp_sensor_fusion_run(&in, &out) == -EBADMSG);
  assert(!out.valid);
}
static void offline_preservation(void) {
  mdp_test_uptime_ms = 1000;
  assert(mdp_offline_init() == 0);
  assert(mdp_offline_set_freshness(5) == 0);
  struct mdp_live_snapshot s = {.hr_bpm = 70, .valid = true}, out;
  assert(mdp_offline_live_publish(&s) == 0);
  mdp_test_uptime_ms = 4000;
  assert(mdp_offline_live_get(&out) == 0);
  assert(out.valid && !out.cached);
  mdp_test_uptime_ms = 90000;
  assert(mdp_offline_live_get(&out) == 0);
  assert(!out.valid && out.cached);
  struct mdp_offline_status status;
  assert(mdp_offline_status_get(&status) == 0);
  assert(status.live_age_s == 89 && status.live_cached);
  struct mdp_meddata_observation obs = {0};
  mdp_meddata_outbox_reset();
  mdp_meddata_outbox_enqueue(&obs);
  mdp_offline_set_ward_reachable(true);
  assert(mdp_offline_try_drain_sync() == -ENOTSUP);
  assert(mdp_meddata_outbox_count() == 1);
  assert(mdp_offline_live_invalidate() == 0);
  mdp_test_uptime_ms = 90000000;
  assert(mdp_offline_live_get(&out) == -ENOENT);
}
int main(void) {
  fault_precedence();
  checked_values();
  units_and_provenance();
  offline_preservation();
  puts("recovery regressions: PASS");
  return 0;
}
