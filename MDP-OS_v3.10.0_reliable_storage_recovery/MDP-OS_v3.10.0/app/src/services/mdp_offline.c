#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_offline.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_ap.h"

#ifndef CONFIG_MDP_NET_OUTBOX_DEPTH
#define CONFIG_MDP_NET_OUTBOX_DEPTH 8
#endif

#define MDP_LIVE_CACHE_MAX_S (24U * 60U * 60U)
#define MDP_SYNC_NEARLY_FULL_PCT 80U

static struct mdp_live_snapshot live;
static struct mdp_live_snapshot live_cache;
static bool ward_reachable;
static struct k_mutex offline_lock;
static bool ready;
static uint32_t max_live_age_s = 5U;

int mdp_offline_set_freshness(uint32_t age_s)
{
    if (!ready || age_s == 0U || age_s > MDP_LIVE_CACHE_MAX_S) return -EINVAL;
    k_mutex_lock(&offline_lock, K_FOREVER); max_live_age_s = age_s; k_mutex_unlock(&offline_lock); return 0;
}
int mdp_offline_live_invalidate(void)
{
    if (!ready) return -EACCES;
    k_mutex_lock(&offline_lock, K_FOREVER); live.valid = false; k_mutex_unlock(&offline_lock); return 0;
}

int mdp_offline_init(void)
{
    k_mutex_init(&offline_lock);
    memset(&live, 0, sizeof(live));
    memset(&live_cache, 0, sizeof(live_cache));
    ward_reachable = false;
    ready = true;
    return 0;
}

uint32_t mdp_offline_sync_pending(void)
{
    return mdp_meddata_outbox_count();
}

int mdp_offline_set_ward_reachable(bool reachable)
{
    ward_reachable = reachable;
    return 0;
}

int mdp_offline_live_publish(const struct mdp_live_snapshot *snap)
{
    if (snap == NULL || !ready) {
        return -EINVAL;
    }
    k_mutex_lock(&offline_lock, K_FOREVER);
    live = *snap;
    live.valid = snap->valid;
    live.cached = false;
    live.captured_uptime_s = (uint32_t)(k_uptime_get() / 1000ULL);
    if (live.valid) live_cache = live;
    k_mutex_unlock(&offline_lock);
    return 0;
}

int mdp_offline_live_get(struct mdp_live_snapshot *out)
{
    uint32_t now_s;

    if (out == NULL || !ready) {
        return -EINVAL;
    }
    now_s = (uint32_t)(k_uptime_get() / 1000ULL);
    k_mutex_lock(&offline_lock, K_FOREVER);
    if (live.valid && (now_s - live.captured_uptime_s) <= max_live_age_s) {
        *out = live;
        out->uptime_s = now_s;
        k_mutex_unlock(&offline_lock);
        return 0;
    }
    if (live_cache.valid &&
        (now_s - live_cache.captured_uptime_s) <= MDP_LIVE_CACHE_MAX_S) {
        *out = live_cache;
        out->valid = false;
        out->cached = true;
        out->uptime_s = now_s;
        k_mutex_unlock(&offline_lock);
        return 0;
    }
    memset(out, 0, sizeof(*out));
    k_mutex_unlock(&offline_lock);
    return -ENOENT;
}

int mdp_offline_update(void)
{
    /* Placeholder for ward reachability probe using configured ward_url. */
    struct mdp_device_wifi_public pub;

    if (mdp_device_wifi_config_get_public(&pub) == 0 && pub.ward_url[0] != '\0' &&
        pub.sta_ipv4[0] != '\0') {
        /* Without a real HTTP client probe here, ward is considered reachable
         * only when explicitly set via mdp_offline_set_ward_reachable(). */
    }
    return 0;
}

int mdp_offline_status_get(struct mdp_offline_status *out)
{
    struct mdp_wifi_status wifi;
    struct mdp_wifi_ap_status ap;
    struct mdp_device_wifi_public pub;
    uint32_t now_s;
    uint32_t pending;
    uint32_t capacity;
    bool live_fresh = false;
    bool cache_ok = false;

    if (out == NULL || !ready) {
        return -EINVAL;
    }
    memset(out, 0, sizeof(*out));
    now_s = (uint32_t)(k_uptime_get() / 1000ULL);
    pending = mdp_offline_sync_pending();
    capacity = (uint32_t)CONFIG_MDP_NET_OUTBOX_DEPTH;
    if (capacity < 16U) {
        capacity = 16U; /* meddata outbox default floor */
    }

    out->sync_pending = pending;
    out->sync_capacity = capacity;
    out->sync_nearly_full =
        (capacity > 0U) &&
        ((pending * 100U) / capacity) >= MDP_SYNC_NEARLY_FULL_PCT;

    if (mdp_wifi_ap_status_get(&ap) == 0) {
        out->ap_active = ap.active;
        strncpy(out->ap_ssid, ap.ssid, sizeof(out->ap_ssid) - 1U);
    }
    if (mdp_wifi_status_get(&wifi) == 0) {
        out->sta_connected = wifi.connected;
        strncpy(out->sta_ssid, wifi.ssid, sizeof(out->sta_ssid) - 1U);
    }
    if (mdp_device_wifi_config_get_public(&pub) == 0) {
        strncpy(out->sta_ipv4, pub.sta_ipv4, sizeof(out->sta_ipv4) - 1U);
    }

    out->ward_reachable = ward_reachable && out->sta_connected;

    k_mutex_lock(&offline_lock, K_FOREVER);
    live_fresh = live.valid && (now_s - live.captured_uptime_s) <= max_live_age_s;
    if (!live_fresh && live_cache.valid) {
        out->live_age_s = now_s - live_cache.captured_uptime_s;
        cache_ok = (out->live_age_s <= MDP_LIVE_CACHE_MAX_S);
    } else if (live_fresh) {
        out->live_age_s = now_s - live.captured_uptime_s;
    }
    out->live_cached = (!live_fresh && cache_ok);
    k_mutex_unlock(&offline_lock);

    if (out->ward_reachable) {
        out->mode = MDP_CONN_ONLINE;
        strncpy(out->banner, "Device connected (online)", sizeof(out->banner) - 1U);
        out->writes_allowed = true;
    } else if (live_fresh || out->sta_connected || out->ap_active) {
        out->mode = MDP_CONN_LOCAL;
        if (pending > 0U) {
            strncpy(out->banner, "Offline / local monitoring only",
                    sizeof(out->banner) - 1U);
        } else {
            strncpy(out->banner, "Device connected (local)",
                    sizeof(out->banner) - 1U);
        }
        out->writes_allowed = true;
    } else if (cache_ok) {
        out->mode = MDP_CONN_CACHED;
        strncpy(out->banner, "Cached readings", sizeof(out->banner) - 1U);
        out->writes_allowed = false;
        out->live_cached = true;
    } else {
        out->mode = MDP_CONN_LOCAL;
        strncpy(out->banner, "Offline / local monitoring only",
                sizeof(out->banner) - 1U);
        out->writes_allowed = false;
    }
    return 0;
}

int mdp_offline_try_drain_sync(void)
{
    /* Reachability is not a delivery ACK. The authenticated outbox transport
     * owns send/ack/commit; this legacy helper must never drop records. */
    return ward_reachable ? -ENOTSUP : -ENETUNREACH;
}

const char *mdp_connectivity_mode_name(enum mdp_connectivity_mode mode)
{
    switch (mode) {
    case MDP_CONN_ONLINE: return "online";
    case MDP_CONN_LOCAL: return "local";
    case MDP_CONN_CACHED: return "cached";
    default: return "unknown";
    }
}
