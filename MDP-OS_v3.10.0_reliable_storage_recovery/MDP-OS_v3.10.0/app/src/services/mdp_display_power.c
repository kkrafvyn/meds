#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_display.h"
#include "mdp/mdp_display_power.h"

LOG_MODULE_REGISTER(mdp_display_power, LOG_LEVEL_INF);

#if defined(CONFIG_MDP_DISPLAY_POWER) && defined(CONFIG_MDP_DISPLAY)
#ifndef CONFIG_MDP_DISPLAY_MAX_INSTANCES
#define CONFIG_MDP_DISPLAY_MAX_INSTANCES 4
#endif

struct power_slot {
    bool used;
    bool alert_active;
    char id[MDP_DISPLAY_ID_MAX];
    struct mdp_display_power_policy policy;
    enum mdp_display_power_state state;
    int64_t last_activity_ms;
};

static struct power_slot slots[CONFIG_MDP_DISPLAY_MAX_INSTANCES];
K_MUTEX_DEFINE(power_lock);
static struct k_work_delayable power_work;
static bool work_initialized;

static int find_slot_locked(const char *id)
{
    for (size_t i = 0; i < ARRAY_SIZE(slots); ++i) {
        if (slots[i].used && strcmp(slots[i].id, id) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static void power_worker(struct k_work *work)
{
    ARG_UNUSED(work);
    struct power_slot snapshot[CONFIG_MDP_DISPLAY_MAX_INSTANCES];
    k_mutex_lock(&power_lock, K_FOREVER);
    memcpy(snapshot, slots, sizeof(snapshot));
    k_mutex_unlock(&power_lock);

    const int64_t now = k_uptime_get();
    for (size_t i = 0; i < ARRAY_SIZE(snapshot); ++i) {
        const struct power_slot *slot = &snapshot[i];
        if (!slot->used || !slot->policy.enabled) {
            continue;
        }

        const int64_t idle_ms = (now > slot->last_activity_ms)
                                    ? now - slot->last_activity_ms : 0;
        enum mdp_display_power_state desired = MDP_DISPLAY_POWER_ACTIVE;
        if (slot->alert_active) {
            desired = MDP_DISPLAY_POWER_ACTIVE;
        } else if (slot->policy.sleep_after_ms != 0U &&
                   idle_ms >= slot->policy.sleep_after_ms) {
            desired = MDP_DISPLAY_POWER_SLEEP;
        } else if (slot->policy.dim_after_ms != 0U &&
                   idle_ms >= slot->policy.dim_after_ms) {
            desired = MDP_DISPLAY_POWER_DIMMED;
        }

        if (desired == slot->state) {
            continue;
        }
        if (desired == MDP_DISPLAY_POWER_SLEEP) {
            /* Panel/controller sleep is optional and board-specific. Blanking
             * remains the portable fallback. */
            (void)mdp_display_set_hardware_power_state_by_id(slot->id, true);
            (void)mdp_display_blanking_by_id(slot->id, true);
        } else if (desired == MDP_DISPLAY_POWER_DIMMED) {
            (void)mdp_display_set_hardware_power_state_by_id(slot->id, false);
            (void)mdp_display_blanking_by_id(slot->id, false);
            (void)mdp_display_set_brightness_by_id(slot->id,
                                                   slot->policy.dim_brightness);
        } else {
            (void)mdp_display_set_hardware_power_state_by_id(slot->id, false);
            (void)mdp_display_blanking_by_id(slot->id, false);
            (void)mdp_display_set_brightness_by_id(slot->id,
                                                   slot->policy.active_brightness);
        }

        k_mutex_lock(&power_lock, K_FOREVER);
        const int live_index = find_slot_locked(slot->id);
        if (live_index >= 0) {
            slots[live_index].state = desired;
        }
        k_mutex_unlock(&power_lock);
    }
    (void)k_work_reschedule(&power_work, K_SECONDS(1));
}

int mdp_display_power_init(void)
{
    if (!work_initialized) {
        k_work_init_delayable(&power_work, power_worker);
        work_initialized = true;
    }
    return k_work_reschedule(&power_work, K_SECONDS(1)) < 0 ? -EIO : 0;
}

int mdp_display_power_policy_set(const char *display_id,
                                 const struct mdp_display_power_policy *policy)
{
    if (display_id == NULL || policy == NULL || display_id[0] == '\0') {
        return -EINVAL;
    }
    if (policy->active_brightness > 100U || policy->dim_brightness > 100U ||
        (policy->dim_after_ms != 0U && policy->sleep_after_ms != 0U &&
         policy->sleep_after_ms < policy->dim_after_ms)) {
        return -EINVAL;
    }
    if (mdp_display_get_info_by_id(display_id, &(struct mdp_display_info){0}) != 0) {
        return -ENOENT;
    }

    k_mutex_lock(&power_lock, K_FOREVER);
    int index = find_slot_locked(display_id);
    if (index < 0) {
        for (size_t i = 0; i < ARRAY_SIZE(slots); ++i) {
            if (!slots[i].used) {
                index = (int)i;
                break;
            }
        }
    }
    if (index < 0) {
        k_mutex_unlock(&power_lock);
        return -ENOMEM;
    }
    slots[index].used = true;
    (void)snprintk(slots[index].id, sizeof(slots[index].id), "%s", display_id);
    slots[index].policy = *policy;
    slots[index].last_activity_ms = k_uptime_get();
    slots[index].state = MDP_DISPLAY_POWER_ACTIVE;
    k_mutex_unlock(&power_lock);

    /* Applying or disabling a policy always starts from a known visible state.
     * If a panel-specific wake hook is absent, the display driver still gets
     * the portable unblank request. */
    (void)mdp_display_set_hardware_power_state_by_id(display_id, false);
    (void)mdp_display_blanking_by_id(display_id, false);
    (void)mdp_display_set_brightness_by_id(display_id,
                                           policy->active_brightness);
    if (policy->enabled) {
        (void)mdp_display_power_init();
    }
    return 0;
}

int mdp_display_power_policy_get(const char *display_id,
                                 struct mdp_display_power_policy *policy)
{
    if (display_id == NULL || policy == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&power_lock, K_FOREVER);
    const int index = find_slot_locked(display_id);
    if (index < 0) {
        k_mutex_unlock(&power_lock);
        return -ENOENT;
    }
    *policy = slots[index].policy;
    k_mutex_unlock(&power_lock);
    return 0;
}

int mdp_display_power_activity(const char *display_id)
{
    if (display_id == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&power_lock, K_FOREVER);
    const int index = find_slot_locked(display_id);
    if (index < 0) {
        k_mutex_unlock(&power_lock);
        return -ENOENT;
    }
    const bool wake = slots[index].policy.wake_on_touch;
    const bool policy_enabled = slots[index].policy.enabled;
    const uint8_t active_brightness = slots[index].policy.active_brightness;
    slots[index].last_activity_ms = k_uptime_get();
    if (wake) {
        slots[index].state = MDP_DISPLAY_POWER_ACTIVE;
    }
    k_mutex_unlock(&power_lock);
    if (wake && policy_enabled) {
        (void)mdp_display_set_hardware_power_state_by_id(display_id, false);
        (void)mdp_display_blanking_by_id(display_id, false);
        (void)mdp_display_set_brightness_by_id(display_id, active_brightness);
    }
    return 0;
}

int mdp_display_power_alert_set(const char *display_id, bool active)
{
    if (display_id == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&power_lock, K_FOREVER);
    const int index = find_slot_locked(display_id);
    struct mdp_display_power_policy policy = {0};
    if (index >= 0) {
        slots[index].alert_active = active;
        if (active) {
            slots[index].last_activity_ms = k_uptime_get();
        }
        slots[index].state = MDP_DISPLAY_POWER_ACTIVE;
        policy = slots[index].policy;
    }
    k_mutex_unlock(&power_lock);
    if (active) {
        (void)mdp_display_set_hardware_power_state_by_id(display_id, false);
        (void)mdp_display_blanking_by_id(display_id, false);
        (void)mdp_display_set_brightness_by_id(display_id, 100U);
    } else if (index >= 0 && policy.enabled) {
        (void)mdp_display_set_brightness_by_id(display_id,
                                               policy.active_brightness);
    }
    /* Alarm visibility must still wake a display when no idle policy is configured. */
    return 0;
}

int mdp_display_power_state_get(const char *display_id,
                                enum mdp_display_power_state *state)
{
    if (display_id == NULL || state == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&power_lock, K_FOREVER);
    const int index = find_slot_locked(display_id);
    if (index < 0) {
        k_mutex_unlock(&power_lock);
        return -ENOENT;
    }
    *state = slots[index].state;
    k_mutex_unlock(&power_lock);
    return 0;
}
#else
int mdp_display_power_init(void) { return -ENOTSUP; }
int mdp_display_power_policy_set(const char *display_id, const struct mdp_display_power_policy *policy)
{ ARG_UNUSED(display_id); ARG_UNUSED(policy); return -ENOTSUP; }
int mdp_display_power_policy_get(const char *display_id, struct mdp_display_power_policy *policy)
{ ARG_UNUSED(display_id); ARG_UNUSED(policy); return -ENOTSUP; }
int mdp_display_power_activity(const char *display_id) { ARG_UNUSED(display_id); return -ENOTSUP; }
int mdp_display_power_alert_set(const char *display_id, bool active)
{ ARG_UNUSED(display_id); ARG_UNUSED(active); return -ENOTSUP; }
int mdp_display_power_state_get(const char *display_id, enum mdp_display_power_state *state)
{ ARG_UNUSED(display_id); ARG_UNUSED(state); return -ENOTSUP; }
#endif
