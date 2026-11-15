#include <errno.h>
#include <string.h>

#include "mdp/mdp_power.h"
#include "mdp/mdp_safe_state.h"

static struct mdp_power_status status = {
    .state = MDP_POWER_STATE_RUN,
    .brownout_detected = false,
    .battery_present = false,
    .battery_percent = 0U,
    .battery_mv = 0
};

int mdp_power_get_status(struct mdp_power_status *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = status;
    return 0;
}

int mdp_power_request_state(enum mdp_power_state state)
{
    if (state == MDP_POWER_STATE_UNKNOWN) {
        return -EINVAL;
    }
    if (status.brownout_detected && state != MDP_POWER_STATE_SAFE_SHUTDOWN) {
        return -EAGAIN;
    }
    status.state = state;
    if (state == MDP_POWER_STATE_SAFE_SHUTDOWN) {
        (void)mdp_safe_state_enter(MDP_SAFE_STATE_POWER_UNSAFE, MDP_FAULT_POWER);
    }
    return 0;
}

int mdp_power_set_battery(bool present, uint8_t percent, int16_t mv)
{
    status.battery_present = present;
    status.battery_percent = percent > 100U ? 100U : percent;
    status.battery_mv = mv;
    return 0;
}

int mdp_power_note_brownout(bool active)
{
    status.brownout_detected = active;
    if (active) {
        status.state = MDP_POWER_STATE_SAFE_SHUTDOWN;
        (void)mdp_safe_state_enter(MDP_SAFE_STATE_POWER_UNSAFE, MDP_FAULT_POWER);
    }
    return 0;
}

void mdp_power_reset(void)
{
    memset(&status, 0, sizeof(status));
    status.state = MDP_POWER_STATE_RUN;
}
