#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_time.h"

static struct k_mutex time_lock;
static bool time_initialized;
static bool wall_clock_valid;
static enum mdp_time_source wall_clock_source;
static uint64_t monotonic_at_sync_ms;
static uint64_t epoch_at_sync_ms;

int mdp_time_init(void)
{
    k_mutex_init(&time_lock);
    k_mutex_lock(&time_lock, K_FOREVER);
    time_initialized = true;
    wall_clock_valid = false;
    wall_clock_source = MDP_TIME_SOURCE_NONE;
    monotonic_at_sync_ms = 0U;
    epoch_at_sync_ms = 0U;
    k_mutex_unlock(&time_lock);
    return 0;
}

uint64_t mdp_time_monotonic_ms(void)
{
    int64_t uptime_ms = k_uptime_get();

    return (uptime_ms < 0) ? 0U : (uint64_t)uptime_ms;
}

int mdp_time_set_wall_clock(uint64_t epoch_ms, enum mdp_time_source source)
{
    if (epoch_ms == 0U ||
        (source != MDP_TIME_SOURCE_RTC && source != MDP_TIME_SOURCE_NETWORK)) {
        return -EINVAL;
    }
    if (!time_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&time_lock, K_FOREVER);
    monotonic_at_sync_ms = mdp_time_monotonic_ms();
    epoch_at_sync_ms = epoch_ms;
    wall_clock_source = source;
    wall_clock_valid = true;
    k_mutex_unlock(&time_lock);
    return 0;
}

int mdp_time_get_wall_clock(uint64_t *epoch_ms, enum mdp_time_source *source)
{
    uint64_t monotonic_now;

    if (epoch_ms == NULL) {
        return -EINVAL;
    }
    if (!time_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&time_lock, K_FOREVER);
    if (!wall_clock_valid) {
        k_mutex_unlock(&time_lock);
        return -ENODATA;
    }

    monotonic_now = mdp_time_monotonic_ms();
    if (monotonic_now < monotonic_at_sync_ms) {
        k_mutex_unlock(&time_lock);
        return -ERANGE;
    }

    const uint64_t elapsed_ms = monotonic_now - monotonic_at_sync_ms;
    if (epoch_at_sync_ms > UINT64_MAX - elapsed_ms) {
        k_mutex_unlock(&time_lock);
        return -EOVERFLOW;
    }
    *epoch_ms = epoch_at_sync_ms + elapsed_ms;
    if (source != NULL) {
        *source = wall_clock_source;
    }
    k_mutex_unlock(&time_lock);
    return 0;
}

int mdp_time_get_status(struct mdp_time_status *status)
{
    if (status == NULL) {
        return -EINVAL;
    }
    if (!time_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&time_lock, K_FOREVER);
    status->wall_clock_valid = wall_clock_valid;
    status->source = wall_clock_source;
    status->monotonic_at_sync_ms = monotonic_at_sync_ms;
    status->epoch_at_sync_ms = epoch_at_sync_ms;
    k_mutex_unlock(&time_lock);
    return 0;
}
