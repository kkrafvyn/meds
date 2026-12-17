#ifndef MDP_OFFLINE_H_
#define MDP_OFFLINE_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_connectivity_mode {
    MDP_CONN_ONLINE = 0,
    MDP_CONN_LOCAL,
    MDP_CONN_CACHED
};

struct mdp_live_snapshot {
    int32_t hr_bpm;
    int32_t spo2_pct;
    int32_t temp_c_x100;
    int32_t resp_rpm;
    uint32_t alarm_flags;
    uint32_t uptime_s;
    uint32_t captured_uptime_s;
    bool valid;
    bool cached;
};

struct mdp_offline_status {
    enum mdp_connectivity_mode mode;
    bool ap_active;
    char ap_ssid[33];
    bool sta_connected;
    char sta_ssid[33];
    char sta_ipv4[16];
    bool ward_reachable;
    uint32_t sync_pending;
    uint32_t sync_capacity;
    bool sync_nearly_full;
    bool writes_allowed;
    bool live_cached;
    uint32_t live_age_s;
    char banner[64];
};

int mdp_offline_init(void);
/* Engineering default only: product configuration must set its own freshness. */
int mdp_offline_set_freshness(uint32_t max_age_s);
int mdp_offline_live_invalidate(void);
int mdp_offline_update(void);
int mdp_offline_status_get(struct mdp_offline_status *out);
int mdp_offline_live_get(struct mdp_live_snapshot *out);
int mdp_offline_live_publish(const struct mdp_live_snapshot *snap);
int mdp_offline_set_ward_reachable(bool reachable);
uint32_t mdp_offline_sync_pending(void);
int mdp_offline_try_drain_sync(void);
const char *mdp_connectivity_mode_name(enum mdp_connectivity_mode mode);

#ifdef __cplusplus
}
#endif

#endif /* MDP_OFFLINE_H_ */
