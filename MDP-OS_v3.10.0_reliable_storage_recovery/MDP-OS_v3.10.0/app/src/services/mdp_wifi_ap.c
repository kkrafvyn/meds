#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_profile.h"
#include "mdp/mdp_setup.h"
#include "mdp/mdp_wifi_ap.h"

#if defined(CONFIG_MDP_WIFI_AP)
#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4_server.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_REGISTER(mdp_wifi_ap, CONFIG_LOG_DEFAULT_LEVEL);

static struct net_if *ap_iface;
static char ap_ssid[MDP_WIFI_AP_SSID_MAX + 1U];
static bool ap_active;
static char ap_password[33];
static bool want_ap;
static bool callback_registered;
static bool ap_enable_in_flight;
static struct mdp_wifi_ap_client clients[MDP_WIFI_AP_CLIENT_MAX];
static size_t client_count;
static struct net_mgmt_event_callback wifi_cb;
K_MUTEX_DEFINE(ap_lock);
static struct k_work_delayable ap_watchdog_work;

static void wipe_secret(void *data, size_t size) {
  volatile unsigned char *p = data;
  while (size--)
    *p++ = 0;
}

static void sanitize_ssid_prefix(char *dst, size_t capacity, const char *src) {
  size_t o = 0U;

  if (dst == NULL || capacity == 0U) {
    return;
  }
  if (src == NULL || src[0] == '\0') {
    src = "MDP";
  }
  for (size_t i = 0U; src[i] != '\0' && o + 1U < capacity; ++i) {
    const char c = src[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_') {
      dst[o++] = c;
    } else if (c == ' ' || c == '/') {
      dst[o++] = '-';
    }
  }
  dst[o] = '\0';
  if (o == 0U) {
    strncpy(dst, "MDP", capacity - 1U);
    dst[capacity - 1U] = '\0';
  }
}

static void build_ssid(char *out, size_t capacity) {
  char prefix[24];
  uint8_t mac[6] = {0};
  const struct mdp_device_profile *profile = mdp_profile_get();
  struct net_if *sta = net_if_get_wifi_sta();
  struct net_linkaddr *ll = NULL;

  sanitize_ssid_prefix(prefix, sizeof(prefix),
                       (profile != NULL) ? profile->product_id : "MDP");
  /* Prefer STA base MAC so the SSID matches the chip MAC printed by esptool. */
  if (sta != NULL) {
    ll = net_if_get_link_addr(sta);
  }
  if ((ll == NULL || ll->len < 6U) && ap_iface != NULL) {
    ll = net_if_get_link_addr(ap_iface);
  }
  if (ll != NULL && ll->len >= 6U) {
    memcpy(mac, ll->addr, 6U);
  }
  (void)snprintf(out, capacity, "%s-%02X%02X%02X", prefix, mac[3], mac[4],
                 mac[5]);
  out[capacity - 1U] = '\0';
}

static int enable_ap_iface(void) {
  struct wifi_connect_req_params ap_config;
  int rc;

  if (ap_iface == NULL || ap_enable_in_flight) {
    return -EBUSY;
  }
  memset(&ap_config, 0, sizeof(ap_config));
  ap_config.ssid = (const uint8_t *)ap_ssid;
  ap_config.ssid_length = (uint8_t)strnlen(ap_ssid, MDP_WIFI_AP_SSID_MAX);
  ap_config.channel = 1;
  ap_config.band = WIFI_FREQ_BAND_2_4_GHZ;
  if (!mdp_setup_active())
    return -EACCES;
  ap_config.security = WIFI_SECURITY_TYPE_PSK;
  ap_config.psk = (const uint8_t *)ap_password;
  ap_config.psk_length = 32;
  ap_enable_in_flight = true;
  rc = net_mgmt(NET_REQUEST_WIFI_AP_ENABLE, ap_iface, &ap_config,
                sizeof(ap_config));
  if (rc != 0) {
    ap_enable_in_flight = false;
  }
  return rc;
}

/* Debounced recovery only: ESP may emit a transient disable during bring-up. */
static void ap_watchdog_handler(struct k_work *work) {
  ARG_UNUSED(work);
  if (!want_ap || ap_iface == NULL || ap_active || ap_enable_in_flight) {
    return;
  }
  LOG_WRN("SoftAP still down; attempting recovery enable");
  if (enable_ap_iface() != 0) {
    (void)k_work_reschedule(&ap_watchdog_work, K_SECONDS(5));
  }
}

