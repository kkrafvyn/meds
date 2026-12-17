#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_crypto.h"
#include "mdp/mdp_device_identity.h"
#include "mdp/mdp_key_lifecycle.h"
#include "mdp/mdp_ota_lifecycle.h"
#include "mdp/mdp_ota_manifest.h"
#include "mdp/mdp_security.h"
#include "mdp/mdp_security_log.h"

static struct mdp_device_identity ram_identity;
static bool ram_identity_present;

static int ram_identity_load(void *context, struct mdp_device_identity *out)
{
    (void)context;
    if (!ram_identity_present) {
        return -ENOENT;
    }
    *out = ram_identity;
    return 0;
}

static int ram_identity_store(void *context, const struct mdp_device_identity *identity)
{
    (void)context;
    ram_identity = *identity;
    ram_identity_present = true;
    return 0;
}

static const struct mdp_device_identity_ops ram_identity_ops = {
    .load = ram_identity_load,
    .store = ram_identity_store
};

static const struct mdp_device_identity_provider ram_identity_provider = {
    .ops = &ram_identity_ops,
    .context = NULL
};

static struct mdp_ota_checkpoint ram_checkpoint;
static bool ram_checkpoint_present;

static int ram_cp_load(void *context, struct mdp_ota_checkpoint *out)
{
    (void)context;
    if (!ram_checkpoint_present) {
        return -ENOENT;
    }
    *out = ram_checkpoint;
    return 0;
}

static int ram_cp_store(void *context, const struct mdp_ota_checkpoint *checkpoint)
{
    (void)context;
    ram_checkpoint = *checkpoint;
    ram_checkpoint_present = true;
    return 0;
}

static const struct mdp_ota_checkpoint_ops ram_cp_ops = {
    .load = ram_cp_load,
    .store = ram_cp_store
};

static const struct mdp_ota_checkpoint_provider ram_cp_provider = {
    .ops = &ram_cp_ops,
    .context = NULL
};

static int healthy_gate(void *context)
{
    (void)context;
    return 0;
}

static int failing_gate(void *context)
{
    (void)context;
    return -EIO;
}

static void test_identity_and_policy(void)
{
    struct mdp_device_identity id;
    struct mdp_security_evidence evidence = {0};
    struct mdp_security_report report;

    mdp_security_log_reset();
    memset(&id, 0, sizeof(id));
    id.schema_version = MDP_DEVICE_IDENTITY_SCHEMA_VERSION;
    id.lifecycle = MDP_DEVICE_LIFECYCLE_FACTORY;
    strncpy(id.product_id, "MDP-TEST", sizeof(id.product_id) - 1U);
    strncpy(id.serial, "SN-1", sizeof(id.serial) - 1U);
    id.device_uid[0] = 0x11U;

    assert(mdp_device_identity_register_provider(&ram_identity_provider) == 0);
    assert(mdp_device_identity_provision(&id) == 0);
    assert(mdp_device_identity_is_provisioned());
    assert(mdp_device_identity_provision(&id) == 0);

    id.lifecycle = MDP_DEVICE_LIFECYCLE_FIELD;
    assert(mdp_device_identity_provision(&id) == 0);
    assert(mdp_device_identity_provision(&id) == -EACCES);

    ram_identity.crc32 ^= 1U;
    assert(mdp_device_identity_load() == -EBADMSG);

    assert(mdp_security_assess(&evidence, true, &report) == -EACCES);
    assert(report.state == MDP_SECURITY_STATE_BLOCKED);
    assert(mdp_security_log_count() > 0U);
}

