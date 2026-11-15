#ifndef MDP_RBAC_H_
#define MDP_RBAC_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S10 SEC-013 — access policy contract (docs-first stub). */

enum mdp_rbac_role {
    MDP_RBAC_ROLE_NONE = 0,
    MDP_RBAC_ROLE_OPERATOR,
    MDP_RBAC_ROLE_CLINICIAN,
    MDP_RBAC_ROLE_SERVICE,
    MDP_RBAC_ROLE_MANUFACTURING,
    MDP_RBAC_ROLE_ADMIN
};

enum mdp_rbac_action {
    MDP_RBAC_ACTION_VIEW = 0,
    MDP_RBAC_ACTION_CONFIGURE,
    MDP_RBAC_ACTION_UPDATE,
    MDP_RBAC_ACTION_SERVICE,
    MDP_RBAC_ACTION_PROVISION
};

bool mdp_rbac_allow(enum mdp_rbac_role role, enum mdp_rbac_action action);

#ifdef __cplusplus
}
#endif

#endif /* MDP_RBAC_H_ */
