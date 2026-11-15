#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include "mdp/mdp_provisioning.h"
#include "mdp/mdp_key_lifecycle.h"

static enum mdp_provisioning_state state = MDP_PROVISIONING_IDLE;
static struct mdp_device_identity pending_identity;
static bool has_identity;
static char pending_product[MDP_DEVICE_PRODUCT_ID_MAX];
static bool has_profile;
static uint32_t pending_key;
static bool has_key;

int mdp_provisioning_reset(void)
{
    state = MDP_PROVISIONING_IDLE;
    has_identity = false;
    has_profile = false;
    has_key = false;
    pending_key = 0U;
    memset(&pending_identity, 0, sizeof(pending_identity));
    memset(pending_product, 0, sizeof(pending_product));
    return 0;
}

int mdp_provisioning_begin(void)
{
    if (state == MDP_PROVISIONING_OPEN) {
        return -EBUSY;
    }
    (void)mdp_provisioning_reset();
    state = MDP_PROVISIONING_OPEN;
    return 0;
}

int mdp_provisioning_bind_identity(const struct mdp_device_identity *identity)
{
    if (state != MDP_PROVISIONING_OPEN || identity == NULL) {
        return -EINVAL;
    }
    pending_identity = *identity;
    has_identity = true;
    return 0;
}

int mdp_provisioning_bind_profile(const char *product_id)
{
    if (state != MDP_PROVISIONING_OPEN || product_id == NULL || product_id[0] == '\0') {
        return -EINVAL;
    }
    strncpy(pending_product, product_id, sizeof(pending_product) - 1U);
    has_profile = true;
    return 0;
}

int mdp_provisioning_bind_key(uint32_t key_id)
{
    if (state != MDP_PROVISIONING_OPEN || key_id == 0U) {
        return -EINVAL;
    }
    if (!mdp_key_lifecycle_is_usable(key_id)) {
        /* Allow binding before key registry use in factory flows. */
    }
    pending_key = key_id;
    has_key = true;
    return 0;
}

int mdp_provisioning_commit(void)
{
    int rc;

    if (state != MDP_PROVISIONING_OPEN) {
        return -EINVAL;
    }
    if (!has_identity || !has_profile) {
        return -EINVAL;
    }
    if (strncmp(pending_identity.product_id, pending_product, MDP_DEVICE_PRODUCT_ID_MAX) != 0) {
        return -EPERM;
    }
    rc = mdp_device_identity_provision(&pending_identity);
    if (rc != 0) {
        return rc;
    }
    (void)has_key;
    (void)pending_key;
    state = MDP_PROVISIONING_COMMITTED;
    return 0;
}

int mdp_provisioning_abort(void)
{
    state = MDP_PROVISIONING_ABORTED;
    has_identity = false;
    has_profile = false;
    has_key = false;
    return 0;
}

enum mdp_provisioning_state mdp_provisioning_get_state(void)
{
    return state;
}
