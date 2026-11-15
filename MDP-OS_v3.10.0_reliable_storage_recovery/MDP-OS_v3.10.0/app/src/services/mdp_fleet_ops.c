#include <errno.h>
#include <string.h>

#include "mdp/mdp_fleet_ops.h"

#ifndef MDP_FLEET_LOG_CAP
#define MDP_FLEET_LOG_CAP 8U
#endif

static struct mdp_usage_stats usage;
static bool decommissioned;
static char log_lines[MDP_FLEET_LOG_CAP][64];
static uint32_t log_count;

int mdp_fleet_ops_reset(void)
{
    memset(&usage, 0, sizeof(usage));
    decommissioned = false;
    log_count = 0U;
    return 0;
}

int mdp_fleet_ops_note_power_cycle(void)
{
    if (decommissioned) {
        return -EACCES;
    }
    usage.power_cycles++;
    return 0;
}

int mdp_fleet_ops_note_operating_hour(void)
{
    if (decommissioned) {
        return -EACCES;
    }
    usage.operating_hours++;
    return 0;
}

int mdp_fleet_ops_note_alarm(void)
{
    if (decommissioned) {
        return -EACCES;
    }
    usage.alarm_events++;
    return 0;
}

int mdp_fleet_ops_get_usage(struct mdp_usage_stats *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = usage;
    return 0;
}

int mdp_fleet_ops_set_decommissioned(bool yes)
{
    decommissioned = yes;
    return 0;
}

bool mdp_fleet_ops_is_decommissioned(void)
{
    return decommissioned;
}

int mdp_fleet_ops_remote_log_enqueue(const char *line)
{
    if (decommissioned) {
        return -EACCES;
    }
    if (line == NULL) {
        return -EINVAL;
    }
    if (log_count >= MDP_FLEET_LOG_CAP) {
        return -ENOSPC;
    }
    (void)strncpy(log_lines[log_count], line, sizeof(log_lines[0]) - 1U);
    log_lines[log_count][sizeof(log_lines[0]) - 1U] = '\0';
    log_count++;
    return 0;
}

uint32_t mdp_fleet_ops_remote_log_pending(void)
{
    return log_count;
}