static void test_ota_manifest_rollback_recovery(void)
{
    struct mdp_ota_manifest manifest;
    uint8_t digest[MDP_OTA_MANIFEST_DIGEST_BYTES];
    struct mdp_ota_checkpoint cp;

    mdp_ota_lifecycle_reset();
    assert(mdp_ota_lifecycle_register_checkpoint_provider(&ram_cp_provider) == 0);
    assert(mdp_ota_anti_rollback_set_minimum(5U) == 0);
    assert(mdp_ota_anti_rollback_check(4U) == -EACCES);
    assert(mdp_ota_lifecycle_mark_download_pending(2U, 4U) == -EACCES);

    assert(mdp_ota_lifecycle_mark_download_pending(2U, 6U) == 0);
    assert(mdp_ota_lifecycle_mark_staged() == 0);
    assert(mdp_ota_lifecycle_get_state() == MDP_OTA_STATE_STAGED);

    /* Interrupted update: staged checkpoint reconciles to recovery. */
    memset(&cp, 0, sizeof(cp));
    assert(mdp_ota_lifecycle_get_checkpoint(&cp) == 0);
    ram_checkpoint = cp;
    ram_checkpoint_present = true;
    assert(mdp_ota_lifecycle_reconcile() == 0);
    assert(mdp_ota_lifecycle_get_state() == MDP_OTA_STATE_RECOVERY);

    assert(mdp_ota_lifecycle_mark_test_boot() == 0);
    assert(mdp_ota_lifecycle_set_health_gate(failing_gate, NULL) == 0);
    assert(mdp_ota_lifecycle_confirm() == -EIO);
    assert(mdp_ota_lifecycle_get_state() == MDP_OTA_STATE_FAILED);

    mdp_ota_lifecycle_reset();
    ram_checkpoint_present = false;
    assert(mdp_ota_lifecycle_mark_download_pending(3U, 7U) == 0);
    assert(mdp_ota_lifecycle_mark_staged() == 0);
    assert(mdp_ota_lifecycle_mark_test_boot() == 0);
    assert(mdp_ota_lifecycle_set_health_gate(healthy_gate, NULL) == 0);
    assert(mdp_ota_lifecycle_confirm() == 0);
    assert(mdp_ota_lifecycle_get_state() == MDP_OTA_STATE_CONFIRMED);

    memset(&manifest, 0, sizeof(manifest));
    memset(digest, 0xAB, sizeof(digest));
    manifest.schema_version = MDP_OTA_MANIFEST_SCHEMA_VERSION;
    manifest.image_version = 3U;
    manifest.security_counter = 7U;
    memcpy(manifest.image_digest, digest, sizeof(digest));
    strncpy(manifest.signer_id, "signer-a", sizeof(manifest.signer_id) - 1U);
    strncpy(manifest.board_target, "esp32s3", sizeof(manifest.board_target) - 1U);
    strncpy(manifest.product_id, "MDP-TEST", sizeof(manifest.product_id) - 1U);
    assert(mdp_ota_manifest_validate(&manifest, digest, sizeof(digest), "esp32s3", "MDP-TEST") == 0);
    digest[0] ^= 1U;
    assert(mdp_ota_manifest_validate(&manifest, digest, sizeof(digest), "esp32s3", "MDP-TEST") == -EBADMSG);
}

static void test_key_lifecycle_and_digest(void)
{
    struct mdp_key_record rec;
    const uint8_t payload[] = { 1, 2, 3, 4 };
    uint8_t digest[MDP_CRYPTO_SHA256_BYTES];

    assert(mdp_key_lifecycle_reset() == 0);
    assert(mdp_key_lifecycle_register(10U, MDP_KEY_PURPOSE_CREDENTIAL_SEAL, 1U) == 0);
    assert(mdp_key_lifecycle_is_usable(10U));
    assert(mdp_key_lifecycle_begin_rotation(10U, 11U, 2U) == 0);
    assert(mdp_key_lifecycle_complete_rotation(10U) == 0);
    assert(!mdp_key_lifecycle_is_usable(10U));
    assert(mdp_key_lifecycle_is_usable(11U));
    assert(mdp_key_lifecycle_get(10U, &rec) == 0);
    assert(rec.state == MDP_KEY_STATE_REVOKED);

    assert(mdp_crypto_sha256(payload, sizeof(payload), digest) == -ENOTSUP);
    assert(mdp_crypto_verify_digest(payload, sizeof(payload), digest) == -ENOTSUP);
    digest[0] ^= 1U;
    assert(mdp_crypto_verify_digest(payload, sizeof(payload), digest) == -ENOTSUP);
}

int main(void)
{
    test_identity_and_policy();
    test_ota_manifest_rollback_recovery();
    test_key_lifecycle_and_digest();
    puts("phase1_security_gate: PASS");
    return 0;
}
