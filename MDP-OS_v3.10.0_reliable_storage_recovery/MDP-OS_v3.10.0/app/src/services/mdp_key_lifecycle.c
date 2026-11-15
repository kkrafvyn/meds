#include <errno.h>
#include <string.h>

#include "mdp/mdp_key_lifecycle.h"
#include "mdp/mdp_security_log.h"

#if defined(CONFIG_MDP_PSA_CREDENTIALS)
#include "mdp/mdp_credential_psa.h"
#endif

static struct mdp_key_record registry[MDP_KEY_REGISTRY_MAX];
static size_t registry_count;

int mdp_key_lifecycle_reset(void)
{
    memset(registry, 0, sizeof(registry));
    registry_count = 0U;
    return 0;
}

static struct mdp_key_record *find_key(uint32_t key_id)
{
    for (size_t i = 0U; i < registry_count; ++i) {
        if (registry[i].key_id == key_id) {
            return &registry[i];
        }
    }
    return NULL;
}

int mdp_key_lifecycle_register(uint32_t key_id, enum mdp_key_purpose purpose, uint32_t generation)
{
    struct mdp_key_record *slot;

    if (key_id == 0U || purpose == MDP_KEY_PURPOSE_NONE) {
        return -EINVAL;
    }
    if (find_key(key_id) != NULL) {
        return -EEXIST;
    }
    if (registry_count >= MDP_KEY_REGISTRY_MAX) {
        return -ENOSPC;
    }
    slot = &registry[registry_count++];
    slot->key_id = key_id;
    slot->purpose = purpose;
    slot->generation = generation;
    slot->state = MDP_KEY_STATE_ACTIVE;
    slot->expiry_uptime_ms = 0U;
    return 0;
}

int mdp_key_lifecycle_begin_rotation(uint32_t old_key_id, uint32_t new_key_id, uint32_t new_generation)
{
    struct mdp_key_record *old_key = find_key(old_key_id);
    int rc;

    if (old_key == NULL || old_key->state != MDP_KEY_STATE_ACTIVE) {
        return -EINVAL;
    }
    rc = mdp_key_lifecycle_register(new_key_id, old_key->purpose, new_generation);
    if (rc != 0) {
        return rc;
    }
    old_key->state = MDP_KEY_STATE_ROTATING;
    (void)mdp_security_log_record(MDP_SEC_LOG_KEY_ROTATED, (int32_t)new_key_id);
    return 0;
}

int mdp_key_lifecycle_complete_rotation(uint32_t old_key_id)
{
    return mdp_key_lifecycle_revoke(old_key_id);
}

int mdp_key_lifecycle_revoke(uint32_t key_id)
{
    struct mdp_key_record *key = find_key(key_id);

    if (key == NULL) {
        return -ENOENT;
    }
    if (key->state == MDP_KEY_STATE_DESTROYED) {
        return -EINVAL;
    }
    key->state = MDP_KEY_STATE_REVOKED;
    (void)mdp_security_log_record(MDP_SEC_LOG_KEY_REVOKED, (int32_t)key_id);
    return 0;
}

int mdp_key_lifecycle_destroy(uint32_t key_id)
{
    struct mdp_key_record *key = find_key(key_id);
    int rc = 0;

    if (key == NULL) {
        return -ENOENT;
    }
#if defined(CONFIG_MDP_PSA_CREDENTIALS)
    rc = mdp_credential_psa_destroy(key_id);
    if (rc != 0 && rc != -ENOENT) {
        (void)mdp_security_log_record(MDP_SEC_LOG_KEY_FAILURE, rc);
        return rc;
    }
#else
    (void)rc;
#endif
    key->state = MDP_KEY_STATE_DESTROYED;
    return 0;
}

int mdp_key_lifecycle_get(uint32_t key_id, struct mdp_key_record *out)
{
    struct mdp_key_record *key = find_key(key_id);

    if (out == NULL) {
        return -EINVAL;
    }
    if (key == NULL) {
        return -ENOENT;
    }
    *out = *key;
    return 0;
}

bool mdp_key_lifecycle_is_usable(uint32_t key_id)
{
    struct mdp_key_record *key = find_key(key_id);

    return key != NULL &&
           (key->state == MDP_KEY_STATE_ACTIVE || key->state == MDP_KEY_STATE_ROTATING);
}

size_t mdp_key_lifecycle_count(void)
{
    return registry_count;
}
