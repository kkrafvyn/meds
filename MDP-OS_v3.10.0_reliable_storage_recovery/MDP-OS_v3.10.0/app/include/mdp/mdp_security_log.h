#ifndef MDP_SECURITY_LOG_H_
#define MDP_SECURITY_LOG_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_SECURITY_LOG_CAPACITY 32U

enum mdp_security_log_code {
    MDP_SEC_LOG_ASSESS_READY = 1,
    MDP_SEC_LOG_ASSESS_DEGRADED,
    MDP_SEC_LOG_ASSESS_BLOCKED,
    MDP_SEC_LOG_IDENTITY_PROVISIONED,
    MDP_SEC_LOG_IDENTITY_REJECTED,
    MDP_SEC_LOG_CREDENTIAL_FAILURE,
    MDP_SEC_LOG_PRODUCTION_GATE_BLOCKED,
    MDP_SEC_LOG_DEBUG_POLICY_MISMATCH,
    MDP_SEC_LOG_OTA_STATE,
    MDP_SEC_LOG_ROLLBACK_REFUSED,
    MDP_SEC_LOG_KEY_ROTATED,
    MDP_SEC_LOG_KEY_REVOKED,
    MDP_SEC_LOG_KEY_FAILURE,
    MDP_SEC_LOG_MANIFEST_REJECTED
};

struct mdp_security_log_entry {
    enum mdp_security_log_code code;
    uint64_t uptime_ms;
    int32_t detail;
};

void mdp_security_log_reset(void);
int mdp_security_log_record(enum mdp_security_log_code code, int32_t detail);
size_t mdp_security_log_count(void);
int mdp_security_log_get(size_t index, struct mdp_security_log_entry *out);
int mdp_security_log_export(struct mdp_security_log_entry *out,
                            size_t capacity,
                            size_t *written);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SECURITY_LOG_H_ */
