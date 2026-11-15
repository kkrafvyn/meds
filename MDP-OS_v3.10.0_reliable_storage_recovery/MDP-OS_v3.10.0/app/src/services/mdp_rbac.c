#include "mdp/mdp_rbac.h"

bool mdp_rbac_allow(enum mdp_rbac_role role, enum mdp_rbac_action action)
{
    if (role == MDP_RBAC_ROLE_NONE) {
        return false;
    }
    if (role == MDP_RBAC_ROLE_ADMIN) {
        return true;
    }

    switch (action) {
    case MDP_RBAC_ACTION_VIEW:
        return role >= MDP_RBAC_ROLE_OPERATOR;
    case MDP_RBAC_ACTION_CONFIGURE:
        return role == MDP_RBAC_ROLE_CLINICIAN || role == MDP_RBAC_ROLE_SERVICE ||
               role == MDP_RBAC_ROLE_MANUFACTURING;
    case MDP_RBAC_ACTION_UPDATE:
        return role == MDP_RBAC_ROLE_SERVICE || role == MDP_RBAC_ROLE_MANUFACTURING;
    case MDP_RBAC_ACTION_SERVICE:
        return role == MDP_RBAC_ROLE_SERVICE || role == MDP_RBAC_ROLE_MANUFACTURING;
    case MDP_RBAC_ACTION_PROVISION:
        return role == MDP_RBAC_ROLE_MANUFACTURING;
    default:
        return false;
    }
}
