#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_alarm.h"

struct alarm_entry {
    bool used;
    struct mdp_alarm_definition definition;
    struct mdp_alarm_status status;
};

static struct alarm_entry alarms[CONFIG_MDP_ALARM_MAX];
static size_t alarm_count;
static bool initialized;
static const struct mdp_alarm_output_ops *output_ops;
static void *output_context;
static int last_output_error;
static struct k_mutex alarm_lock;

static struct alarm_entry *find_alarm(uint32_t id)
{
    for (size_t i = 0U; i < CONFIG_MDP_ALARM_MAX; ++i) {
        if (alarms[i].used && alarms[i].definition.id == id) {
            return &alarms[i];
        }
    }
    return NULL;
}

static int apply_outputs_locked(void)
{
    bool visual_active = false;
    bool audible_active = false;
    enum mdp_alarm_priority highest = MDP_ALARM_PRIORITY_INFO;
    int rc = 0;

    for (size_t i = 0U; i < CONFIG_MDP_ALARM_MAX; ++i) {
        const struct alarm_entry *entry = &alarms[i];
        if (!entry->used || !entry->status.active) {
            continue;
        }
        visual_active = true;
        if (entry->status.priority > highest) {
            highest = entry->status.priority;
        }
        if (!entry->status.silenced &&
            (!entry->definition.audible_until_acknowledged ||
             !entry->status.acknowledged)) {
            audible_active = true;
        }
    }

    if (output_ops == NULL) {
        last_output_error = -ENODEV;
        return last_output_error;
    }
    if (output_ops->set_visual != NULL) {
        int output_rc = output_ops->set_visual(output_context, visual_active, highest);
        if (output_rc != 0) rc = output_rc;
    } else {
        rc = -ENODEV;
    }
    if (output_ops->set_audible != NULL) {
        int output_rc = output_ops->set_audible(output_context, audible_active);
        if (output_rc != 0 && rc == 0) rc = output_rc;
    } else if (rc == 0) {
        rc = -ENODEV;
    }
    last_output_error = rc;
    return rc;
}

int mdp_alarm_init(const struct mdp_alarm_output_ops *outputs, void *context)
{
    k_mutex_init(&alarm_lock);
    k_mutex_lock(&alarm_lock, K_FOREVER);
    memset(alarms, 0, sizeof(alarms));
    alarm_count = 0U;
    output_ops = outputs;
    output_context = context;
    last_output_error = 0;
    initialized = true;
    k_mutex_unlock(&alarm_lock);
    return 0;
}

int mdp_alarm_register(const struct mdp_alarm_definition *definition)
{
    if (!initialized) return -EACCES;
    if (definition == NULL || definition->id == 0U || definition->name == NULL ||
        definition->name[0] == '\0' ||
        definition->priority > MDP_ALARM_PRIORITY_CRITICAL ||
        (definition->silence_allowed && definition->max_silence_ms == 0U) ||
        (!definition->silence_allowed && definition->max_silence_ms != 0U)) {
        return -EINVAL;
    }

    k_mutex_lock(&alarm_lock, K_FOREVER);
    if (find_alarm(definition->id) != NULL) {
        k_mutex_unlock(&alarm_lock);
        return -EALREADY;
    }
    for (size_t i = 0U; i < CONFIG_MDP_ALARM_MAX; ++i) {
        if (!alarms[i].used) {
            alarms[i].used = true;
            alarms[i].definition = *definition;
            alarms[i].status.id = definition->id;
            alarms[i].status.priority = definition->priority;
            alarm_count++;
            k_mutex_unlock(&alarm_lock);
            return 0;
        }
    }
    k_mutex_unlock(&alarm_lock);
    return -ENOSPC;
}

int mdp_alarm_set_condition(uint32_t id, bool active, int32_t source_value,
                            uint64_t now_ms)
{
    struct alarm_entry *entry;
    int rc;

    if (!initialized) return -EACCES;
    k_mutex_lock(&alarm_lock, K_FOREVER);
    entry = find_alarm(id);
    if (entry == NULL) {
        k_mutex_unlock(&alarm_lock);
        return -ENOENT;
    }

    const bool was_condition_active = entry->status.condition_active;
    entry->status.condition_active = active;
    entry->status.source_value = source_value;
    entry->status.changed_at_ms = now_ms;

    if (active) {
        if (!was_condition_active && !entry->status.active) {
            entry->status.raised_at_ms = now_ms;
            entry->status.acknowledged = false;
            entry->status.silenced = false;
            entry->status.silence_until_ms = 0U;
        }
        entry->status.active = true;
    } else if (!entry->definition.latch_until_manual_clear) {
        entry->status.active = false;
        entry->status.acknowledged = false;
        entry->status.silenced = false;
        entry->status.silence_until_ms = 0U;
    }

    rc = apply_outputs_locked();
    k_mutex_unlock(&alarm_lock);
    return rc;
}

