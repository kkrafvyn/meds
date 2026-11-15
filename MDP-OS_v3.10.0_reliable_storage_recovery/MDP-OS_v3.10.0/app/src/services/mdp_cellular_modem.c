#include <errno.h>

#include "mdp/mdp_cellular_modem.h"

static enum mdp_cellular_state modem_state = MDP_CELLULAR_STATE_POWER_OFF;

int mdp_cellular_modem_reset(void)
{
    modem_state = MDP_CELLULAR_STATE_POWER_OFF;
    return 0;
}

int mdp_cellular_modem_set_state(enum mdp_cellular_state state)
{
    modem_state = state;
    return 0;
}

enum mdp_cellular_state mdp_cellular_modem_get_state(void)
{
    return modem_state;
}

int mdp_cellular_modem_request_attach(void)
{
    if (modem_state == MDP_CELLULAR_STATE_FAULT) {
        return -EIO;
    }
    if (modem_state == MDP_CELLULAR_STATE_POWER_OFF) {
        modem_state = MDP_CELLULAR_STATE_POWER_ON;
    }
    modem_state = MDP_CELLULAR_STATE_ATTACHING;
    modem_state = MDP_CELLULAR_STATE_ATTACHED;
    return 0;
}

int mdp_cellular_modem_request_data(void)
{
    if (modem_state != MDP_CELLULAR_STATE_ATTACHED &&
        modem_state != MDP_CELLULAR_STATE_DATA_READY) {
        return -EINVAL;
    }
    modem_state = MDP_CELLULAR_STATE_DATA_READY;
    return 0;
}

int mdp_cellular_modem_fault(int detail)
{
    (void)detail;
    modem_state = MDP_CELLULAR_STATE_FAULT;
    return 0;
}
