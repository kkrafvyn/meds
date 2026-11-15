#include <errno.h>
#include <string.h>

#include "mdp/mdp_security.h"
#include "mdp/mdp_security_log.h"

static mdp_security_evidence_provider_t evidence_provider;
static void *evidence_provider_context;

int mdp_security_register_evidence_provider(mdp_security_evidence_provider_t provider,
                                            void *context)
{
    if (provider == NULL) {
        return -EINVAL;
    }
    if (evidence_provider != NULL) {
        return -EALREADY;
    }
    evidence_provider = provider;
    evidence_provider_context = context;
    return 0;
}

int mdp_security_collect_evidence(struct mdp_security_evidence *out)
{
    if (out == NULL) {
        return -EINVAL;
    }

    memset(out, 0, sizeof(*out));
    if (evidence_provider == NULL) {
        return 0;
    }
    return evidence_provider(evidence_provider_context, out);
}

int mdp_security_assess(const struct mdp_security_evidence *evidence,
                        bool production_policy,
                        struct mdp_security_report *report)
{
    uint32_t missing = MDP_SECURITY_FLAG_NONE;

    if (evidence == NULL || report == NULL) {
        return -EINVAL;
    }

    if (!evidence->secure_boot_active) {
        missing |= MDP_SECURITY_FLAG_SECURE_BOOT_MISSING;
    }
    if (!evidence->flash_encryption_active) {
        missing |= MDP_SECURITY_FLAG_FLASH_ENCRYPTION_MISSING;
    }
    if (!evidence->secure_credential_store_ready) {
        missing |= MDP_SECURITY_FLAG_SECURE_CREDENTIAL_STORE_MISSING;
    }
    if (!evidence->device_identity_provisioned) {
        missing |= MDP_SECURITY_FLAG_DEVICE_IDENTITY_MISSING;
    }
    if (!evidence->trusted_rng_ready) {
        missing |= MDP_SECURITY_FLAG_TRUSTED_RNG_MISSING;
    }
    if (!evidence->debug_interface_locked) {
        missing |= MDP_SECURITY_FLAG_DEBUG_LOCK_MISSING;
    }
    if (!evidence->signed_update_enforced) {
        missing |= MDP_SECURITY_FLAG_SIGNED_UPDATE_MISSING;
    }
    if (!evidence->rollback_protection_enforced) {
        missing |= MDP_SECURITY_FLAG_ROLLBACK_PROTECTION_MISSING;
    }

    report->missing_flags = missing;
    report->production_policy = production_policy;
    report->mfg_mode = production_policy ? MDP_MFG_MODE_PRODUCTION : MDP_MFG_MODE_DEVELOPMENT;

    if (missing == MDP_SECURITY_FLAG_NONE) {
        report->state = MDP_SECURITY_STATE_READY;
        (void)mdp_security_log_record(MDP_SEC_LOG_ASSESS_READY, 0);
        return 0;
    }

    if (production_policy) {
        report->state = MDP_SECURITY_STATE_BLOCKED;
        (void)mdp_security_log_record(MDP_SEC_LOG_ASSESS_BLOCKED, (int32_t)missing);
        (void)mdp_security_log_record(MDP_SEC_LOG_PRODUCTION_GATE_BLOCKED, (int32_t)missing);
        return -EACCES;
    }

    report->state = MDP_SECURITY_STATE_DEGRADED;
    (void)mdp_security_log_record(MDP_SEC_LOG_ASSESS_DEGRADED, (int32_t)missing);
    return -EAGAIN;
}

int mdp_security_apply_policy(enum mdp_mfg_mode mode,
                              const struct mdp_security_evidence *evidence,
                              struct mdp_security_report *report)
{
    int rc;

    if (evidence == NULL || report == NULL) {
        return -EINVAL;
    }

    if (mode == MDP_MFG_MODE_PRODUCTION) {
        rc = mdp_security_assess(evidence, true, report);
        report->mfg_mode = MDP_MFG_MODE_PRODUCTION;
        if (!evidence->debug_interface_locked && rc != 0) {
            (void)mdp_security_log_record(MDP_SEC_LOG_DEBUG_POLICY_MISMATCH, 1);
        }
        return rc;
    }

    if (mode == MDP_MFG_MODE_FACTORY_TEST) {
        rc = mdp_security_assess(evidence, false, report);
        report->mfg_mode = MDP_MFG_MODE_FACTORY_TEST;
        if (!evidence->debug_interface_locked) {
            (void)mdp_security_log_record(MDP_SEC_LOG_DEBUG_POLICY_MISMATCH, 0);
        }
        /* Factory may proceed degraded for bring-up; never claim READY without evidence. */
        return rc;
    }

    rc = mdp_security_assess(evidence, false, report);
    report->mfg_mode = MDP_MFG_MODE_DEVELOPMENT;
    return rc;
}
