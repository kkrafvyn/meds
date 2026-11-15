#include <errno.h>
#include <string.h>

#include "mdp/mdp_ota_manifest.h"
#include "mdp/mdp_security_log.h"

int mdp_ota_manifest_validate(const struct mdp_ota_manifest *manifest,
                              const uint8_t *image_digest,
                              size_t digest_length,
                              const char *expected_board,
                              const char *expected_product)
{
    if (manifest == NULL || image_digest == NULL) {
        return -EINVAL;
    }
    if (manifest->schema_version != MDP_OTA_MANIFEST_SCHEMA_VERSION) {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -ENOTSUP);
        return -ENOTSUP;
    }
    if (digest_length != MDP_OTA_MANIFEST_DIGEST_BYTES) {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -EINVAL);
        return -EINVAL;
    }
    if (memcmp(manifest->image_digest, image_digest, MDP_OTA_MANIFEST_DIGEST_BYTES) != 0) {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -EBADMSG);
        return -EBADMSG;
    }
    if (manifest->signer_id[0] == '\0') {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -EINVAL);
        return -EINVAL;
    }
    if (expected_board != NULL &&
        strncmp(manifest->board_target, expected_board, MDP_OTA_MANIFEST_BOARD_MAX) != 0) {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -ENODEV);
        return -ENODEV;
    }
    if (expected_product != NULL &&
        strncmp(manifest->product_id, expected_product, MDP_OTA_MANIFEST_PRODUCT_MAX) != 0) {
        (void)mdp_security_log_record(MDP_SEC_LOG_MANIFEST_REJECTED, -ENOENT);
        return -ENOENT;
    }
    return 0;
}
