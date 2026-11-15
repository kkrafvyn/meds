#ifndef MDP_ETHERNET_LINK_H_
#define MDP_ETHERNET_LINK_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_ethernet_link_state {
    MDP_ETHERNET_LINK_DOWN = 0,
    MDP_ETHERNET_LINK_UP,
    MDP_ETHERNET_LINK_IP_READY,
    MDP_ETHERNET_LINK_FAULT
};

struct mdp_ethernet_link_status {
    enum mdp_ethernet_link_state state;
    bool carrier;
    bool ipv4_ready;
    uint32_t link_up_count;
    uint32_t link_down_count;
};

int mdp_ethernet_link_reset(void);
int mdp_ethernet_link_set_carrier(bool up);
int mdp_ethernet_link_set_ipv4_ready(bool ready);
int mdp_ethernet_link_fault(int detail);
int mdp_ethernet_link_get_status(struct mdp_ethernet_link_status *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_ETHERNET_LINK_H_ */
