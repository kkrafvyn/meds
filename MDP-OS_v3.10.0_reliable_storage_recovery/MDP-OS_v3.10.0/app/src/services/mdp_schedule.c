#include <errno.h>
#include <string.h>

#include "mdp/mdp_schedule.h"

static struct mdp_schedule_entry entries[2];
static bool set_flags[2];

int mdp_schedule_reset(void)
{
    memset(entries, 0, sizeof(entries));
    memset(set_flags, 0, sizeof(set_flags));
    return 0;
}

int mdp_schedule_set(enum mdp_schedule_kind kind, uint32_t interval_days,
                     uint32_t last_completed_epoch_day)
{
    if (kind > MDP_SCHEDULE_CALIBRATION || interval_days == 0U) {
        return -EINVAL;
    }
    entries[kind].kind = kind;
    entries[kind].interval_days = interval_days;
    entries[kind].last_completed_epoch_day = last_completed_epoch_day;
    entries[kind].overdue = false;
    set_flags[kind] = true;
    return 0;
}

int mdp_schedule_evaluate(uint32_t today_epoch_day, struct mdp_schedule_entry *out,
                          uint32_t max_out, uint32_t *written)
{
    uint32_t n = 0U;

    if (out == NULL || written == NULL || max_out == 0U) {
        return -EINVAL;
    }
    for (uint32_t i = 0U; i < 2U && n < max_out; ++i) {
        if (!set_flags[i]) {
            continue;
        }
        entries[i].overdue =
            (today_epoch_day >=
             entries[i].last_completed_epoch_day + entries[i].interval_days);
        out[n++] = entries[i];
    }
    *written = n;
    return 0;
}

bool mdp_schedule_any_overdue(uint32_t today_epoch_day)
{
    struct mdp_schedule_entry tmp[2];
    uint32_t written = 0U;

    if (mdp_schedule_evaluate(today_epoch_day, tmp, 2U, &written) != 0) {
        return false;
    }
    for (uint32_t i = 0U; i < written; ++i) {
        if (tmp[i].overdue) {
            return true;
        }
    }
    return false;
}
