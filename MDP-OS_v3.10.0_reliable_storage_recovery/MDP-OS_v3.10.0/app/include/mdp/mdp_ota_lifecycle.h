#ifndef MDP_OTA_LIFECYCLE_H_
#define MDP_OTA_LIFECYCLE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_ota_state {
    MDP_OTA_STATE_IDLE = 0,
    MDP_OTA_STATE_DOWNLOAD_PENDING,
    MDP_OTA_STATE_STAGED,
    MDP_OTA_STATE_TEST_BOOT,
    MDP_OTA_STATE_CONFIRMED,
    MDP_OTA_STATE_REVERTING,
    MDP_OTA_STATE_RECOVERY,
    MDP_OTA_STATE_FAILED
};

struct mdp_ota_checkpoint {
    enum mdp_ota_state state;
    uint32_t security_counter;
    uint32_t image_version;
    uint32_t crc32;
};

struct mdp_ota_checkpoint_ops {
    int (*load)(void *context, struct mdp_ota_checkpoint *out);
    int (*store)(void *context, const struct mdp_ota_checkpoint *checkpoint);
};

struct mdp_ota_checkpoint_provider {
    const struct mdp_ota_checkpoint_ops *ops;
    void *context;
};

typedef int (*mdp_ota_health_gate_t)(void *context);

int mdp_ota_lifecycle_reset(void);
int mdp_ota_lifecycle_register_checkpoint_provider(const struct mdp_ota_checkpoint_provider *provider);
int mdp_ota_lifecycle_set_health_gate(mdp_ota_health_gate_t gate, void *context);
int mdp_ota_lifecycle_reconcile(void);
int mdp_ota_lifecycle_mark_download_pending(uint32_t image_version, uint32_t security_counter);
int mdp_ota_lifecycle_mark_staged(void);
int mdp_ota_lifecycle_mark_test_boot(void);
int mdp_ota_lifecycle_confirm(void);
int mdp_ota_lifecycle_request_revert(void);
int mdp_ota_lifecycle_enter_recovery(int detail);
enum mdp_ota_state mdp_ota_lifecycle_get_state(void);
int mdp_ota_lifecycle_get_checkpoint(struct mdp_ota_checkpoint *out);
uint32_t mdp_ota_checkpoint_crc32(const struct mdp_ota_checkpoint *checkpoint);

/* Anti-rollback: refuse proposed_counter < stored minimum. */
int mdp_ota_anti_rollback_set_minimum(uint32_t minimum_counter);
int mdp_ota_anti_rollback_check(uint32_t proposed_counter);

#ifdef __cplusplus
}
#endif

#endif /* MDP_OTA_LIFECYCLE_H_ */
