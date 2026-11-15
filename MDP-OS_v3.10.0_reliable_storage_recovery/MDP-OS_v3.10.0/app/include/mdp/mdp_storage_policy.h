#ifndef MDP_STORAGE_POLICY_H_
#define MDP_STORAGE_POLICY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S09 STOR-006 / STOR-009 — wear telemetry + retention policy (host). */

struct mdp_storage_wear {
    uint32_t erase_cycles_est;
    uint32_t bytes_written;
};

struct mdp_storage_retention {
    uint32_t max_age_days;
    uint32_t max_records;
};

int mdp_storage_policy_reset(void);
int mdp_storage_policy_note_write(uint32_t bytes);
int mdp_storage_policy_note_erase(void);
int mdp_storage_policy_get_wear(struct mdp_storage_wear *out);
int mdp_storage_policy_set_retention(const struct mdp_storage_retention *pol);
int mdp_storage_policy_get_retention(struct mdp_storage_retention *out);
bool mdp_storage_policy_record_expired(uint32_t age_days, uint32_t record_index);

#ifdef __cplusplus
}
#endif

#endif /* MDP_STORAGE_POLICY_H_ */
