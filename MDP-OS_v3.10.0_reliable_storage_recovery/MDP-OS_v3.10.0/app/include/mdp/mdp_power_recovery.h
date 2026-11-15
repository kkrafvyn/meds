#ifndef MDP_POWER_RECOVERY_H_
#define MDP_POWER_RECOVERY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_power_recovery_flag {
    MDP_POWER_RECOVERY_NONE = 0U,
    MDP_POWER_RECOVERY_STORAGE_OK = 1U << 0,
    MDP_POWER_RECOVERY_CONFIG_OK = 1U << 1,
    MDP_POWER_RECOVERY_OTA_OK = 1U << 2,
    MDP_POWER_RECOVERY_IDENTITY_OK = 1U << 3
};

struct mdp_power_recovery_report {
    uint32_t flags;
    bool complete;
    int last_error;
};

int mdp_power_recovery_reset(void);
int mdp_power_recovery_mark(enum mdp_power_recovery_flag flag, int result);
int mdp_power_recovery_get(struct mdp_power_recovery_report *out);
bool mdp_power_recovery_is_complete(uint32_t required_mask);

#ifdef __cplusplus
}
#endif

#endif /* MDP_POWER_RECOVERY_H_ */
