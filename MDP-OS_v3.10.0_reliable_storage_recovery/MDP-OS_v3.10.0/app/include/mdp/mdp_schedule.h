#ifndef MDP_SCHEDULE_H_
#define MDP_SCHEDULE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S08 DEVMGMT-007/008 — maintenance and calibration schedule hooks. */

enum mdp_schedule_kind {
    MDP_SCHEDULE_MAINTENANCE = 0,
    MDP_SCHEDULE_CALIBRATION
};

struct mdp_schedule_entry {
    enum mdp_schedule_kind kind;
    uint32_t interval_days;
    uint32_t last_completed_epoch_day;
    bool overdue;
};

int mdp_schedule_reset(void);
int mdp_schedule_set(enum mdp_schedule_kind kind, uint32_t interval_days,
                     uint32_t last_completed_epoch_day);
int mdp_schedule_evaluate(uint32_t today_epoch_day, struct mdp_schedule_entry *out,
                          uint32_t max_out, uint32_t *written);
bool mdp_schedule_any_overdue(uint32_t today_epoch_day);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SCHEDULE_H_ */
