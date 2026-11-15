#ifndef MDP_CELLULAR_MODEM_H_
#define MDP_CELLULAR_MODEM_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_cellular_state {
    MDP_CELLULAR_STATE_POWER_OFF = 0,
    MDP_CELLULAR_STATE_POWER_ON,
    MDP_CELLULAR_STATE_ATTACHING,
    MDP_CELLULAR_STATE_ATTACHED,
    MDP_CELLULAR_STATE_DATA_READY,
    MDP_CELLULAR_STATE_FAULT
};

int mdp_cellular_modem_reset(void);
int mdp_cellular_modem_set_state(enum mdp_cellular_state state);
enum mdp_cellular_state mdp_cellular_modem_get_state(void);
int mdp_cellular_modem_request_attach(void);
int mdp_cellular_modem_request_data(void);
int mdp_cellular_modem_fault(int detail);

#ifdef __cplusplus
}
#endif

#endif /* MDP_CELLULAR_MODEM_H_ */
