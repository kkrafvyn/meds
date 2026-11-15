#ifndef MDP_HEALTH_H_
#define MDP_HEALTH_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_health_flag {
    MDP_HEALTH_FLAG_NONE = 0U,
    MDP_HEALTH_FLAG_WALL_CLOCK_UNSYNCED = 1U << 0,
    MDP_HEALTH_FLAG_STORAGE_UNAVAILABLE = 1U << 1,
    MDP_HEALTH_FLAG_STORAGE_DEGRADED = 1U << 2,
    MDP_HEALTH_FLAG_NO_SENSORS = 1U << 3,
    MDP_HEALTH_FLAG_STREAM_DROPS = 1U << 4,
    MDP_HEALTH_FLAG_SECURITY_DEGRADED = 1U << 5,
    MDP_HEALTH_FLAG_SAFETY_DEGRADED = 1U << 6,
    MDP_HEALTH_FLAG_POST_FAILED = 1U << 7
};

enum mdp_post_result {
    MDP_POST_NOT_RUN = 0,
    MDP_POST_PASS,
    MDP_POST_FAIL
};

struct mdp_health_snapshot {
    uint64_t monotonic_uptime_ms;
    size_t registered_sensors;
    uint32_t dropped_stream_frames;
    enum mdp_storage_state storage_state;
    bool wall_clock_valid;
    uint32_t flags;
    enum mdp_post_result post_result;
    bool security_ready;
    bool safety_ready;
};

/* Returns a point-in-time diagnostic snapshot; it does not alter device state. */
int mdp_health_snapshot_get(struct mdp_health_snapshot *snapshot);
int mdp_health_set_security_ready(bool ready);
int mdp_health_set_safety_ready(bool ready);
int mdp_health_run_post(void);
enum mdp_post_result mdp_health_post_result(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_HEALTH_H_ */
