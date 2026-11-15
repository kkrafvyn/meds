#ifndef MDP_AI_MODEL_STORE_H_
#define MDP_AI_MODEL_STORE_H_
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MDP_AI_MODEL_SHA256_BYTES 32U
struct mdp_ai_model_artifact {
    const char *model_id;
    const char *model_version;
    const uint8_t *payload;
    size_t payload_length;
    const uint8_t *sha256;
    uint32_t input_schema_version;
};
/* Verifies the immutable embedded model bytes against a build-time SHA-256
 * digest using PSA Crypto. Returns -ENOTSUP when PSA hashing is unavailable. */
int mdp_ai_model_artifact_verify(const struct mdp_ai_model_artifact *artifact);
#ifdef __cplusplus
}
#endif
#endif
