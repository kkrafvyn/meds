#include <errno.h>
#include <string.h>

#include "mdp/mdp_crypto.h"
#include "mdp/mdp_credential_psa.h"
#include "mdp/mdp_security_log.h"

#if defined(CONFIG_MDP_PSA_CREDENTIALS)
#include <psa/crypto.h>

static int psa_errno(psa_status_t s)
{
    switch (s) {
    case PSA_SUCCESS: return 0;
    case PSA_ERROR_INVALID_ARGUMENT: return -EINVAL;
    case PSA_ERROR_NOT_PERMITTED: return -EACCES;
    case PSA_ERROR_DOES_NOT_EXIST: return -ENOENT;
    case PSA_ERROR_BUFFER_TOO_SMALL: return -ENOSPC;
    case PSA_ERROR_INVALID_SIGNATURE: return -EBADMSG;
    case PSA_ERROR_INSUFFICIENT_MEMORY: return -ENOMEM;
    default: return -EIO;
    }
}
#endif

int mdp_crypto_random(uint8_t *out, size_t length)
{
    if (out == NULL || length == 0U) {
        return -EINVAL;
    }
#if defined(CONFIG_MDP_PSA_CREDENTIALS)
    return psa_errno(psa_generate_random(out, length));
#else
    (void)out;
    (void)length;
    (void)mdp_security_log_record(MDP_SEC_LOG_KEY_FAILURE, -ENOTSUP);
    return -ENOTSUP;
#endif
}

int mdp_crypto_sha256(const uint8_t *data, size_t length, uint8_t out[MDP_CRYPTO_SHA256_BYTES])
{
    if ((data == NULL && length != 0U) || out == NULL) {
        return -EINVAL;
    }
#if defined(CONFIG_MDP_PSA_CREDENTIALS)
    size_t hash_len = 0U;
    psa_status_t s = psa_hash_compute(PSA_ALG_SHA_256, data, length, out,
                                      MDP_CRYPTO_SHA256_BYTES, &hash_len);
    if (s != PSA_SUCCESS) {
        return psa_errno(s);
    }
    if (hash_len != MDP_CRYPTO_SHA256_BYTES) {
        return -EIO;
    }
    return 0;
#else
    /* Host/portable fallback: non-cryptographic placeholder digest for structure tests.
     * Production builds must enable PSA. */
    uint32_t acc = 0x811C9DC5U;
    for (size_t i = 0U; i < length; ++i) {
        acc ^= data[i];
        acc *= 16777619U;
    }
    memset(out, 0, MDP_CRYPTO_SHA256_BYTES);
    out[0] = (uint8_t)(acc & 0xffU);
    out[1] = (uint8_t)((acc >> 8) & 0xffU);
    out[2] = (uint8_t)((acc >> 16) & 0xffU);
    out[3] = (uint8_t)((acc >> 24) & 0xffU);
    out[31] = 0xA5U;
    return 0;
#endif
}

int mdp_crypto_verify_digest(const uint8_t *data, size_t length,
                             const uint8_t expected[MDP_CRYPTO_SHA256_BYTES])
{
    uint8_t actual[MDP_CRYPTO_SHA256_BYTES];
    int rc;

    if (expected == NULL) {
        return -EINVAL;
    }
    rc = mdp_crypto_sha256(data, length, actual);
    if (rc != 0) {
        return rc;
    }
    if (memcmp(actual, expected, MDP_CRYPTO_SHA256_BYTES) != 0) {
        return -EBADMSG;
    }
    return 0;
}

int mdp_crypto_aead_seal(uint32_t persistent_key_id,
                         const uint8_t *plaintext, size_t plaintext_length,
                         const uint8_t *aad, size_t aad_length,
                         uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES],
                         uint8_t *sealed, size_t sealed_capacity, size_t *sealed_length)
{
    return mdp_credential_psa_seal(persistent_key_id, plaintext, plaintext_length,
                                   aad, aad_length, nonce, sealed, sealed_capacity,
                                   sealed_length);
}

int mdp_crypto_aead_open(uint32_t persistent_key_id,
                         const uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES],
                         const uint8_t *sealed, size_t sealed_length,
                         const uint8_t *aad, size_t aad_length,
                         uint8_t *plaintext, size_t plaintext_capacity, size_t *plaintext_length)
{
    return mdp_credential_psa_open(persistent_key_id, nonce, sealed, sealed_length,
                                   aad, aad_length, plaintext, plaintext_capacity,
                                   plaintext_length);
}
