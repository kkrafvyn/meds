#ifndef MDP_SAFETY_H_
#define MDP_SAFETY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_SAFETY_MAX_TASKS
#define CONFIG_MDP_SAFETY_MAX_TASKS 12U
#endif

struct mdp_safety_task_definition {
    uint32_t id;
    const char *name;
    uint32_t heartbeat_deadline_ms;
    bool required;
};

struct mdp_safety_task_status {
    uint32_t id;
    bool required;
    bool has_heartbeat;
    uint64_t last_heartbeat_ms;
    uint32_t heartbeat_deadline_ms;
    bool overdue;
};

struct mdp_safety_snapshot {
    size_t monitored_tasks;
    size_t overdue_tasks;
    bool all_required_healthy;
};

int mdp_safety_init(void);
int mdp_safety_register_task(const struct mdp_safety_task_definition *definition);
int mdp_safety_heartbeat(uint32_t task_id, uint64_t monotonic_now_ms);
int mdp_safety_check(uint64_t monotonic_now_ms, struct mdp_safety_snapshot *snapshot);
int mdp_safety_get_task_status(uint32_t task_id, struct mdp_safety_task_status *status);
/* Feeds the bound watchdog only when all required software heartbeats are healthy. */
int mdp_safety_check_and_feed_watchdog(uint64_t monotonic_now_ms);

/* A successful check is only a software permission to feed an external WDT.
 * The board must still configure and service a real hardware watchdog. */

#ifdef __cplusplus
}
#endif

#endif /* MDP_SAFETY_H_ */
