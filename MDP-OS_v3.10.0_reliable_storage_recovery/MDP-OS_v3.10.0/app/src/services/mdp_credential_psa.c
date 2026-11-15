#include <errno.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include "mdp/mdp_credential_psa.h"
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
static int psa_init(void) { return psa_errno(psa_crypto_init()); }
int mdp_credential_psa_import_aes_gcm(uint32_t id, const uint8_t *key, size_t len)
{
    if (!id || !key || len != MDP_PSA_AES_GCM_KEY_BYTES) return -EINVAL;
    int rc = psa_init(); if (rc) return rc;
    psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_id(&a, (psa_key_id_t)id); psa_set_key_lifetime(&a, PSA_KEY_LIFETIME_PERSISTENT);
    psa_set_key_type(&a, PSA_KEY_TYPE_AES); psa_set_key_bits(&a, 256U);
    psa_set_key_usage_flags(&a, PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_DECRYPT);
    psa_set_key_algorithm(&a, PSA_ALG_GCM);
    psa_key_id_t imported = 0U;
    psa_status_t s = psa_import_key(&a, key, len, &imported); psa_reset_key_attributes(&a);
    if (s == PSA_ERROR_ALREADY_EXISTS) return -EEXIST;
    if (s != PSA_SUCCESS) return psa_errno(s);
    if ((uint32_t)imported != id) { (void)psa_destroy_key(imported); return -EIO; }
    return 0;
}
int mdp_credential_psa_destroy(uint32_t id)
{
    if (!id) return -EINVAL; int rc = psa_init(); if (rc) return rc;
    return psa_errno(psa_destroy_key((psa_key_id_t)id));
}
int mdp_credential_psa_seal(uint32_t id, const uint8_t *p, size_t n,
 const uint8_t *aad, size_t an, uint8_t nonce[12], uint8_t *out, size_t cap, size_t *outn)
{
    if (!id || !nonce || !out || !outn || (!p && n) || (!aad && an)) return -EINVAL;
    if (n > SIZE_MAX - MDP_PSA_GCM_TAG_BYTES) return -EOVERFLOW;
    if (cap < n + MDP_PSA_GCM_TAG_BYTES) return -ENOSPC;
    int rc = psa_init(); if (rc) return rc;
    psa_status_t s = psa_generate_random(nonce, MDP_PSA_GCM_NONCE_BYTES);
    if (s != PSA_SUCCESS) return psa_errno(s);
    size_t written = 0U;
    s = psa_aead_encrypt((psa_key_id_t)id, PSA_ALG_GCM, nonce, MDP_PSA_GCM_NONCE_BYTES,
                         aad, an, p, n, out, cap, &written);
    if (s != PSA_SUCCESS) { memset(nonce, 0, MDP_PSA_GCM_NONCE_BYTES); return psa_errno(s); }
    *outn = written; return 0;
}
int mdp_credential_psa_open(uint32_t id, const uint8_t nonce[12], const uint8_t *in, size_t n,
 const uint8_t *aad, size_t an, uint8_t *p, size_t cap, size_t *pn)
{
    if (!id || !nonce || !in || !pn || n < MDP_PSA_GCM_TAG_BYTES || (!aad && an) || (!p && cap)) return -EINVAL;
    if (cap < n - MDP_PSA_GCM_TAG_BYTES) return -ENOSPC;
    int rc = psa_init(); if (rc) return rc;
    size_t written = 0U;
    psa_status_t s = psa_aead_decrypt((psa_key_id_t)id, PSA_ALG_GCM, nonce, MDP_PSA_GCM_NONCE_BYTES,
                                      aad, an, in, n, p, cap, &written);
    if (s != PSA_SUCCESS) { if (p && cap) memset(p, 0, cap); return psa_errno(s); }
    *pn = written; return 0;
}
#else
int mdp_credential_psa_import_aes_gcm(uint32_t id,const uint8_t*k,size_t n){ARG_UNUSED(id);ARG_UNUSED(k);ARG_UNUSED(n);return -ENOTSUP;}
int mdp_credential_psa_destroy(uint32_t id){ARG_UNUSED(id);return -ENOTSUP;}
int mdp_credential_psa_seal(uint32_t id,const uint8_t*p,size_t n,const uint8_t*a,size_t an,uint8_t no[12],uint8_t*o,size_t c,size_t*on){ARG_UNUSED(id);ARG_UNUSED(p);ARG_UNUSED(n);ARG_UNUSED(a);ARG_UNUSED(an);ARG_UNUSED(no);ARG_UNUSED(o);ARG_UNUSED(c);ARG_UNUSED(on);return -ENOTSUP;}
int mdp_credential_psa_open(uint32_t id,const uint8_t no[12],const uint8_t*i,size_t n,const uint8_t*a,size_t an,uint8_t*p,size_t c,size_t*pn){ARG_UNUSED(id);ARG_UNUSED(no);ARG_UNUSED(i);ARG_UNUSED(n);ARG_UNUSED(a);ARG_UNUSED(an);ARG_UNUSED(p);ARG_UNUSED(c);ARG_UNUSED(pn);return -ENOTSUP;}
#endif
