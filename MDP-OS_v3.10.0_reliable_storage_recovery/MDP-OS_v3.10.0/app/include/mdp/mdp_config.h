#ifndef MDP_CONFIG_H_
#define MDP_CONFIG_H_

#include <stdint.h>

#include "mdp/mdp_device_identity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_CONFIG_SCHEMA_VERSION 4U

enum mdp_config_recovery_state {
    MDP_CONFIG_RECOVERY_DEFAULTS = 0,
    MDP_CONFIG_RECOVERY_LOADED,
    MDP_CONFIG_RECOVERY_MIGRATED,
    MDP_CONFIG_RECOVERY_DEFAULTS_RESTORED
};

struct mdp_config_status {
    enum mdp_config_recovery_state recovery_state;
    int recovery_error;
    uint32_t active_revision;
};

struct mdp_runtime_config;

/* Backend save() must be power-loss atomic: on failure, the previously committed
 * record must remain recoverable. Backends must validate integrity on load. */
struct mdp_config_backend_ops {
    int (*load)(void *context, struct mdp_runtime_config *config);
    int (*save_atomic)(void *context, const struct mdp_runtime_config *config);
};

struct mdp_config_backend {
    const struct mdp_config_backend_ops *ops;
    void *context;
};

struct mdp_runtime_config {
    uint32_t schema_version;
    uint32_t revision;
    uint32_t diagnostics_period_ms;
    uint32_t storage_flush_period_ms;
    /* UI-selected device kind of work (mdp_intended_use_class). */
    uint32_t work_role;
    /* UI-selected catalogue Product ID from Medical IoT Master Product Register. */
    char selected_product_id[MDP_DEVICE_PRODUCT_ID_MAX];
};

int mdp_config_register_backend(const struct mdp_config_backend *backend);
int mdp_config_init(void);
int mdp_config_rollback(void);
int mdp_config_get(struct mdp_runtime_config *config);
int mdp_config_get_status(struct mdp_config_status *status);
int mdp_config_update(const struct mdp_runtime_config *candidate,
                      struct mdp_runtime_config *applied);

#ifdef __cplusplus
}
#endif

#endif /* MDP_CONFIG_H_ */
