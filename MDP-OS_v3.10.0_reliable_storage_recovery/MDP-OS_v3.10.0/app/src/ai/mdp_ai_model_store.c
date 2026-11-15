#include <errno.h>
#include <string.h>
#include "mdp/mdp_ai_model_store.h"
#if defined(CONFIG_MDP_PSA_CREDENTIALS)
#include <psa/crypto.h>
int mdp_ai_model_artifact_verify(const struct mdp_ai_model_artifact *a)
{
    if (a == NULL || a->model_id == NULL || a->model_version == NULL ||
        a->payload == NULL || a->payload_length == 0U || a->sha256 == NULL ||
        a->input_schema_version == 0U) return -EINVAL;
    uint8_t digest[MDP_AI_MODEL_SHA256_BYTES];
    size_t digest_length = 0U;
    psa_status_t status = psa_crypto_init();
    if (status == PSA_SUCCESS)
        status = psa_hash_compute(PSA_ALG_SHA_256, a->payload, a->payload_length,
                                  digest, sizeof(digest), &digest_length);
    if (status != PSA_SUCCESS) { memset(digest, 0, sizeof(digest)); return -EIO; }
    int ok = digest_length == sizeof(digest) &&
             memcmp(digest, a->sha256, sizeof(digest)) == 0;
    memset(digest, 0, sizeof(digest));
    return ok ? 0 : -EBADMSG;
}
#else
int mdp_ai_model_artifact_verify(const struct mdp_ai_model_artifact *a)
{ (void)a; return -ENOTSUP; }
#endif
