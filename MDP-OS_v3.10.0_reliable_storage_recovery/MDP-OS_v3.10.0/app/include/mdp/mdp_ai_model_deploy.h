#ifndef MDP_AI_MODEL_DEPLOY_H_
#define MDP_AI_MODEL_DEPLOY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_ai_model_store.h"

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_ai_model_slot {
    struct mdp_ai_model_artifact artifact;
    bool active;
    bool verified;
};

int mdp_ai_model_deploy_reset(void);
int mdp_ai_model_deploy_stage(const struct mdp_ai_model_artifact *artifact);
int mdp_ai_model_deploy_activate_staged(void);
int mdp_ai_model_deploy_rollback(void);
int mdp_ai_model_deploy_get_active(struct mdp_ai_model_artifact *out);
bool mdp_ai_model_deploy_has_active(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_AI_MODEL_DEPLOY_H_ */
