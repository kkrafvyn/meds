#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_credentials_store.h"
#include "mdp/mdp_zephyr_nvs.h"

#if defined(CONFIG_MDP_WIFI_AP) || defined(CONFIG_MDP_WIFI)

#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>

LOG_MODULE_REGISTER(mdp_wifi_cfg, CONFIG_LOG_DEFAULT_LEVEL);

#ifndef MDP_NVS_WIFI_CFG_ID
#define MDP_NVS_WIFI_CFG_ID 0x3200U
#endif

#define MDP_WIFI_TRIAL_TIMEOUT_S 30U

struct mdp_device_wifi_persisted {
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    char wifi_password[MDP_WIFI_PSK_MAX + 1U];
    bool open_network;
    char ward_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
    char fallback_url[MDP_DEVICE_WIFI_WARD_URL_MAX];
    uint32_t magic;
};

#define MDP_WIFI_CFG_MAGIC 0x4D445057U /* MDPW */

static struct mdp_device_wifi_config cached;
static struct k_mutex cfg_lock;
static bool ready;

static void wipe_password(char *password, size_t length)
{
    if (password != NULL) {
        volatile unsigned char *p = (volatile unsigned char *)password;
        while (length--) *p++ = 0;
    }
}

/* The on-flash v2 record contains authenticated ciphertext only. Key custody
 * is a platform provisioning responsibility; no key is created automatically. */
struct mdp_wifi_config_envelope {
    uint32_t magic;
    uint32_t key_id;
    uint32_t length;
    uint8_t nonce[MDP_CRYPTO_GCM_NONCE_BYTES];
    uint8_t ciphertext[sizeof(struct mdp_device_wifi_persisted) + MDP_CRYPTO_GCM_TAG_BYTES];
};
#ifndef CONFIG_MDP_WIFI_CREDENTIAL_KEY_ID
#define CONFIG_MDP_WIFI_CREDENTIAL_KEY_ID 0
#endif
static uint32_t credential_key_id = CONFIG_MDP_WIFI_CREDENTIAL_KEY_ID;
static const uint8_t config_aad[] = "mdp.wifi.config.v2";
int mdp_device_wifi_config_set_key_id(uint32_t key_id)
{
    if (ready || key_id == 0U) return -EINVAL;
    credential_key_id = key_id;
    return 0;
}
static int persistence_ready(void)
{
#if defined(CONFIG_MDP_NVS_BACKEND) && defined(CONFIG_MDP_PSA_CREDENTIALS)
    return credential_key_id != 0U && mdp_zephyr_nvs_is_ready() ? 0 : -EACCES;
#else
    return -ENOTSUP;
#endif
}
static int persist_save(const struct mdp_device_wifi_persisted *persisted)
{
    int rc = persistence_ready();
    if (rc != 0) return rc;
    struct mdp_wifi_config_envelope record = {0};
    size_t sealed_size = 0U;
    record.magic = 0x4d575632U;
    record.key_id = credential_key_id;
    rc = mdp_crypto_aead_seal(credential_key_id, (const uint8_t *)persisted, sizeof(*persisted),
                              config_aad, sizeof(config_aad)-1U, record.nonce,
                              record.ciphertext, sizeof(record.ciphertext), &sealed_size);
    if (rc == 0 && sealed_size <= sizeof(record.ciphertext)) {
        record.length = (uint32_t)sealed_size;
        rc = mdp_zephyr_nvs_wifi_config_save(&record, sizeof(record));
    } else if (rc == 0) rc = -EOVERFLOW;
    return rc;
}
static int persist_load(struct mdp_device_wifi_persisted *persisted)
{
    int rc = persistence_ready();
    if (rc != 0) return rc;
    struct mdp_wifi_config_envelope record = {0};
    rc = mdp_zephyr_nvs_wifi_config_load(&record, sizeof(record));
    if (rc != 0) return rc;
    if (record.magic != 0x4d575632U || record.key_id != credential_key_id ||
        record.length > sizeof(record.ciphertext)) return -EBADMSG;
    size_t plain_size = 0U;
    rc = mdp_crypto_aead_open(credential_key_id, record.nonce, record.ciphertext, record.length,
                              config_aad, sizeof(config_aad)-1U, (uint8_t *)persisted,
                              sizeof(*persisted), &plain_size);
    if (rc != 0) return rc;
    if (plain_size != sizeof(*persisted) || persisted->magic != MDP_WIFI_CFG_MAGIC ||
        memchr(persisted->ssid, '\0', sizeof(persisted->ssid)) == NULL ||
        memchr(persisted->wifi_password, '\0', sizeof(persisted->wifi_password)) == NULL ||
        memchr(persisted->ward_url, '\0', sizeof(persisted->ward_url)) == NULL ||
        memchr(persisted->fallback_url, '\0', sizeof(persisted->fallback_url)) == NULL) {
        wipe_password((char *)persisted, sizeof(*persisted));
        return -EBADMSG;
    }
    return 0;
}

