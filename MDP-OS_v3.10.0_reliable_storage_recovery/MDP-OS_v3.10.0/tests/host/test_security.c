#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "mdp/mdp_security.h"

int main(void)
{
    struct mdp_security_evidence evidence = {0};
    struct mdp_security_report report;

    assert(mdp_security_assess(NULL, false, &report) == -EINVAL);
    assert(mdp_security_assess(&evidence, false, NULL) == -EINVAL);

    assert(mdp_security_assess(&evidence, false, &report) == -EAGAIN);
    assert(report.state == MDP_SECURITY_STATE_DEGRADED);
    assert(report.missing_flags != MDP_SECURITY_FLAG_NONE);
    assert(!report.production_policy);

    assert(mdp_security_assess(&evidence, true, &report) == -EACCES);
    assert(report.state == MDP_SECURITY_STATE_BLOCKED);
    assert(report.production_policy);

    evidence.secure_boot_active = true;
    evidence.flash_encryption_active = true;
    evidence.secure_credential_store_ready = true;
    evidence.device_identity_provisioned = true;
    evidence.trusted_rng_ready = true;
    evidence.debug_interface_locked = true;
    evidence.signed_update_enforced = true;
    evidence.rollback_protection_enforced = true;

    assert(mdp_security_assess(&evidence, true, &report) == 0);
    assert(report.state == MDP_SECURITY_STATE_READY);
    assert(report.missing_flags == MDP_SECURITY_FLAG_NONE);

    puts("security_assessment: PASS");
    return 0;
}
