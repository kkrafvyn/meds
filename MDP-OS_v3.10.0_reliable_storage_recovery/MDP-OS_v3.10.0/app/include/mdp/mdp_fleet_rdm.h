#ifndef MDP_FLEET_RDM_H_
#define MDP_FLEET_RDM_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_fleet_inventory {
    uint32_t config_revision;
    uint32_t fw_version;
    bool update_eligible;
    bool authenticated_session;
};

int mdp_fleet_rdm_reset(void);
int mdp_fleet_rdm_set_session_authenticated(bool authenticated);
int mdp_fleet_rdm_set_inventory(uint32_t config_revision, uint32_t fw_version);
int mdp_fleet_rdm_set_update_eligible(bool eligible);
int mdp_fleet_rdm_get_inventory(struct mdp_fleet_inventory *out);
int mdp_fleet_rdm_heartbeat(uint32_t *sequence);

#ifdef __cplusplus
}
#endif

#endif /* MDP_FLEET_RDM_H_ */
