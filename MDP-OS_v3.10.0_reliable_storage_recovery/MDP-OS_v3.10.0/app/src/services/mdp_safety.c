#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_safety.h"
#include "mdp/mdp_watchdog_zephyr.h"

struct safety_entry {
    bool used;
    struct mdp_safety_task_definition definition;
    struct mdp_safety_task_status status;
};

static struct safety_entry tasks[CONFIG_MDP_SAFETY_MAX_TASKS];
static size_t task_count;
static bool initialized;
static struct k_mutex safety_lock;

static struct safety_entry *find_task(uint32_t id)
{
    for (size_t i = 0U; i < CONFIG_MDP_SAFETY_MAX_TASKS; ++i) {
        if (tasks[i].used && tasks[i].definition.id == id) return &tasks[i];
    }
    return NULL;
}

int mdp_safety_init(void)
{
    k_mutex_init(&safety_lock);
    k_mutex_lock(&safety_lock, K_FOREVER);
    memset(tasks, 0, sizeof(tasks));
    task_count = 0U;
    initialized = true;
    k_mutex_unlock(&safety_lock);
    return 0;
}

int mdp_safety_register_task(const struct mdp_safety_task_definition *definition)
{
    if (!initialized) return -EACCES;
    if (definition == NULL || definition->id == 0U || definition->name == NULL ||
        definition->name[0] == '\0' || definition->heartbeat_deadline_ms == 0U) {
        return -EINVAL;
    }
    k_mutex_lock(&safety_lock, K_FOREVER);
    if (find_task(definition->id) != NULL) {
        k_mutex_unlock(&safety_lock);
        return -EALREADY;
    }
    for (size_t i = 0U; i < CONFIG_MDP_SAFETY_MAX_TASKS; ++i) {
        if (!tasks[i].used) {
            tasks[i].used = true;
            tasks[i].definition = *definition;
            tasks[i].status.id = definition->id;
            tasks[i].status.required = definition->required;
            tasks[i].status.heartbeat_deadline_ms = definition->heartbeat_deadline_ms;
            task_count++;
            k_mutex_unlock(&safety_lock);
            return 0;
        }
    }
    k_mutex_unlock(&safety_lock);
    return -ENOSPC;
}

int mdp_safety_heartbeat(uint32_t task_id, uint64_t now_ms)
{
    struct safety_entry *entry;
    if (!initialized) return -EACCES;
    k_mutex_lock(&safety_lock, K_FOREVER);
    entry = find_task(task_id);
    if (entry == NULL) {
        k_mutex_unlock(&safety_lock);
        return -ENOENT;
    }
    entry->status.has_heartbeat = true;
    entry->status.last_heartbeat_ms = now_ms;
    entry->status.overdue = false;
    k_mutex_unlock(&safety_lock);
    return 0;
}

int mdp_safety_check(uint64_t now_ms, struct mdp_safety_snapshot *snapshot)
{
    if (!initialized) return -EACCES;
    if (snapshot == NULL) return -EINVAL;

    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->all_required_healthy = true;

    k_mutex_lock(&safety_lock, K_FOREVER);
    snapshot->monitored_tasks = task_count;
    if (task_count == 0U) snapshot->all_required_healthy = false;

    for (size_t i = 0U; i < CONFIG_MDP_SAFETY_MAX_TASKS; ++i) {
        struct safety_entry *entry = &tasks[i];
        if (!entry->used) continue;

        bool overdue = !entry->status.has_heartbeat;
        if (entry->status.has_heartbeat) {
            if (now_ms < entry->status.last_heartbeat_ms) {
                overdue = true;
            } else {
                const uint64_t elapsed = now_ms - entry->status.last_heartbeat_ms;
                overdue = elapsed > entry->definition.heartbeat_deadline_ms;
            }
        }
        entry->status.overdue = overdue;
        if (overdue) snapshot->overdue_tasks++;
        if (entry->definition.required && overdue) snapshot->all_required_healthy = false;
    }
    k_mutex_unlock(&safety_lock);
    return snapshot->all_required_healthy ? 0 : -ETIMEDOUT;
}

int mdp_safety_get_task_status(uint32_t task_id, struct mdp_safety_task_status *status)
{
    struct safety_entry *entry;
    if (!initialized) return -EACCES;
    if (status == NULL) return -EINVAL;
    k_mutex_lock(&safety_lock, K_FOREVER);
    entry = find_task(task_id);
    if (entry == NULL) {
        k_mutex_unlock(&safety_lock);
        return -ENOENT;
    }
    *status = entry->status;
    k_mutex_unlock(&safety_lock);
    return 0;
}


int mdp_safety_check_and_feed_watchdog(uint64_t monotonic_now_ms)
{
    struct mdp_safety_snapshot snapshot;
    int rc = mdp_safety_check(monotonic_now_ms, &snapshot);
    if (rc != 0 || !snapshot.all_required_healthy) return (rc != 0) ? rc : -ETIMEDOUT;
    if (!mdp_watchdog_zephyr_ready()) return -ENODEV;
    return mdp_watchdog_zephyr_feed();
}