static void cached_from_persisted(const struct mdp_device_wifi_persisted *p)
{
    memset(&cached, 0, sizeof(cached));
    strncpy(cached.ssid, p->ssid, sizeof(cached.ssid) - 1U);
    strncpy(cached.wifi_password, p->wifi_password, sizeof(cached.wifi_password) - 1U);
    cached.open_network = p->open_network;
    cached.wifi_password_set = (!p->open_network && p->wifi_password[0] != '\0');
    cached.first_boot = (p->ssid[0] == '\0');
    strncpy(cached.ward_url, p->ward_url, sizeof(cached.ward_url) - 1U);
    strncpy(cached.fallback_url, p->fallback_url, sizeof(cached.fallback_url) - 1U);
    if (cached.fallback_url[0] == '\0') {
        strncpy(cached.fallback_url, "http://192.168.4.1",
                sizeof(cached.fallback_url) - 1U);
    }
}

int mdp_device_wifi_config_init(void)
{
    struct mdp_device_wifi_persisted persisted;

    k_mutex_init(&cfg_lock);
    memset(&cached, 0, sizeof(cached));
    cached.first_boot = true;
    strncpy(cached.fallback_url, "http://192.168.4.1",
            sizeof(cached.fallback_url) - 1U);

    if (persist_load(&persisted) == 0) {
        cached_from_persisted(&persisted);
        wipe_password(persisted.wifi_password, sizeof(persisted.wifi_password));
    }
    ready = true;
    return 0;
}

int mdp_device_wifi_config_load(struct mdp_device_wifi_config *out)
{
    if (out == NULL || !ready) {
        return -EINVAL;
    }
    k_mutex_lock(&cfg_lock, K_FOREVER);
    *out = cached;
    k_mutex_unlock(&cfg_lock);
    return 0;
}

static void fill_sta_ipv4(char *buf, size_t capacity)
{
    struct net_if *iface;
    char addr_str[NET_IPV4_ADDR_LEN];

    if (buf == NULL || capacity == 0U) {
        return;
    }
    buf[0] = '\0';
#if defined(CONFIG_NET_IPV4)
    iface = net_if_get_wifi_sta();
    if (iface == NULL) {
        return;
    }
    if (net_if_ipv4_get_global_addr(iface, NET_ADDR_PREFERRED) != NULL ||
        net_if_ipv4_get_global_addr(iface, NET_ADDR_ANY_STATE) != NULL) {
        const struct in_addr *a = net_if_ipv4_get_global_addr(iface, NET_ADDR_ANY_STATE);

        if (a != NULL && net_addr_ntop(NET_AF_INET, a, addr_str, sizeof(addr_str)) != NULL) {
            strncpy(buf, addr_str, capacity - 1U);
            buf[capacity - 1U] = '\0';
        }
    }
#else
    (void)capacity;
    (void)iface;
    (void)addr_str;
#endif
}

int mdp_device_wifi_config_get_public(struct mdp_device_wifi_public *out)
{
    if (out == NULL || !ready) {
        return -EINVAL;
    }
    memset(out, 0, sizeof(*out));
    k_mutex_lock(&cfg_lock, K_FOREVER);
    strncpy(out->ssid, cached.ssid, sizeof(out->ssid) - 1U);
    out->wifi_password_set = cached.wifi_password_set;
    out->open_network = cached.open_network;
    out->first_boot = cached.first_boot;
    strncpy(out->ward_url, cached.ward_url, sizeof(out->ward_url) - 1U);
    strncpy(out->fallback_url, cached.fallback_url, sizeof(out->fallback_url) - 1U);
    k_mutex_unlock(&cfg_lock);
    fill_sta_ipv4(out->sta_ipv4, sizeof(out->sta_ipv4));
    return 0;
}

bool mdp_device_wifi_config_is_first_boot(void)
{
    return ready ? cached.first_boot : true;
}

