#include <errno.h>
#include <string.h>

#include "mdp/mdp_device_identity.h"
#include "mdp/mdp_security_log.h"

static const struct mdp_device_identity_provider *identity_provider;
static struct mdp_device_identity cached_identity;
static bool identity_loaded;

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length)
{
    for (size_t i = 0U; i < length; ++i) {
        crc ^= bytes[i];
        for (unsigned int bit = 0U; bit < 8U; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return crc;
}

uint32_t mdp_device_identity_crc32(const struct mdp_device_identity *identity)
{
    uint32_t crc = 0xFFFFFFFFU;
    uint8_t lifecycle;

    if (identity == NULL) {
        return 0U;
    }

    lifecycle = (uint8_t)identity->lifecycle;
    crc = crc32_update(crc, (const uint8_t *)&identity->schema_version, sizeof(identity->schema_version));
    crc = crc32_update(crc, &lifecycle, sizeof(lifecycle));
    crc = crc32_update(crc, (const uint8_t *)identity->product_id, sizeof(identity->product_id));
    crc = crc32_update(crc, (const uint8_t *)identity->serial, sizeof(identity->serial));
    crc = crc32_update(crc, identity->device_uid, sizeof(identity->device_uid));
    return ~crc;
}

int mdp_device_identity_register_provider(const struct mdp_device_identity_provider *provider)
{
    if (provider == NULL || provider->ops == NULL ||
        provider->ops->load == NULL || provider->ops->store == NULL) {
        return -EINVAL;
    }
    if (identity_provider != NULL) {
        return -EALREADY;
    }
    identity_provider = provider;
    return 0;
}

int mdp_device_identity_load(void)
{
    struct mdp_device_identity loaded;
    int rc;

    if (identity_provider == NULL) {
        return -ENODEV;
    }

    memset(&loaded, 0, sizeof(loaded));
    rc = identity_provider->ops->load(identity_provider->context, &loaded);
    if (rc != 0) {
        identity_loaded = false;
        return rc;
    }
    if (loaded.schema_version != MDP_DEVICE_IDENTITY_SCHEMA_VERSION) {
        identity_loaded = false;
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -ENOTSUP);
        return -ENOTSUP;
    }
    if (mdp_device_identity_crc32(&loaded) != loaded.crc32) {
        identity_loaded = false;
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -EBADMSG);
        return -EBADMSG;
    }

    cached_identity = loaded;
    identity_loaded = true;
    return 0;
}

int mdp_device_identity_provision(const struct mdp_device_identity *identity)
{
    struct mdp_device_identity to_store;
    int rc;

    if (identity == NULL || identity_provider == NULL) {
        return -EINVAL;
    }
    if (identity->schema_version != MDP_DEVICE_IDENTITY_SCHEMA_VERSION) {
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -ENOTSUP);
        return -ENOTSUP;
    }
    if (identity->lifecycle == MDP_DEVICE_LIFECYCLE_UNPROVISIONED ||
        identity->lifecycle == MDP_DEVICE_LIFECYCLE_DECOMMISSIONED) {
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -EINVAL);
        return -EINVAL;
    }
    if (identity->product_id[0] == '\0' || identity->serial[0] == '\0') {
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -EINVAL);
        return -EINVAL;
    }
    if (identity_loaded &&
        cached_identity.lifecycle == MDP_DEVICE_LIFECYCLE_FIELD &&
        identity->lifecycle != MDP_DEVICE_LIFECYCLE_DECOMMISSIONED) {
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, -EACCES);
        return -EACCES;
    }

    to_store = *identity;
    to_store.crc32 = mdp_device_identity_crc32(&to_store);
    rc = identity_provider->ops->store(identity_provider->context, &to_store);
    if (rc != 0) {
        (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_REJECTED, rc);
        return rc;
    }

    cached_identity = to_store;
    identity_loaded = true;
    (void)mdp_security_log_record(MDP_SEC_LOG_IDENTITY_PROVISIONED, (int32_t)to_store.lifecycle);
    return 0;
}

int mdp_device_identity_decommission(void)
{
    struct mdp_device_identity tombstone;
    int rc;

    if (identity_provider == NULL) {
        return -ENODEV;
    }
    if (!identity_loaded) {
        return -ENOENT;
    }

    tombstone = cached_identity;
    tombstone.lifecycle = MDP_DEVICE_LIFECYCLE_DECOMMISSIONED;
    tombstone.crc32 = mdp_device_identity_crc32(&tombstone);
    rc = identity_provider->ops->store(identity_provider->context, &tombstone);
    if (rc != 0) {
        return rc;
    }
    cached_identity = tombstone;
    return 0;
}

int mdp_device_identity_get(struct mdp_device_identity *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!identity_loaded) {
        return -ENOENT;
    }
    *out = cached_identity;
    return 0;
}

bool mdp_device_identity_is_provisioned(void)
{
    return identity_loaded &&
           (cached_identity.lifecycle == MDP_DEVICE_LIFECYCLE_FACTORY ||
            cached_identity.lifecycle == MDP_DEVICE_LIFECYCLE_FIELD);
}
