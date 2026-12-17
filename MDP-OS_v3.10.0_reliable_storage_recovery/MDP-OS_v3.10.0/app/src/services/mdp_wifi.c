#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_wifi.h"

#if defined(CONFIG_MDP_WIFI)
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/wifi_mgmt.h>

K_MUTEX_DEFINE(wifi_lock);
static struct net_if *selected_iface;

static K_MUTEX_DEFINE(scan_lock);
static struct k_sem scan_done_sem;
static struct net_mgmt_event_callback scan_cb;
static bool scan_cb_ready;
static struct mdp_wifi_scan_entry scan_buf[MDP_WIFI_SCAN_MAX];
static size_t scan_count;
static bool scan_in_progress;

static struct net_if *get_selected_iface(void)
{
    struct net_if *iface;

    k_mutex_lock(&wifi_lock, K_FOREVER);
    iface = selected_iface;
    k_mutex_unlock(&wifi_lock);
    return iface;
}

static int scan_find_ssid(const char *ssid)
{
    for (size_t i = 0U; i < scan_count; ++i) {
        if (strncmp(scan_buf[i].ssid, ssid, MDP_WIFI_SSID_MAX) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static void scan_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
                               struct net_if *iface)
{
    ARG_UNUSED(iface);

    if (!scan_in_progress) {
        return;
    }

    if (mgmt_event == NET_EVENT_WIFI_SCAN_RESULT) {
        const struct wifi_scan_result *res = (const struct wifi_scan_result *)cb->info;
        char ssid[MDP_WIFI_SSID_MAX + 1U];
        size_t len;
        int idx;

        if (res == NULL || res->ssid_length == 0U) {
            return;
        }
        len = res->ssid_length;
        if (len > MDP_WIFI_SSID_MAX) {
            len = MDP_WIFI_SSID_MAX;
        }
        memcpy(ssid, res->ssid, len);
        ssid[len] = '\0';

        idx = scan_find_ssid(ssid);
        if (idx < 0) {
            if (scan_count >= MDP_WIFI_SCAN_MAX) {
                return;
            }
            idx = (int)scan_count++;
            memset(&scan_buf[idx], 0, sizeof(scan_buf[idx]));
            memcpy(scan_buf[idx].ssid, ssid, len + 1U);
            scan_buf[idx].rssi_dbm = res->rssi;
            scan_buf[idx].channel = res->channel;
            scan_buf[idx].security_type = (int)res->security;
        } else if (res->rssi > scan_buf[idx].rssi_dbm) {
            scan_buf[idx].rssi_dbm = res->rssi;
            scan_buf[idx].channel = res->channel;
            scan_buf[idx].security_type = (int)res->security;
        }
        return;
    }

    if (mgmt_event == NET_EVENT_WIFI_SCAN_DONE) {
        scan_in_progress = false;
        k_sem_give(&scan_done_sem);
    }
}

static void scan_ensure_callback(void)
{
    if (scan_cb_ready) {
        return;
    }
    k_sem_init(&scan_done_sem, 0, 1);
    net_mgmt_init_event_callback(&scan_cb, scan_event_handler,
                                 NET_EVENT_WIFI_SCAN_RESULT | NET_EVENT_WIFI_SCAN_DONE);
    net_mgmt_add_event_callback(&scan_cb);
    scan_cb_ready = true;
}

int mdp_wifi_init(void)
{
    /* This manager connects station interfaces only. AP/P2P interfaces may
     * still appear in mdp_wifi_list_interfaces(), but are not auto-selected. */
    struct net_if *iface = net_if_get_wifi_sta();

    if (iface == NULL || !net_if_is_wifi(iface)) {
        return -ENODEV;
    }

    k_mutex_lock(&wifi_lock, K_FOREVER);
    selected_iface = iface;
    k_mutex_unlock(&wifi_lock);
    return 0;
}

struct mdp_wifi_list_context {
    int *indices;
    size_t capacity;
    size_t count;
};

static void collect_wifi_interface(struct net_if *iface, void *user_data)
{
    struct mdp_wifi_list_context *ctx = user_data;

    if (iface == NULL || ctx == NULL || !net_if_is_wifi(iface)) {
        return;
    }

    if (ctx->count < ctx->capacity && ctx->indices != NULL) {
        ctx->indices[ctx->count] = net_if_get_by_iface(iface);
    }
    ctx->count++;
}

int mdp_wifi_list_interfaces(int *interface_indices, size_t capacity, size_t *out_count)
{
    struct mdp_wifi_list_context ctx = {
        .indices = interface_indices,
        .capacity = capacity,
        .count = 0U
    };

    if (out_count == NULL || (capacity > 0U && interface_indices == NULL)) {
        return -EINVAL;
    }

    net_if_foreach(collect_wifi_interface, &ctx);
    *out_count = ctx.count;
    return (ctx.count > capacity) ? -ENOSPC : 0;
}

int mdp_wifi_select_interface(int interface_index)
{
    struct net_if *iface;

    if (interface_index <= 0) {
        return -EINVAL;
    }

    iface = net_if_get_by_index(interface_index);
    if (iface == NULL || !net_if_is_wifi(iface)) {
        return -ENODEV;
    }

    k_mutex_lock(&wifi_lock, K_FOREVER);
    selected_iface = iface;
    k_mutex_unlock(&wifi_lock);
    return 0;
}

static int validate_config(const struct mdp_wifi_config *config,
                           size_t *ssid_length,
                           size_t *password_length)
{
    if (config == NULL || config->ssid == NULL || ssid_length == NULL ||
        password_length == NULL) {
        return -EINVAL;
    }

    *ssid_length = strnlen(config->ssid, MDP_WIFI_SSID_MAX + 1U);
    if (*ssid_length == 0U || *ssid_length > MDP_WIFI_SSID_MAX) {
        return -EINVAL;
    }

    *password_length = (config->password == NULL) ? 0U :
                       strnlen(config->password, MDP_WIFI_PSK_MAX + 1U);

    switch (config->security) {
    case MDP_WIFI_SECURITY_OPEN:
        return (*password_length == 0U) ? 0 : -EINVAL;
    case MDP_WIFI_SECURITY_WPA2_PSK:
        /* WPA2 accepts an 8..63 character passphrase or a 64-digit hex PSK. */
        if (*password_length >= 8U && *password_length <= 63U) {
            return 0;
        }
        if (*password_length == 64U) {
            for (size_t i = 0U; i < *password_length; ++i) {
                const char c = config->password[i];
                const bool is_hex = (c >= '0' && c <= '9') ||
                                    (c >= 'a' && c <= 'f') ||
                                    (c >= 'A' && c <= 'F');
                if (!is_hex) {
                    return -EINVAL;
                }
            }
            return 0;
        }
        return -EINVAL;
    case MDP_WIFI_SECURITY_WPA3_SAE:
        return (*password_length >= 1U && *password_length <= 63U) ? 0 : -EINVAL;
    default:
        return -ENOTSUP;
    }
}

int mdp_wifi_connect(const struct mdp_wifi_config *config)
{
    struct net_if *iface = get_selected_iface();
    struct wifi_connect_req_params params;
    size_t ssid_length;
    size_t password_length;
    int rc;

    if (iface == NULL) {
        return -ENODEV;
    }
    rc = validate_config(config, &ssid_length, &password_length);
    if (rc != 0) {
        return rc;
    }

    memset(&params, 0, sizeof(params));
    params.ssid = (const uint8_t *)config->ssid;
    params.ssid_length = (uint8_t)ssid_length;
    params.timeout = (config->connect_timeout_s == 0U) ? 30 :
                     (int)config->connect_timeout_s;

    switch (config->security) {
    case MDP_WIFI_SECURITY_OPEN:
        params.security = WIFI_SECURITY_TYPE_NONE;
        break;
    case MDP_WIFI_SECURITY_WPA2_PSK:
        params.security = WIFI_SECURITY_TYPE_PSK;
        params.psk = (const uint8_t *)config->password;
        params.psk_length = (uint8_t)password_length;
        break;
    case MDP_WIFI_SECURITY_WPA3_SAE:
        params.security = WIFI_SECURITY_TYPE_SAE;
        params.sae_password = (const uint8_t *)config->password;
        params.sae_password_length = (uint8_t)password_length;
        params.mfp = WIFI_MFP_REQUIRED;
        break;
    default:
        return -ENOTSUP;
    }

    /* Zephyr's driver/supplicant consumes the request through net_mgmt. The
     * MDP layer deliberately does not retain SSID/password buffers. */
    return net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &params, sizeof(params));
}

int mdp_wifi_disconnect(void)
{
    struct net_if *iface = get_selected_iface();

    if (iface == NULL) {
        return -ENODEV;
    }
    return net_mgmt(NET_REQUEST_WIFI_DISCONNECT, iface, NULL, 0U);
}

int mdp_wifi_status_get(struct mdp_wifi_status *status)
{
    struct net_if *iface = get_selected_iface();
    struct wifi_iface_status zephyr_status;
    int rc;

    if (status == NULL) {
        return -EINVAL;
    }
    memset(status, 0, sizeof(*status));
    status->rssi_dbm = 0;
    if (iface == NULL) {
        return -ENODEV;
    }

    memset(&zephyr_status, 0, sizeof(zephyr_status));
    rc = net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, iface,
                  &zephyr_status, sizeof(zephyr_status));
    if (rc != 0) {
        return rc;
    }

    status->interface_available = true;
    status->interface_index = net_if_get_by_iface(iface);
    status->driver_state = zephyr_status.state;
    status->connected = (zephyr_status.state == WIFI_STATE_COMPLETED);
    status->rssi_dbm = zephyr_status.rssi;
    status->channel = zephyr_status.channel;
    status->security_type = (int)zephyr_status.security;
    if (zephyr_status.ssid_len > 0U) {
        size_t copy_length = zephyr_status.ssid_len;
        if (copy_length > MDP_WIFI_SSID_MAX) {
            copy_length = MDP_WIFI_SSID_MAX;
        }
        memcpy(status->ssid, zephyr_status.ssid, copy_length);
        status->ssid[copy_length] = '\0';
    }
    return 0;
}

