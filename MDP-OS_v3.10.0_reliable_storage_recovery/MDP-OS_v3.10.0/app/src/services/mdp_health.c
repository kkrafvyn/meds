#include <errno.h>
#include <string.h>

#include "mdp/mdp_health.h"
#include "mdp/mdp_sensor.h"
#include "mdp/mdp_stream.h"
#include "mdp/mdp_time.h"
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
#include "mdp/mdp_product_runtime.h"
#endif

static bool security_ready;
static bool safety_ready;
static enum mdp_post_result post_result = MDP_POST_NOT_RUN;

int mdp_health_set_security_ready(bool ready)
{
    security_ready = ready;
    return 0;
}

int mdp_health_set_safety_ready(bool ready)
{
    safety_ready = ready;
    return 0;
}

enum mdp_post_result mdp_health_post_result(void)
{
    return post_result;
}

int mdp_health_run_post(void)
{
    struct mdp_health_snapshot snap;
    int rc = mdp_health_snapshot_get(&snap);

    if (rc != 0) {
        post_result = MDP_POST_FAIL;
        return rc;
    }
    if ((snap.flags & (MDP_HEALTH_FLAG_STORAGE_UNAVAILABLE | MDP_HEALTH_FLAG_POST_FAILED)) != 0U) {
        post_result = MDP_POST_FAIL;
        return -EIO;
    }
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
    if (mdp_product_selected_manifest() != NULL && !mdp_product_engineering_ready()) {
        post_result = MDP_POST_FAIL;
        return -EACCES;
    }
#endif
    post_result = MDP_POST_PASS;
    return 0;
}

int mdp_health_snapshot_get(struct mdp_health_snapshot *snapshot)
{
    struct mdp_time_status time_status;
    int rc;

    if (snapshot == NULL) {
        return -EINVAL;
    }

    memset(snapshot, 0, sizeof(*snapshot));

    rc = mdp_time_get_status(&time_status);
    if (rc != 0) {
        return rc;
    }

    snapshot->monotonic_uptime_ms = mdp_time_monotonic_ms();
    snapshot->registered_sensors = mdp_sensor_count();
    snapshot->dropped_stream_frames = mdp_stream_dropped_frames();
    snapshot->storage_state = mdp_storage_get_state();
    snapshot->wall_clock_valid = time_status.wall_clock_valid;
    snapshot->post_result = post_result;
    snapshot->security_ready = security_ready;
    snapshot->safety_ready = safety_ready;

    if (!snapshot->wall_clock_valid) {
        snapshot->flags |= MDP_HEALTH_FLAG_WALL_CLOCK_UNSYNCED;
    }
    if (snapshot->storage_state == MDP_STORAGE_STATE_UNAVAILABLE ||
        snapshot->storage_state == MDP_STORAGE_STATE_UNINITIALIZED) {
        snapshot->flags |= MDP_HEALTH_FLAG_STORAGE_UNAVAILABLE;
    } else if (snapshot->storage_state == MDP_STORAGE_STATE_DEGRADED) {
        snapshot->flags |= MDP_HEALTH_FLAG_STORAGE_DEGRADED;
    }
    if (snapshot->registered_sensors == 0U) {
        snapshot->flags |= MDP_HEALTH_FLAG_NO_SENSORS;
    }
    if (snapshot->dropped_stream_frames > 0U) {
        snapshot->flags |= MDP_HEALTH_FLAG_STREAM_DROPS;
    }
    if (!security_ready) {
        snapshot->flags |= MDP_HEALTH_FLAG_SECURITY_DEGRADED;
    }
    if (!safety_ready) {
        snapshot->flags |= MDP_HEALTH_FLAG_SAFETY_DEGRADED;
    }
    if (post_result == MDP_POST_FAIL) {
        snapshot->flags |= MDP_HEALTH_FLAG_POST_FAILED;
    }

    return 0;
}
