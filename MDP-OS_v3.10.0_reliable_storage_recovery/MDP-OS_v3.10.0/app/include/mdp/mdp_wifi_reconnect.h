#ifndef MDP_WIFI_RECONNECT_H_
#define MDP_WIFI_RECONNECT_H_

#include <stdbool.h>
#include <stdint.h>
#include "mdp_wifi.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Called by the reconnect worker when a fresh association is needed. The
 * provider must retrieve credentials from the product's protected store and
 * fill the caller-owned buffers. MDP does not persist or log these secrets. */
struct mdp_wifi_credentials {
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    char password[MDP_WIFI_PSK_MAX + 1U];
    enum mdp_wifi_security security;
};
typedef int (*mdp_wifi_credentials_provider_t)(void *context,
                                               struct mdp_wifi_credentials *out);

int mdp_wifi_reconnect_init(mdp_wifi_credentials_provider_t provider, void *context);
int mdp_wifi_reconnect_start(void);
int mdp_wifi_reconnect_stop(void);
bool mdp_wifi_reconnect_is_running(void);
uint32_t mdp_wifi_reconnect_attempts(void);

#ifdef __cplusplus
}
#endif
#endif /* MDP_WIFI_RECONNECT_H_ */
