#ifndef MDP_SECURITY_H_
#define MDP_SECURITY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_security_flag {
    MDP_SECURITY_FLAG_NONE = 0U,
    MDP_SECURITY_FLAG_SECURE_BOOT_MISSING = 1U << 0,
    MDP_SECURITY_FLAG_FLASH_ENCRYPTION_MISSING = 1U << 1,
    MDP_SECURITY_FLAG_SECURE_CREDENTIAL_STORE_MISSING = 1U << 2,
    MDP_SECURITY_FLAG_DEVICE_IDENTITY_MISSING = 1U << 3,
    MDP_SECURITY_FLAG_TRUSTED_RNG_MISSING = 1U << 4,
    MDP_SECURITY_FLAG_DEBUG_LOCK_MISSING = 1U << 5,
    MDP_SECURITY_FLAG_SIGNED_UPDATE_MISSING = 1U << 6,
    MDP_SECURITY_FLAG_ROLLBACK_PROTECTION_MISSING = 1U << 7
};

enum mdp_security_state {
    MDP_SECURITY_STATE_UNKNOWN = 0,
    MDP_SECURITY_STATE_READY,
    MDP_SECURITY_STATE_DEGRADED,
    MDP_SECURITY_STATE_BLOCKED
};

enum mdp_mfg_mode {
    MDP_MFG_MODE_DEVELOPMENT = 0,
    MDP_MFG_MODE_FACTORY_TEST,
    MDP_MFG_MODE_PRODUCTION
};

/* Evidence must come from the actual board/boot chain. Never infer it from config. */
struct mdp_security_evidence {
    bool secure_boot_active;
    bool flash_encryption_active;
    bool secure_credential_store_ready;
    bool device_identity_provisioned;
    bool trusted_rng_ready;
    bool debug_interface_locked;
    bool signed_update_enforced;
    bool rollback_protection_enforced;
};

struct mdp_security_report {
    enum mdp_security_state state;
    uint32_t missing_flags;
    bool production_policy;
    enum mdp_mfg_mode mfg_mode;
};

typedef int (*mdp_security_evidence_provider_t)(void *context,
                                                struct mdp_security_evidence *out);

int mdp_security_register_evidence_provider(mdp_security_evidence_provider_t provider,
                                            void *context);
int mdp_security_collect_evidence(struct mdp_security_evidence *out);

/* Production policy fails closed if any mandatory control is not evidenced.
 * Development policy reports DEGRADED; it does not claim device security. */
int mdp_security_assess(const struct mdp_security_evidence *evidence,
                        bool production_policy,
                        struct mdp_security_report *report);

/* Manufacturing mode overlay. PRODUCTION requires debug lock + full evidence.
 * FACTORY_TEST may leave debug unlocked but records a policy event.
 * DEVELOPMENT remains DEGRADED when evidence is incomplete. */
int mdp_security_apply_policy(enum mdp_mfg_mode mode,
                              const struct mdp_security_evidence *evidence,
                              struct mdp_security_report *report);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SECURITY_H_ */
