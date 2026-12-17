#ifndef MDP_WIFI_CREDENTIALS_STORE_H_
#define MDP_WIFI_CREDENTIALS_STORE_H_

#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_crypto.h"
#include "mdp/mdp_wifi_reconnect.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_WIFI_CRED_AAD "mdp.wifi.cred.v1"
#define MDP_WIFI_CRED_SEALED_MAX \
    (sizeof(struct mdp_wifi_credentials) + MDP_CRYPTO_GCM_TAG_BYTES)

enum mdp_wifi_provision_state {
    MDP_WIFI_PROVISION_EMPTY = 0,
    MDP_WIFI_PROVISION_SEALED,
    MDP_WIFI_PROVISION_READY,
    MDP_WIFI_PROVISION_FAULT
};

struct mdp_wifi_sealed_credentials {
    uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES];
    uint8_t sealed[MDP_WIFI_CRED_SEALED_MAX];
    size_t sealed_length;
};

void mdp_wifi_credentials_wipe(struct mdp_wifi_credentials *credentials);
int mdp_wifi_credentials_seal(uint32_t persistent_key_id,
                              const struct mdp_wifi_credentials *plain,
                              struct mdp_wifi_sealed_credentials *out);
int mdp_wifi_credentials_open(uint32_t persistent_key_id,
                              const struct mdp_wifi_sealed_credentials *sealed,
                              struct mdp_wifi_credentials *out);
enum mdp_wifi_provision_state mdp_wifi_provision_get_state(void);
int mdp_wifi_provision_set_state(enum mdp_wifi_provision_state state);

#ifdef __cplusplus
}
#endif

#endif /* MDP_WIFI_CREDENTIALS_STORE_H_ */