int mdp_alarm_acknowledge(uint32_t id, uint64_t now_ms)
{
    struct alarm_entry *entry;
    int rc;

    if (!initialized) return -EACCES;
    k_mutex_lock(&alarm_lock, K_FOREVER);
    entry = find_alarm(id);
    if (entry == NULL) {
        k_mutex_unlock(&alarm_lock);
        return -ENOENT;
    }
    if (!entry->status.active) {
        k_mutex_unlock(&alarm_lock);
        return -EALREADY;
    }
    entry->status.acknowledged = true;
    entry->status.changed_at_ms = now_ms;
    rc = apply_outputs_locked();
    k_mutex_unlock(&alarm_lock);
    return rc;
}

int mdp_alarm_silence(uint32_t id, uint32_t duration_ms, uint64_t now_ms)
{
    struct alarm_entry *entry;
    int rc;

    if (!initialized) return -EACCES;
    if (duration_ms == 0U) return -EINVAL;

    k_mutex_lock(&alarm_lock, K_FOREVER);
    entry = find_alarm(id);
    if (entry == NULL) {
        k_mutex_unlock(&alarm_lock);
        return -ENOENT;
    }
    if (!entry->status.active) {
        k_mutex_unlock(&alarm_lock);
        return -EALREADY;
    }
    if (!entry->definition.silence_allowed || duration_ms > entry->definition.max_silence_ms) {
        k_mutex_unlock(&alarm_lock);
        return -EPERM;
    }
    if (now_ms > UINT64_MAX - duration_ms) {
        k_mutex_unlock(&alarm_lock);
        return -EOVERFLOW;
    }

    entry->status.silenced = true;
    entry->status.silence_until_ms = now_ms + duration_ms;
    entry->status.changed_at_ms = now_ms;
    rc = apply_outputs_locked();
    k_mutex_unlock(&alarm_lock);
    return rc;
}

int mdp_alarm_clear(uint32_t id, uint64_t now_ms)
{
    struct alarm_entry *entry;
    int rc;

    if (!initialized) return -EACCES;
    k_mutex_lock(&alarm_lock, K_FOREVER);
    entry = find_alarm(id);
    if (entry == NULL) {
        k_mutex_unlock(&alarm_lock);
        return -ENOENT;
    }
    if (entry->status.condition_active) {
        k_mutex_unlock(&alarm_lock);
        return -EBUSY;
    }
    entry->status.active = false;
    entry->status.acknowledged = false;
    entry->status.silenced = false;
    entry->status.silence_until_ms = 0U;
    entry->status.changed_at_ms = now_ms;
    rc = apply_outputs_locked();
    k_mutex_unlock(&alarm_lock);
    return rc;
}

int mdp_alarm_poll(uint64_t now_ms)
{
    int rc;
    if (!initialized) return -EACCES;

    k_mutex_lock(&alarm_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_ALARM_MAX; ++i) {
        struct alarm_entry *entry = &alarms[i];
        if (entry->used && entry->status.active && entry->status.silenced &&
            now_ms >= entry->status.silence_until_ms) {
            entry->status.silenced = false;
            entry->status.silence_until_ms = 0U;
            entry->status.changed_at_ms = now_ms;
        }
    }
    rc = apply_outputs_locked();
    k_mutex_unlock(&alarm_lock);
    return rc;
}

int mdp_alarm_get_status(uint32_t id, struct mdp_alarm_status *status)
{
    struct alarm_entry *entry;
    if (!initialized) return -EACCES;
    if (status == NULL) return -EINVAL;

    k_mutex_lock(&alarm_lock, K_FOREVER);
    entry = find_alarm(id);
    if (entry == NULL) {
        k_mutex_unlock(&alarm_lock);
        return -ENOENT;
    }
    *status = entry->status;
    k_mutex_unlock(&alarm_lock);
    return 0;
}

size_t mdp_alarm_count(void)
{
    return alarm_count;
}

bool mdp_alarm_outputs_ready(void)
{
    return initialized && output_ops != NULL && output_ops->set_visual != NULL &&
           output_ops->set_audible != NULL;
}

int mdp_alarm_output_error_get(void)
{
    if (!initialized) return -EACCES;
    k_mutex_lock(&alarm_lock, K_FOREVER);
    const int rc = last_output_error;
    k_mutex_unlock(&alarm_lock);
    return rc;
}