static int client_find(const uint8_t mac[6]) {
  for (size_t i = 0U; i < client_count; ++i) {
    if (memcmp(clients[i].mac, mac, 6U) == 0) {
      return (int)i;
    }
  }
  return -1;
}

static void on_sta_connected(const struct wifi_ap_sta_info *info) {
  int idx;

  if (info == NULL) {
    return;
  }
  k_mutex_lock(&ap_lock, K_FOREVER);
  idx = client_find(info->mac);
  if (idx < 0 && client_count < MDP_WIFI_AP_CLIENT_MAX) {
    idx = (int)client_count++;
    memset(&clients[idx], 0, sizeof(clients[idx]));
    memcpy(clients[idx].mac, info->mac, 6U);
  }
  if (idx >= 0) {
    clients[idx].connected = true;
  }
  k_mutex_unlock(&ap_lock);
}

static void on_sta_disconnected(const struct wifi_ap_sta_info *info) {
  int idx;

  if (info == NULL) {
    return;
  }
  k_mutex_lock(&ap_lock, K_FOREVER);
  idx = client_find(info->mac);
  if (idx >= 0) {
    clients[idx].connected = false;
  }
  k_mutex_unlock(&ap_lock);
}

static void wifi_event_handler(struct net_mgmt_event_callback *cb,
                               uint64_t mgmt_event, struct net_if *iface) {
  ARG_UNUSED(iface);
  switch (mgmt_event) {
  case NET_EVENT_WIFI_AP_ENABLE_RESULT:
    ap_enable_in_flight = false;
    ap_active = want_ap && cb->info != NULL &&
                ((const struct wifi_status *)cb->info)->status == 0;
    if (ap_active) {
      LOG_INF("SoftAP enabled SSID=%s", ap_ssid);
    } else if (want_ap) {
      (void)k_work_reschedule(&ap_watchdog_work, K_SECONDS(3));
    }
    break;
  case NET_EVENT_WIFI_AP_DISABLE_RESULT:
    ap_enable_in_flight = false;
    ap_active = false;
    /* Ignore transient disable during enable; only recover if it stays down. */
    if (want_ap) {
      (void)k_work_reschedule(&ap_watchdog_work, K_SECONDS(3));
    }
    break;
  case NET_EVENT_WIFI_AP_STA_CONNECTED:
    on_sta_connected((const struct wifi_ap_sta_info *)cb->info);
    break;
  case NET_EVENT_WIFI_AP_STA_DISCONNECTED:
    on_sta_disconnected((const struct wifi_ap_sta_info *)cb->info);
    break;
  default:
    break;
  }
}

static int configure_ap_ipv4(void) {
  struct net_in_addr addr;
  struct net_in_addr netmask;
  struct net_in_addr pool;

  if (net_addr_pton(NET_AF_INET, MDP_WIFI_AP_IP, &addr) != 0) {
    return -EINVAL;
  }
  if (net_addr_pton(NET_AF_INET, MDP_WIFI_AP_NETMASK, &netmask) != 0) {
    return -EINVAL;
  }

  net_if_ipv4_set_gw(ap_iface, &addr);
  if (net_if_ipv4_addr_add(ap_iface, &addr, NET_ADDR_MANUAL, 0) == NULL) {
    LOG_WRN("AP IPv4 already present or failed to add");
  }
  if (!net_if_ipv4_set_netmask_by_addr(ap_iface, &addr, &netmask)) {
    return -EIO;
  }

  pool = addr;
  pool.s4_addr[3] = (uint8_t)(pool.s4_addr[3] + 10U);
  if (net_dhcpv4_server_start(ap_iface, &pool) != 0) {
    LOG_WRN("DHCPv4 server start failed (may already be running)");
  }
  return 0;
}

int mdp_wifi_ap_start(void) {
  int rc;
  struct mdp_setup_secrets local;
  if (mdp_setup_get_local_secrets(&local) != 0)
    return -EACCES;
  memcpy(ap_password, local.ap_password, sizeof(ap_password));
  wipe_secret(&local, sizeof(local));

  k_work_init_delayable(&ap_watchdog_work, ap_watchdog_handler);
  ap_iface = net_if_get_wifi_sap();
  if (ap_iface == NULL) {
    /* Some ESP builds share the STA iface for AP+STA. */
    ap_iface = net_if_get_wifi_sta();
  }
  if (ap_iface == NULL || !net_if_is_wifi(ap_iface)) {
    wipe_secret(ap_password, sizeof(ap_password));
    return -ENODEV;
  }

  build_ssid(ap_ssid, sizeof(ap_ssid));
  memset(clients, 0, sizeof(clients));
  client_count = 0U;
  want_ap = true;

  if (!callback_registered) {
    net_mgmt_init_event_callback(&wifi_cb, wifi_event_handler,
                                 NET_EVENT_WIFI_AP_ENABLE_RESULT |
                                     NET_EVENT_WIFI_AP_DISABLE_RESULT |
                                     NET_EVENT_WIFI_AP_STA_CONNECTED |
                                     NET_EVENT_WIFI_AP_STA_DISCONNECTED);
    net_mgmt_add_event_callback(&wifi_cb);
    callback_registered = true;
  }

  rc = configure_ap_ipv4();
  if (rc != 0) {
    LOG_WRN("AP IPv4 configure rc=%d", rc);
  }

  rc = enable_ap_iface();
  if (rc != 0) {
    LOG_ERR("AP enable failed: %d", rc);
    want_ap = false;
    wipe_secret(ap_password, sizeof(ap_password));
    return rc;
  }
  return 0;
}

