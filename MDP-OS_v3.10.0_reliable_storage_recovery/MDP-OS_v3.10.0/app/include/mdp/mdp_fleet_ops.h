#ifndef MDP_FLEET_OPS_H_
#define MDP_FLEET_OPS_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S08 DEVMGMT-011/016 + S13 DIAG-005 — usage, decommission, remote log hook. */

struct mdp_usage_stats {
    uint32_t power_cycles;
    uint32_t operating_hours;
    uint32_t alarm_events;
};

int mdp_fleet_ops_reset(void);
int mdp_fleet_ops_note_power_cycle(void);
int mdp_fleet_ops_note_operating_hour(void);
int mdp_fleet_ops_note_alarm(void);
int mdp_fleet_ops_get_usage(struct mdp_usage_stats *out);
int mdp_fleet_ops_set_decommissioned(bool yes);
bool mdp_fleet_ops_is_decommissioned(void);
int mdp_fleet_ops_remote_log_enqueue(const char *line);
uint32_t mdp_fleet_ops_remote_log_pending(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_FLEET_OPS_H_ */
