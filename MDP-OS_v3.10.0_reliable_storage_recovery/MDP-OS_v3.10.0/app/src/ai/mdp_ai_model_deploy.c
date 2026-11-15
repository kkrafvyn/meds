#include <errno.h>
#include <string.h>

#include "mdp/mdp_ai_model_deploy.h"
#include "mdp/mdp_crypto.h"

static struct mdp_ai_model_slot active_slot;
static struct mdp_ai_model_slot staged_slot;
static bool has_active;
static bool has_staged;

int mdp_ai_model_deploy_reset(void)
{
    memset(&active_slot, 0, sizeof(active_slot));
    memset(&staged_slot, 0, sizeof(staged_slot));
    has_active = false;
    has_staged = false;
    return 0;
}

int mdp_ai_model_deploy_stage(const struct mdp_ai_model_artifact *artifact)
{
    int rc;

    if (artifact == NULL || artifact->payload == NULL || artifact->sha256 == NULL ||
        artifact->model_id == NULL) {
        return -EINVAL;
    }
    rc = mdp_crypto_verify_digest(artifact->payload, artifact->payload_length, artifact->sha256);
    if (rc != 0) {
        return rc;
    }
    staged_slot.artifact = *artifact;
    staged_slot.verified = true;
    staged_slot.active = false;
    has_staged = true;
    return 0;
}

int mdp_ai_model_deploy_activate_staged(void)
{
    if (!has_staged || !staged_slot.verified) {
        return -EINVAL;
    }
    active_slot = staged_slot;
    active_slot.active = true;
    has_active = true;
    has_staged = false;
    memset(&staged_slot, 0, sizeof(staged_slot));
    return 0;
}

int mdp_ai_model_deploy_rollback(void)
{
    if (!has_active) {
        return -ENOENT;
    }
    /* Last-good remains active; discard staged. */
    has_staged = false;
    memset(&staged_slot, 0, sizeof(staged_slot));
    return 0;
}

int mdp_ai_model_deploy_get_active(struct mdp_ai_model_artifact *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!has_active) {
        return -ENOENT;
    }
    *out = active_slot.artifact;
    return 0;
}

bool mdp_ai_model_deploy_has_active(void)
{
    return has_active;
}
