#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>

#include "mdp/mdp_power.h"
#include "mdp/mdp_safe_state.h"

K_MUTEX_DEFINE(power_lock);
static struct mdp_power_status status = {.state = MDP_POWER_STATE_RUN,
                                         .brownout_detected = false,
                                         .battery_present = false,
                                         .battery_percent = 0U,
                                         .battery_mv = 0};

int mdp_power_get_status(struct mdp_power_status *out) {
  if (out == NULL) {
    return -EINVAL;
  }
  k_mutex_lock(&power_lock, K_FOREVER);
  *out = status;
  k_mutex_unlock(&power_lock);
  return 0;
}

int mdp_power_request_state(enum mdp_power_state state) {
  if (state <= MDP_POWER_STATE_UNKNOWN ||
      state > MDP_POWER_STATE_SAFE_SHUTDOWN) {
    return -EINVAL;
  }
  k_mutex_lock(&power_lock, K_FOREVER);
  if (status.brownout_detected && state != MDP_POWER_STATE_SAFE_SHUTDOWN) {
    k_mutex_unlock(&power_lock);
    return -EAGAIN;
  }
  status.state = state;
  k_mutex_unlock(&power_lock);
  if (state == MDP_POWER_STATE_SAFE_SHUTDOWN) {
    (void)mdp_safe_state_enter(MDP_SAFE_STATE_POWER_UNSAFE, MDP_FAULT_POWER);
  }
  return 0;
}

int mdp_power_set_battery(bool present, uint8_t percent, int16_t mv) {
  k_mutex_lock(&power_lock, K_FOREVER);
  status.battery_state_known = true;
  status.battery_present = present;
  status.battery_percent = percent > 100U ? 100U : percent;
  status.battery_mv = mv;
  k_mutex_unlock(&power_lock);
  return 0;
}

int mdp_power_note_brownout(bool active) {
  k_mutex_lock(&power_lock, K_FOREVER);
  status.brownout_detected = active;
  if (active) {
    status.state = MDP_POWER_STATE_SAFE_SHUTDOWN;
  }
  k_mutex_unlock(&power_lock);
  if (active) {
    (void)mdp_safe_state_enter(MDP_SAFE_STATE_POWER_UNSAFE, MDP_FAULT_POWER);
  }
  return 0;
}

void mdp_power_reset(void) {
  k_mutex_lock(&power_lock, K_FOREVER);
  memset(&status, 0, sizeof(status));
  status.state = MDP_POWER_STATE_RUN;
  k_mutex_unlock(&power_lock);
}

int mdp_power_set_input_telemetry(bool valid, int32_t bus_mv,
                                  int32_t current_ma, uint64_t captured_ms) {
  if (valid && (bus_mv < 0 || bus_mv > 32000 || captured_ms == 0U))
    return -EINVAL;
  k_mutex_lock(&power_lock, K_FOREVER);
  status.input_telemetry_valid = valid;
  status.input_bus_mv = valid ? bus_mv : 0;
  status.input_current_ma = valid ? current_ma : 0;
  status.input_captured_ms = captured_ms;
  k_mutex_unlock(&power_lock);
  return 0;
}