int mdp_wifi_ap_stop(void) {
  int rc;

  want_ap = false;
  (void)k_work_cancel_delayable(&ap_watchdog_work);
  if (ap_iface == NULL) {
    wipe_secret(ap_password, sizeof(ap_password));
    return -ENODEV;
  }
  rc = net_mgmt(NET_REQUEST_WIFI_AP_DISABLE, ap_iface, NULL, 0U);
  ap_active = false;
  wipe_secret(ap_password, sizeof(ap_password));
  return rc;
}

bool mdp_wifi_ap_is_active(void) { return ap_active; }

int mdp_wifi_ap_status_get(struct mdp_wifi_ap_status *status) {
  if (status == NULL) {
    return -EINVAL;
  }
  memset(status, 0, sizeof(*status));
  status->active = ap_active;
  strncpy(status->ssid, ap_ssid, sizeof(status->ssid) - 1U);
  strncpy(status->ipv4, MDP_WIFI_AP_IP, sizeof(status->ipv4) - 1U);
  k_mutex_lock(&ap_lock, K_FOREVER);
  status->client_count = 0U;
  for (size_t i = 0U; i < client_count; ++i) {
    if (clients[i].connected) {
      status->client_count++;
    }
  }
  k_mutex_unlock(&ap_lock);
  return 0;
}

int mdp_wifi_ap_ssid_get(char *ssid, size_t capacity) {
  if (ssid == NULL || capacity == 0U) {
    return -EINVAL;
  }
  if (ap_ssid[0] == '\0') {
    build_ssid(ap_ssid, sizeof(ap_ssid));
  }
  strncpy(ssid, ap_ssid, capacity - 1U);
  ssid[capacity - 1U] = '\0';
  return 0;
}

size_t mdp_wifi_ap_client_count(void) {
  size_t n = 0U;

  k_mutex_lock(&ap_lock, K_FOREVER);
  for (size_t i = 0U; i < client_count; ++i) {
    if (clients[i].connected) {
      n++;
    }
  }
  k_mutex_unlock(&ap_lock);
  return n;
}

int mdp_wifi_ap_client_get(size_t index, struct mdp_wifi_ap_client *out) {
  size_t seen = 0U;

  if (out == NULL) {
    return -EINVAL;
  }
  k_mutex_lock(&ap_lock, K_FOREVER);
  for (size_t i = 0U; i < client_count; ++i) {
    if (!clients[i].connected) {
      continue;
    }
    if (seen == index) {
      *out = clients[i];
      k_mutex_unlock(&ap_lock);
      return 0;
    }
    seen++;
  }
  k_mutex_unlock(&ap_lock);
  return -ENOENT;
}

#else /* !CONFIG_MDP_WIFI_AP */

int mdp_wifi_ap_start(void) { return -ENOTSUP; }
int mdp_wifi_ap_stop(void) { return -ENOTSUP; }
bool mdp_wifi_ap_is_active(void) { return false; }
int mdp_wifi_ap_status_get(struct mdp_wifi_ap_status *status) {
  if (status != NULL) {
    memset(status, 0, sizeof(*status));
  }
  return -ENOTSUP;
}
int mdp_wifi_ap_ssid_get(char *ssid, size_t capacity) {
  if (ssid != NULL && capacity > 0U) {
    ssid[0] = '\0';
  }
  return -ENOTSUP;
}
size_t mdp_wifi_ap_client_count(void) { return 0U; }
int mdp_wifi_ap_client_get(size_t index, struct mdp_wifi_ap_client *out) {
  (void)index;
  (void)out;
  return -ENOTSUP;
}

#endif /* CONFIG_MDP_WIFI_AP */
