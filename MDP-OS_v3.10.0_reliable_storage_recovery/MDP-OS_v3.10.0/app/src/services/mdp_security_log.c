#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_security_log.h"

static struct mdp_security_log_entry log_ring[MDP_SECURITY_LOG_CAPACITY];
static size_t log_count;
static size_t log_next;
static bool log_wrapped;

void mdp_security_log_reset(void)
{
    memset(log_ring, 0, sizeof(log_ring));
    log_count = 0U;
    log_next = 0U;
    log_wrapped = false;
}

int mdp_security_log_record(enum mdp_security_log_code code, int32_t detail)
{
    struct mdp_security_log_entry *slot;

    if (code == 0) {
        return -EINVAL;
    }

    slot = &log_ring[log_next];
    slot->code = code;
    slot->uptime_ms = (uint64_t)k_uptime_get();
    slot->detail = detail;

    log_next = (log_next + 1U) % MDP_SECURITY_LOG_CAPACITY;
    if (log_wrapped) {
        /* capacity already saturated */
    } else if (log_count < MDP_SECURITY_LOG_CAPACITY) {
        log_count++;
    }
    if (log_next == 0U && log_count == MDP_SECURITY_LOG_CAPACITY) {
        log_wrapped = true;
    }
    return 0;
}

size_t mdp_security_log_count(void)
{
    return log_count;
}

int mdp_security_log_get(size_t index, struct mdp_security_log_entry *out)
{
    size_t start;

    if (out == NULL || index >= log_count) {
        return -EINVAL;
    }

    if (log_wrapped) {
        start = log_next;
    } else {
        start = 0U;
    }
    *out = log_ring[(start + index) % MDP_SECURITY_LOG_CAPACITY];
    return 0;
}

int mdp_security_log_export(struct mdp_security_log_entry *out,
                            size_t capacity,
                            size_t *written)
{
    size_t n;

    if (out == NULL || written == NULL) {
        return -EINVAL;
    }

    n = log_count;
    if (n > capacity) {
        n = capacity;
    }
    for (size_t i = 0U; i < n; ++i) {
        if (mdp_security_log_get(i, &out[i]) != 0) {
            return -EIO;
        }
    }
    *written = n;
    return 0;
}