bool mdp_wifi_is_available(void)
{
    return get_selected_iface() != NULL;
}

int mdp_wifi_scan(struct mdp_wifi_scan_entry *out, size_t capacity, size_t *out_count,
                  int32_t timeout_ms)
{
    struct net_if *iface = get_selected_iface();
    struct wifi_scan_params params;
    int rc;

    if (out_count == NULL || (capacity > 0U && out == NULL)) {
        return -EINVAL;
    }
    *out_count = 0U;
    if (iface == NULL) {
        return -ENODEV;
    }
    if (timeout_ms <= 0) {
        timeout_ms = 10000;
    }

    k_mutex_lock(&scan_lock, K_FOREVER);
    scan_ensure_callback();
    scan_count = 0U;
    memset(scan_buf, 0, sizeof(scan_buf));
    while (k_sem_take(&scan_done_sem, K_NO_WAIT) == 0) {
    }
    scan_in_progress = true;

    memset(&params, 0, sizeof(params));
    params.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    params.bands = 0U; /* all supported */
    params.max_bss_cnt = (uint16_t)MDP_WIFI_SCAN_MAX;

    rc = net_mgmt(NET_REQUEST_WIFI_SCAN, iface, &params, sizeof(params));
    if (rc != 0) {
        scan_in_progress = false;
        k_mutex_unlock(&scan_lock);
        return rc;
    }

    rc = k_sem_take(&scan_done_sem, K_MSEC(timeout_ms));
    scan_in_progress = false;
    if (rc != 0) {
        k_mutex_unlock(&scan_lock);
        return -ETIMEDOUT;
    }

    if (capacity > scan_count) {
        capacity = scan_count;
    }
    if (capacity > 0U) {
        memcpy(out, scan_buf, capacity * sizeof(struct mdp_wifi_scan_entry));
    }
    *out_count = capacity;
    k_mutex_unlock(&scan_lock);
    return 0;
}

