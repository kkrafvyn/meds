#ifndef MDP_PROVISIONING_H_
#define MDP_PROVISIONING_H_

#include <stdint.h>

#include "mdp/mdp_device_identity.h"

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_provisioning_state {
    MDP_PROVISIONING_IDLE = 0,
    MDP_PROVISIONING_OPEN,
    MDP_PROVISIONING_COMMITTED,
    MDP_PROVISIONING_ABORTED
};

int mdp_provisioning_reset(void);
int mdp_provisioning_begin(void);
int mdp_provisioning_bind_identity(const struct mdp_device_identity *identity);
int mdp_provisioning_bind_profile(const char *product_id);
int mdp_provisioning_bind_key(uint32_t key_id);
int mdp_provisioning_commit(void);
int mdp_provisioning_abort(void);
enum mdp_provisioning_state mdp_provisioning_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PROVISIONING_H_ */
