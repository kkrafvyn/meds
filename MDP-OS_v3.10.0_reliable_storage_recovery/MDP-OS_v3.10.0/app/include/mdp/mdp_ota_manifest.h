#ifndef MDP_OTA_MANIFEST_H_
#define MDP_OTA_MANIFEST_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_OTA_MANIFEST_SCHEMA_VERSION 1U
#define MDP_OTA_MANIFEST_DIGEST_BYTES 32U
#define MDP_OTA_MANIFEST_SIGNER_ID_MAX 32U
#define MDP_OTA_MANIFEST_BOARD_MAX 64U
#define MDP_OTA_MANIFEST_PRODUCT_MAX 32U

struct mdp_ota_manifest {
    uint32_t schema_version;
    uint32_t image_version;
    uint32_t security_counter;
    uint8_t image_digest[MDP_OTA_MANIFEST_DIGEST_BYTES];
    char signer_id[MDP_OTA_MANIFEST_SIGNER_ID_MAX];
    char board_target[MDP_OTA_MANIFEST_BOARD_MAX];
    char product_id[MDP_OTA_MANIFEST_PRODUCT_MAX];
};

/* Structural + digest binding validation. Cryptographic signature verification
 * remains in the bootloader (MCUboot). */
int mdp_ota_manifest_validate(const struct mdp_ota_manifest *manifest,
                              const uint8_t *image_digest,
                              size_t digest_length,
                              const char *expected_board,
                              const char *expected_product);

#ifdef __cplusplus
}
#endif

#endif /* MDP_OTA_MANIFEST_H_ */
