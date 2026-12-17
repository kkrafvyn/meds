#ifndef MDP_WIFI_H_
#define MDP_WIFI_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_WIFI_SSID_MAX 32U
#define MDP_WIFI_PSK_MAX 64U
#define MDP_WIFI_MAX_INTERFACES 8U

enum mdp_wifi_security {
    MDP_WIFI_SECURITY_OPEN = 0,
    MDP_WIFI_SECURITY_WPA2_PSK,
    MDP_WIFI_SECURITY_WPA3_SAE
};

struct mdp_wifi_config {
    const char *ssid;
    /* Password is passed transiently and is never copied into MDP state/logs. */
    const char *password;
    enum mdp_wifi_security security;
    uint16_t connect_timeout_s;
};

struct mdp_wifi_status {
    bool interface_available;
    bool connected;
    int interface_index;
    int driver_state;
    int rssi_dbm;
    unsigned int channel;
    int security_type; /* Zephyr enum wifi_security_type value. */
    char ssid[MDP_WIFI_SSID_MAX + 1U];
};

struct mdp_wifi_scan_entry {
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    int8_t rssi_dbm;
    uint8_t channel;
    int security_type; /* Zephyr enum wifi_security_type value. */
};

#define MDP_WIFI_SCAN_MAX 24U

/* Finds Zephyr's station interface. AP-only interfaces are not auto-selected. */
int mdp_wifi_init(void);
/* Enumerate Wi-Fi net_if indexes. Returns -ENOSPC when the caller's array is too small;
 * out_count always reports the number of discovered Wi-Fi interfaces. */
int mdp_wifi_list_interfaces(int *interface_indices, size_t capacity, size_t *out_count);
/* Select a specific Zephyr net_if index. The selected interface must be Wi-Fi. */
int mdp_wifi_select_interface(int interface_index);
/* Submits a station connect request. Completion must be checked via status/events. */
int mdp_wifi_connect(const struct mdp_wifi_config *config);
int mdp_wifi_disconnect(void);
int mdp_wifi_status_get(struct mdp_wifi_status *status);
bool mdp_wifi_is_available(void);
/* Blocking active scan on the selected STA iface; de-dupes by SSID keeping strongest RSSI. */
int mdp_wifi_scan(struct mdp_wifi_scan_entry *out, size_t capacity, size_t *out_count,
                  int32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* MDP_WIFI_H_ */