static int wait_for_association(const char *expected_ssid, uint32_t timeout_s)
{
    uint32_t elapsed = 0U;

    while (elapsed < timeout_s) {
        struct mdp_wifi_status status;

        if (mdp_wifi_status_get(&status) == 0 && status.connected) {
            if (expected_ssid != NULL && expected_ssid[0] != '\0' &&
                strncmp(status.ssid, expected_ssid, MDP_WIFI_SSID_MAX) != 0) {
                return -EILSEQ;
            }
            return 0;
        }
        k_sleep(K_SECONDS(1));
        elapsed++;
    }
    return -ETIMEDOUT;
}

int mdp_device_wifi_config_apply(const char *ssid,
                                 const char *password,
                                 bool open_network,
                                 bool keep_password_if_blank,
                                 enum mdp_device_wifi_apply_result *result,
                                 char *sta_ip_out,
                                 size_t sta_ip_capacity)
{
    struct mdp_wifi_config cfg;
    struct mdp_device_wifi_persisted previous;
    struct mdp_device_wifi_persisted next;
    char trial_password[MDP_WIFI_PSK_MAX + 1U];
    int rc;

    if (result != NULL) {
        *result = MDP_DEVICE_WIFI_APPLY_INVALID;
    }
    if (ssid == NULL || ssid[0] == '\0' || !ready || strnlen(ssid, MDP_WIFI_SSID_MAX + 1U) > MDP_WIFI_SSID_MAX) {
        return -EINVAL;
    }

    rc = persistence_ready();
    if (rc != 0) return rc;

    k_mutex_lock(&cfg_lock, K_FOREVER);
    memset(&previous, 0, sizeof(previous));
    previous.magic = MDP_WIFI_CFG_MAGIC;
    strncpy(previous.ssid, cached.ssid, sizeof(previous.ssid) - 1U);
    strncpy(previous.wifi_password, cached.wifi_password,
            sizeof(previous.wifi_password) - 1U);
    previous.open_network = cached.open_network;
    strncpy(previous.ward_url, cached.ward_url, sizeof(previous.ward_url) - 1U);
    strncpy(previous.fallback_url, cached.fallback_url,
            sizeof(previous.fallback_url) - 1U);

    memset(trial_password, 0, sizeof(trial_password));
    if (open_network) {
        /* open network clears password */
    } else if (password != NULL && password[0] != '\0') {
        size_t len = strnlen(password, MDP_WIFI_PSK_MAX + 1U);
        if (len < 8U || len > MDP_WIFI_PSK_MAX) {
            k_mutex_unlock(&cfg_lock);
            if (result != NULL) {
                *result = MDP_DEVICE_WIFI_APPLY_INVALID;
            }
            return -EINVAL;
        }
        strncpy(trial_password, password, sizeof(trial_password) - 1U);
    } else if (keep_password_if_blank && cached.wifi_password_set) {
        strncpy(trial_password, cached.wifi_password, sizeof(trial_password) - 1U);
    } else if (!open_network) {
        k_mutex_unlock(&cfg_lock);
        if (result != NULL) {
            *result = MDP_DEVICE_WIFI_APPLY_INVALID;
        }
        return -EINVAL;
    }
    k_mutex_unlock(&cfg_lock);

    memset(&cfg, 0, sizeof(cfg));
    cfg.ssid = ssid;
    cfg.password = open_network ? NULL : trial_password;
    cfg.security = open_network ? MDP_WIFI_SECURITY_OPEN : MDP_WIFI_SECURITY_WPA2_PSK;
    cfg.connect_timeout_s = MDP_WIFI_TRIAL_TIMEOUT_S;

    (void)mdp_wifi_init();
    rc = mdp_wifi_connect(&cfg);
    if (rc != 0) {
        wipe_password(trial_password, sizeof(trial_password));
        if (result != NULL) {
            *result = MDP_DEVICE_WIFI_APPLY_TRIAL_FAILED;
        }
        return rc;
    }

    rc = wait_for_association(ssid, MDP_WIFI_TRIAL_TIMEOUT_S);
    if (rc == -EILSEQ) {
        wipe_password(trial_password, sizeof(trial_password));
        if (result != NULL) {
            *result = MDP_DEVICE_WIFI_APPLY_SSID_MISMATCH;
        }
        (void)mdp_wifi_disconnect();
        return -EILSEQ;
    }
    if (rc != 0) {
        wipe_password(trial_password, sizeof(trial_password));
        if (result != NULL) {
            *result = MDP_DEVICE_WIFI_APPLY_TRIAL_FAILED;
        }
        (void)mdp_wifi_disconnect();
        /* Keep previous NVS untouched */
        return rc;
    }

    memset(&next, 0, sizeof(next));
    next.magic = MDP_WIFI_CFG_MAGIC;
    strncpy(next.ssid, ssid, sizeof(next.ssid) - 1U);
    if (!open_network) {
        strncpy(next.wifi_password, trial_password, sizeof(next.wifi_password) - 1U);
    }
    next.open_network = open_network;
    strncpy(next.ward_url, previous.ward_url, sizeof(next.ward_url) - 1U);
    strncpy(next.fallback_url, previous.fallback_url, sizeof(next.fallback_url) - 1U);

    rc = persist_save(&next);
    wipe_password(trial_password, sizeof(trial_password));
    wipe_password(previous.wifi_password, sizeof(previous.wifi_password));
    if (rc != 0) {
        if (result != NULL) {
            *result = MDP_DEVICE_WIFI_APPLY_TRIAL_FAILED;
        }
        return rc;
    }

    k_mutex_lock(&cfg_lock, K_FOREVER);
    cached_from_persisted(&next);
    wipe_password(next.wifi_password, sizeof(next.wifi_password));
    k_mutex_unlock(&cfg_lock);

    if (sta_ip_out != NULL && sta_ip_capacity > 0U) {
        fill_sta_ipv4(sta_ip_out, sta_ip_capacity);
    }
    if (result != NULL) {
        *result = MDP_DEVICE_WIFI_APPLY_OK;
    }
    return 0;
}