#else /* CONFIG_MDP_WIFI */

int mdp_wifi_init(void) { return -ENOTSUP; }
int mdp_wifi_list_interfaces(int *interface_indices, size_t capacity, size_t *out_count)
{
    (void)interface_indices;
    (void)capacity;
    if (out_count != NULL) {
        *out_count = 0U;
    }
    return -ENOTSUP;
}
int mdp_wifi_select_interface(int interface_index)
{
    (void)interface_index;
    return -ENOTSUP;
}
int mdp_wifi_connect(const struct mdp_wifi_config *config)
{
    (void)config;
    return -ENOTSUP;
}
int mdp_wifi_disconnect(void) { return -ENOTSUP; }
int mdp_wifi_status_get(struct mdp_wifi_status *status)
{
    if (status != NULL) {
        memset(status, 0, sizeof(*status));
    }
    return -ENOTSUP;
}
bool mdp_wifi_is_available(void) { return false; }
int mdp_wifi_scan(struct mdp_wifi_scan_entry *out, size_t capacity, size_t *out_count,
                  int32_t timeout_ms)
{
    (void)out;
    (void)capacity;
    (void)timeout_ms;
    if (out_count != NULL) {
        *out_count = 0U;
    }
    return -ENOTSUP;
}

#endif /* CONFIG_MDP_WIFI */
