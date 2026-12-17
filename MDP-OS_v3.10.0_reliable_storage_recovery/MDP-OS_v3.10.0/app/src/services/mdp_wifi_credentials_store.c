#include <errno.h>
#include <string.h>

#include "mdp/mdp_security_log.h"
#include "mdp/mdp_wifi_credentials_store.h"

static enum mdp_wifi_provision_state provision_state = MDP_WIFI_PROVISION_EMPTY;

void mdp_wifi_credentials_wipe(struct mdp_wifi_credentials *credentials)
{
    if (credentials == NULL) {
        return;
    }
    volatile uint8_t *p = (volatile uint8_t *)credentials;
    size_t n = sizeof(*credentials);
    while (n-- > 0U) {
        *p++ = 0U;
    }
}

int mdp_wifi_credentials_seal(uint32_t persistent_key_id,
                              const struct mdp_wifi_credentials *plain,
                              struct mdp_wifi_sealed_credentials *out)
{
    static const uint8_t aad[] = MDP_WIFI_CRED_AAD;
    int rc;

    if (plain == NULL || out == NULL || persistent_key_id == 0U) {
        return -EINVAL;
    }
    if (plain->ssid[0] == '\0') {
        return -EINVAL;
    }

    memset(out, 0, sizeof(*out));
    rc = mdp_crypto_aead_seal(persistent_key_id,
                              (const uint8_t *)plain, sizeof(*plain),
                              aad, sizeof(aad) - 1U,
                              out->nonce, out->sealed, sizeof(out->sealed),
                              &out->sealed_length);
    if (rc != 0) {
        provision_state = MDP_WIFI_PROVISION_FAULT;
        (void)mdp_security_log_record(MDP_SEC_LOG_CREDENTIAL_FAILURE, rc);
        return rc;
    }
    provision_state = MDP_WIFI_PROVISION_SEALED;
    return 0;
}

int mdp_wifi_credentials_open(uint32_t persistent_key_id,
                              const struct mdp_wifi_sealed_credentials *sealed,
                              struct mdp_wifi_credentials *out)
{
    static const uint8_t aad[] = MDP_WIFI_CRED_AAD;
    size_t plain_len = 0U;
    int rc;

    if (sealed == NULL || out == NULL || persistent_key_id == 0U) {
        return -EINVAL;
    }

    memset(out, 0, sizeof(*out));
    rc = mdp_crypto_aead_open(persistent_key_id, sealed->nonce,
                              sealed->sealed, sealed->sealed_length,
                              aad, sizeof(aad) - 1U,
                              (uint8_t *)out, sizeof(*out), &plain_len);
    if (rc != 0) {
        mdp_wifi_credentials_wipe(out);
        provision_state = MDP_WIFI_PROVISION_FAULT;
        (void)mdp_security_log_record(MDP_SEC_LOG_CREDENTIAL_FAILURE, rc);
        return rc;
    }
    if (plain_len != sizeof(*out)) {
        mdp_wifi_credentials_wipe(out);
        provision_state = MDP_WIFI_PROVISION_FAULT;
        return -EBADMSG;
    }
    provision_state = MDP_WIFI_PROVISION_READY;
    return 0;
}

enum mdp_wifi_provision_state mdp_wifi_provision_get_state(void)
{
    return provision_state;
}

int mdp_wifi_provision_set_state(enum mdp_wifi_provision_state state)
{
    provision_state = state;
    return 0;
}