int mdp_device_wifi_config_set_ward_url(const char *ward_url)
{
    if (!ward_url || !ready || strnlen(ward_url, MDP_DEVICE_WIFI_WARD_URL_MAX) >= MDP_DEVICE_WIFI_WARD_URL_MAX) return -EINVAL;
    struct mdp_device_wifi_persisted next = {0};
    k_mutex_lock(&cfg_lock, K_FOREVER);
    next.magic = MDP_WIFI_CFG_MAGIC;
    strncpy(next.ssid, cached.ssid, sizeof(next.ssid)-1U);
    strncpy(next.wifi_password, cached.wifi_password, sizeof(next.wifi_password)-1U);
    next.open_network = cached.open_network;
    strncpy(next.ward_url, ward_url, sizeof(next.ward_url)-1U);
    strncpy(next.fallback_url, cached.fallback_url, sizeof(next.fallback_url)-1U);
    int rc = persist_save(&next);
    if (rc == 0) cached_from_persisted(&next);
    wipe_password((char *)&next, sizeof(next));
    k_mutex_unlock(&cfg_lock);
    return rc;
}

int mdp_device_wifi_config_connect_stored(void)
{
    struct mdp_wifi_config cfg;

    if (!ready || cached.ssid[0] == '\0') {
        return -ENOENT;
    }
    memset(&cfg, 0, sizeof(cfg));
    cfg.ssid = cached.ssid;
    cfg.password = cached.open_network ? NULL : cached.wifi_password;
    cfg.security = cached.open_network ? MDP_WIFI_SECURITY_OPEN :
                                         MDP_WIFI_SECURITY_WPA2_PSK;
    cfg.connect_timeout_s = 30U;
    (void)mdp_wifi_init();
    return mdp_wifi_connect(&cfg);
}

#else /* stubs */
int mdp_device_wifi_config_set_key_id(uint32_t id) { (void)id; return -ENOTSUP; }

int mdp_device_wifi_config_init(void) { return 0; }
int mdp_device_wifi_config_load(struct mdp_device_wifi_config *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->first_boot = true;
    }
    return -ENOTSUP;
}
int mdp_device_wifi_config_get_public(struct mdp_device_wifi_public *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->first_boot = true;
        strncpy(out->fallback_url, "http://192.168.4.1",
                sizeof(out->fallback_url) - 1U);
    }
    return -ENOTSUP;
}
bool mdp_device_wifi_config_is_first_boot(void) { return true; }
int mdp_device_wifi_config_apply(const char *ssid, const char *password,
                                 bool open_network, bool keep_password_if_blank,
                                 enum mdp_device_wifi_apply_result *result,
                                 char *sta_ip_out, size_t sta_ip_capacity)
{
    (void)ssid;
    (void)password;
    (void)open_network;
    (void)keep_password_if_blank;
    (void)sta_ip_out;
    (void)sta_ip_capacity;
    if (result != NULL) {
        *result = MDP_DEVICE_WIFI_APPLY_INVALID;
    }
    return -ENOTSUP;
}
int mdp_device_wifi_config_set_ward_url(const char *ward_url)
{
    (void)ward_url;
    return -ENOTSUP;
}
int mdp_device_wifi_config_connect_stored(void) { return -ENOTSUP; }

#endif
