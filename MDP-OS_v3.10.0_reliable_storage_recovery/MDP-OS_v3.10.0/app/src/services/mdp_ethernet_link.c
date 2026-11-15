#include <errno.h>
#include <string.h>

#include "mdp/mdp_ethernet_link.h"

static struct mdp_ethernet_link_status status;

int mdp_ethernet_link_reset(void)
{
    memset(&status, 0, sizeof(status));
    status.state = MDP_ETHERNET_LINK_DOWN;
    return 0;
}

int mdp_ethernet_link_set_carrier(bool up)
{
    if (up) {
        if (!status.carrier) {
            status.link_up_count++;
        }
        status.carrier = true;
        status.state = status.ipv4_ready ? MDP_ETHERNET_LINK_IP_READY : MDP_ETHERNET_LINK_UP;
    } else {
        if (status.carrier) {
            status.link_down_count++;
        }
        status.carrier = false;
        status.ipv4_ready = false;
        status.state = MDP_ETHERNET_LINK_DOWN;
    }
    return 0;
}

int mdp_ethernet_link_set_ipv4_ready(bool ready)
{
    if (!status.carrier && ready) {
        return -EINVAL;
    }
    status.ipv4_ready = ready;
    if (status.state == MDP_ETHERNET_LINK_FAULT) {
        return 0;
    }
    if (status.carrier) {
        status.state = ready ? MDP_ETHERNET_LINK_IP_READY : MDP_ETHERNET_LINK_UP;
    }
    return 0;
}

int mdp_ethernet_link_fault(int detail)
{
    (void)detail;
    status.state = MDP_ETHERNET_LINK_FAULT;
    return 0;
}

int mdp_ethernet_link_get_status(struct mdp_ethernet_link_status *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = status;
    return 0;
}
