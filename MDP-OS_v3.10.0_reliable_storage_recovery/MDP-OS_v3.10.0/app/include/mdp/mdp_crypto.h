#ifndef MDP_CRYPTO_H_
#define MDP_CRYPTO_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_CRYPTO_AES_GCM_KEY_BYTES 32U
#define MDP_CRYPTO_GCM_NONCE_BYTES 12U
#define MDP_CRYPTO_GCM_TAG_BYTES 16U
#define MDP_CRYPTO_SHA256_BYTES 32U

int mdp_crypto_random(uint8_t *out, size_t length);
int mdp_crypto_sha256(const uint8_t *data, size_t length, uint8_t out[MDP_CRYPTO_SHA256_BYTES]);
int mdp_crypto_verify_digest(const uint8_t *data, size_t length,
                             const uint8_t expected[MDP_CRYPTO_SHA256_BYTES]);
int mdp_crypto_aead_seal(uint32_t persistent_key_id,
                         const uint8_t *plaintext, size_t plaintext_length,
                         const uint8_t *aad, size_t aad_length,
                         uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES],
                         uint8_t *sealed, size_t sealed_capacity, size_t *sealed_length);
int mdp_crypto_aead_open(uint32_t persistent_key_id,
                         const uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES],
                         const uint8_t *sealed, size_t sealed_length,
                         const uint8_t *aad, size_t aad_length,
                         uint8_t *plaintext, size_t plaintext_capacity, size_t *plaintext_length);

#ifdef __cplusplus
}
#endif

#endif /* MDP_CRYPTO_H_ */
