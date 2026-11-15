#include <errno.h>
#include <string.h>

#include "mdp/mdp_power_recovery.h"

static struct mdp_power_recovery_report report;

int mdp_power_recovery_reset(void)
{
    memset(&report, 0, sizeof(report));
    return 0;
}

int mdp_power_recovery_mark(enum mdp_power_recovery_flag flag, int result)
{
    if (flag == MDP_POWER_RECOVERY_NONE) {
        return -EINVAL;
    }
    if (result != 0) {
        report.last_error = result;
        report.complete = false;
        return result;
    }
    report.flags |= (uint32_t)flag;
    return 0;
}

int mdp_power_recovery_get(struct mdp_power_recovery_report *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = report;
    return 0;
}

bool mdp_power_recovery_is_complete(uint32_t required_mask)
{
    report.complete = (report.flags & required_mask) == required_mask;
    return report.complete;
}
