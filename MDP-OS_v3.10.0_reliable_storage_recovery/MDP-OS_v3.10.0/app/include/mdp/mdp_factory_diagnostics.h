#ifndef MDP_FACTORY_DIAGNOSTICS_H_
#define MDP_FACTORY_DIAGNOSTICS_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_factory_test_id {
    MDP_FACTORY_TEST_SELFCHECK = 1,
    MDP_FACTORY_TEST_STORAGE,
    MDP_FACTORY_TEST_IDENTITY,
    MDP_FACTORY_TEST_SECURITY_POLICY
};

struct mdp_factory_test_result {
    enum mdp_factory_test_id id;
    bool passed;
    int detail;
};

int mdp_factory_diagnostics_reset(void);
int mdp_factory_diagnostics_run(enum mdp_factory_test_id id, struct mdp_factory_test_result *out);
int mdp_factory_diagnostics_last(struct mdp_factory_test_result *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_FACTORY_DIAGNOSTICS_H_ */
