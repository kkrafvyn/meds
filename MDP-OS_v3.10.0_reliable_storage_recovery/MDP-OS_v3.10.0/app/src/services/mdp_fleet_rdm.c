#include <errno.h>
#include <string.h>

#include "mdp/mdp_fleet_rdm.h"

static struct mdp_fleet_inventory inventory;
static uint32_t heartbeat_seq;

int mdp_fleet_rdm_reset(void)
{
    memset(&inventory, 0, sizeof(inventory));
    heartbeat_seq = 0U;
    return 0;
}

int mdp_fleet_rdm_set_session_authenticated(bool authenticated)
{
    inventory.authenticated_session = authenticated;
    if (!authenticated) {
        inventory.update_eligible = false;
    }
    return 0;
}

int mdp_fleet_rdm_set_inventory(uint32_t config_revision, uint32_t fw_version)
{
    inventory.config_revision = config_revision;
    inventory.fw_version = fw_version;
    return 0;
}

int mdp_fleet_rdm_set_update_eligible(bool eligible)
{
    if (eligible && !inventory.authenticated_session) {
        return -EACCES;
    }
    inventory.update_eligible = eligible;
    return 0;
}

int mdp_fleet_rdm_get_inventory(struct mdp_fleet_inventory *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = inventory;
    return 0;
}

int mdp_fleet_rdm_heartbeat(uint32_t *sequence)
{
    heartbeat_seq++;
    if (sequence != NULL) {
        *sequence = heartbeat_seq;
    }
    return 0;
}
