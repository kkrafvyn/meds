#ifndef MDP_KEY_LIFECYCLE_H_
#define MDP_KEY_LIFECYCLE_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_KEY_REGISTRY_MAX 8U

enum mdp_key_purpose {
    MDP_KEY_PURPOSE_NONE = 0,
    MDP_KEY_PURPOSE_CREDENTIAL_SEAL,
    MDP_KEY_PURPOSE_OTA_TRANSPORT,
    MDP_KEY_PURPOSE_DEVICE_IDENTITY,
    MDP_KEY_PURPOSE_MODEL_INTEGRITY
};

enum mdp_key_state {
    MDP_KEY_STATE_ACTIVE = 0,
    MDP_KEY_STATE_ROTATING,
    MDP_KEY_STATE_REVOKED,
    MDP_KEY_STATE_DESTROYED
};

struct mdp_key_record {
    uint32_t key_id;
    enum mdp_key_purpose purpose;
    uint32_t generation;
    enum mdp_key_state state;
    uint32_t expiry_uptime_ms; /* 0 = none */
};

int mdp_key_lifecycle_reset(void);
int mdp_key_lifecycle_register(uint32_t key_id, enum mdp_key_purpose purpose, uint32_t generation);
int mdp_key_lifecycle_begin_rotation(uint32_t old_key_id, uint32_t new_key_id, uint32_t new_generation);
int mdp_key_lifecycle_complete_rotation(uint32_t old_key_id);
int mdp_key_lifecycle_revoke(uint32_t key_id);
int mdp_key_lifecycle_destroy(uint32_t key_id);
int mdp_key_lifecycle_get(uint32_t key_id, struct mdp_key_record *out);
bool mdp_key_lifecycle_is_usable(uint32_t key_id);
size_t mdp_key_lifecycle_count(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_KEY_LIFECYCLE_H_ */
