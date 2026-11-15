#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include "mdp/mdp_ota_lifecycle.h"
#include "mdp/mdp_security_log.h"

static struct mdp_ota_checkpoint checkpoint;
static const struct mdp_ota_checkpoint_provider *checkpoint_provider;
static mdp_ota_health_gate_t health_gate;
static void *health_gate_context;
static uint32_t anti_rollback_minimum;
static bool anti_rollback_set;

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

uint32_t mdp_ota_checkpoint_crc32(const struct mdp_ota_checkpoint *cp)
{
    uint32_t crc = 0xFFFFFFFFU;
    uint8_t state;

    if (cp == NULL) {
        return 0U;
    }
    state = (uint8_t)cp->state;
    crc = crc32_update(crc, &state, sizeof(state));
    crc = crc32_update(crc, (const uint8_t *)&cp->security_counter, sizeof(cp->security_counter));
    crc = crc32_update(crc, (const uint8_t *)&cp->image_version, sizeof(cp->image_version));
    return ~crc;
}

static int persist_checkpoint(void)
{
    checkpoint.crc32 = mdp_ota_checkpoint_crc32(&checkpoint);
    (void)mdp_security_log_record(MDP_SEC_LOG_OTA_STATE, (int32_t)checkpoint.state);
    if (checkpoint_provider == NULL) {
        return 0;
    }
    return checkpoint_provider->ops->store(checkpoint_provider->context, &checkpoint);
}

int mdp_ota_lifecycle_reset(void)
{
    memset(&checkpoint, 0, sizeof(checkpoint));
    checkpoint.state = MDP_OTA_STATE_IDLE;
    checkpoint.crc32 = mdp_ota_checkpoint_crc32(&checkpoint);
    health_gate = NULL;
    health_gate_context = NULL;
    anti_rollback_minimum = 0U;
    anti_rollback_set = false;
    return 0;
}

int mdp_ota_lifecycle_register_checkpoint_provider(const struct mdp_ota_checkpoint_provider *provider)
{
    if (provider == NULL || provider->ops == NULL ||
        provider->ops->load == NULL || provider->ops->store == NULL) {
        return -EINVAL;
    }
    if (checkpoint_provider != NULL) {
        return -EALREADY;
    }
    checkpoint_provider = provider;
    return 0;
}

int mdp_ota_lifecycle_set_health_gate(mdp_ota_health_gate_t gate, void *context)
{
    health_gate = gate;
    health_gate_context = context;
    return 0;
}

int mdp_ota_lifecycle_reconcile(void)
{
    struct mdp_ota_checkpoint loaded;
    int rc;

    if (checkpoint_provider == NULL) {
        return 0;
    }
    memset(&loaded, 0, sizeof(loaded));
    rc = checkpoint_provider->ops->load(checkpoint_provider->context, &loaded);
    if (rc == -ENOENT) {
        return mdp_ota_lifecycle_reset();
    }
    if (rc != 0) {
        checkpoint.state = MDP_OTA_STATE_RECOVERY;
        return rc;
    }
    if (mdp_ota_checkpoint_crc32(&loaded) != loaded.crc32) {
        checkpoint.state = MDP_OTA_STATE_RECOVERY;
        (void)mdp_security_log_record(MDP_SEC_LOG_OTA_STATE, (int32_t)MDP_OTA_STATE_RECOVERY);
        return -EBADMSG;
    }
    checkpoint = loaded;
    if (checkpoint.state == MDP_OTA_STATE_STAGED ||
        checkpoint.state == MDP_OTA_STATE_DOWNLOAD_PENDING ||
        checkpoint.state == MDP_OTA_STATE_TEST_BOOT) {
        checkpoint.state = MDP_OTA_STATE_RECOVERY;
        return persist_checkpoint();
    }
    return 0;
}

int mdp_ota_anti_rollback_set_minimum(uint32_t minimum_counter)
{
    anti_rollback_minimum = minimum_counter;
    anti_rollback_set = true;
    return 0;
}

int mdp_ota_anti_rollback_check(uint32_t proposed_counter)
{
    if (!anti_rollback_set) {
        return 0;
    }
    if (proposed_counter < anti_rollback_minimum) {
        (void)mdp_security_log_record(MDP_SEC_LOG_ROLLBACK_REFUSED, (int32_t)proposed_counter);
        return -EACCES;
    }
    return 0;
}

int mdp_ota_lifecycle_mark_download_pending(uint32_t image_version, uint32_t security_counter)
{
    int rc = mdp_ota_anti_rollback_check(security_counter);
    if (rc != 0) {
        return rc;
    }
    if (checkpoint.state != MDP_OTA_STATE_IDLE &&
        checkpoint.state != MDP_OTA_STATE_FAILED &&
        checkpoint.state != MDP_OTA_STATE_CONFIRMED) {
        return -EBUSY;
    }
    checkpoint.state = MDP_OTA_STATE_DOWNLOAD_PENDING;
    checkpoint.image_version = image_version;
    checkpoint.security_counter = security_counter;
    return persist_checkpoint();
}

int mdp_ota_lifecycle_mark_staged(void)
{
    if (checkpoint.state != MDP_OTA_STATE_DOWNLOAD_PENDING) {
        return -EINVAL;
    }
    checkpoint.state = MDP_OTA_STATE_STAGED;
    return persist_checkpoint();
}

int mdp_ota_lifecycle_mark_test_boot(void)
{
    if (checkpoint.state != MDP_OTA_STATE_STAGED &&
        checkpoint.state != MDP_OTA_STATE_RECOVERY) {
        return -EINVAL;
    }
    checkpoint.state = MDP_OTA_STATE_TEST_BOOT;
    return persist_checkpoint();
}

int mdp_ota_lifecycle_confirm(void)
{
    int rc;

    if (checkpoint.state != MDP_OTA_STATE_TEST_BOOT) {
        return -EINVAL;
    }
    if (health_gate != NULL) {
        rc = health_gate(health_gate_context);
        if (rc != 0) {
            checkpoint.state = MDP_OTA_STATE_FAILED;
            (void)persist_checkpoint();
            return rc;
        }
    }
    checkpoint.state = MDP_OTA_STATE_CONFIRMED;
    if (anti_rollback_set == false || checkpoint.security_counter > anti_rollback_minimum) {
        anti_rollback_minimum = checkpoint.security_counter;
        anti_rollback_set = true;
    }
    return persist_checkpoint();
}

int mdp_ota_lifecycle_request_revert(void)
{
    if (checkpoint.state != MDP_OTA_STATE_TEST_BOOT &&
        checkpoint.state != MDP_OTA_STATE_STAGED &&
        checkpoint.state != MDP_OTA_STATE_FAILED) {
        return -EINVAL;
    }
    checkpoint.state = MDP_OTA_STATE_REVERTING;
    return persist_checkpoint();
}

int mdp_ota_lifecycle_enter_recovery(int detail)
{
    checkpoint.state = MDP_OTA_STATE_RECOVERY;
    (void)mdp_security_log_record(MDP_SEC_LOG_OTA_STATE, detail);
    return persist_checkpoint();
}

enum mdp_ota_state mdp_ota_lifecycle_get_state(void)
{
    return checkpoint.state;
}

int mdp_ota_lifecycle_get_checkpoint(struct mdp_ota_checkpoint *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = checkpoint;
    return 0;
}
