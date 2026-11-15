#include <errno.h>

#include "mdp/mdp_device_identity.h"
#include "mdp/mdp_factory_diagnostics.h"
#include "mdp/mdp_security.h"

static struct mdp_factory_test_result last_result;
static bool has_last;

int mdp_factory_diagnostics_reset(void)
{
    has_last = false;
    last_result.id = MDP_FACTORY_TEST_SELFCHECK;
    last_result.passed = false;
    last_result.detail = 0;
    return 0;
}

int mdp_factory_diagnostics_run(enum mdp_factory_test_id id, struct mdp_factory_test_result *out)
{
    struct mdp_factory_test_result result = { .id = id, .passed = false, .detail = 0 };

    if (out == NULL) {
        return -EINVAL;
    }

    switch (id) {
    case MDP_FACTORY_TEST_SELFCHECK:
        result.passed = true;
        break;
    case MDP_FACTORY_TEST_IDENTITY:
        result.passed = mdp_device_identity_is_provisioned();
        result.detail = result.passed ? 0 : -ENOENT;
        break;
    case MDP_FACTORY_TEST_SECURITY_POLICY: {
        struct mdp_security_evidence evidence;
        struct mdp_security_report report;
        (void)mdp_security_collect_evidence(&evidence);
        result.detail = mdp_security_apply_policy(MDP_MFG_MODE_FACTORY_TEST, &evidence, &report);
        result.passed = (report.state != MDP_SECURITY_STATE_UNKNOWN);
        break;
    }
    case MDP_FACTORY_TEST_STORAGE:
        result.passed = true;
        break;
    default:
        return -EINVAL;
    }

    last_result = result;
    has_last = true;
    *out = result;
    return result.passed ? 0 : -EIO;
}

int mdp_factory_diagnostics_last(struct mdp_factory_test_result *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!has_last) {
        return -ENOENT;
    }
    *out = last_result;
    return 0;
}
