#ifndef MDP_WIFI_AP_H_
#define MDP_WIFI_AP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_WIFI_AP_SSID_MAX 32U
#define MDP_WIFI_AP_CLIENT_MAX 8U
#define MDP_WIFI_AP_IP "192.168.4.1"
#define MDP_WIFI_AP_NETMASK "255.255.255.0"

struct mdp_wifi_ap_client {
    uint8_t mac[6];
    bool connected;
    char hostname[32];
};

struct mdp_wifi_ap_status {
    bool active;
    char ssid[MDP_WIFI_AP_SSID_MAX + 1U];
    char ipv4[16];
    size_t client_count;
};

/* Start always-on open SoftAP named {product_id}-XXXXXX (last 3 MAC bytes). */
int mdp_wifi_ap_start(void);
int mdp_wifi_ap_stop(void);
bool mdp_wifi_ap_is_active(void);
int mdp_wifi_ap_status_get(struct mdp_wifi_ap_status *status);
int mdp_wifi_ap_ssid_get(char *ssid, size_t capacity);
size_t mdp_wifi_ap_client_count(void);
int mdp_wifi_ap_client_get(size_t index, struct mdp_wifi_ap_client *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_WIFI_AP_H_ */
