#ifndef MDP_DEVICE_WIFI_CONFIG_H_
#define MDP_DEVICE_WIFI_CONFIG_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_wifi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_DEVICE_WIFI_WARD_URL_MAX 128U

struct mdp_device_wifi_config {
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    char wifi_password[MDP_WIFI_PSK_MAX + 1U];
    bool wifi_password_set;
    bool open_network;
    bool first_boot;
    char ward_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
    char fallback_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
};

struct mdp_device_wifi_public {
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    bool wifi_password_set;
    bool open_network;
    bool first_boot;
    char ward_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
    char fallback_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
    char sta_ipv4[16];
};

enum mdp_device_wifi_apply_result {
    MDP_DEVICE_WIFI_APPLY_OK = 0,
    MDP_DEVICE_WIFI_APPLY_TRIAL_FAILED,
    MDP_DEVICE_WIFI_APPLY_SSID_MISMATCH,
    MDP_DEVICE_WIFI_APPLY_INVALID
};

/* Set a provisioned persistent key reference before init; no key creation. */
int mdp_device_wifi_config_set_key_id(uint32_t key_id);
int mdp_device_wifi_config_init(void);
int mdp_device_wifi_config_load(struct mdp_device_wifi_config *out);
int mdp_device_wifi_config_get_public(struct mdp_device_wifi_public *out);
bool mdp_device_wifi_config_is_first_boot(void);
/* Trial-join (~30s). AP stays up. Commit NVS only on verified associated SSID. */
int mdp_device_wifi_config_apply(const char *ssid,
                                 const char *password,
                                 bool open_network,
                                 bool keep_password_if_blank,
                                 enum mdp_device_wifi_apply_result *result,
                                 char *sta_ip_out,
                                 size_t sta_ip_capacity);
int mdp_device_wifi_config_set_ward_url(const char *ward_url);
int mdp_device_wifi_config_connect_stored(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_DEVICE_WIFI_CONFIG_H_ */
