#ifndef MDP_APPFW_H_
#define MDP_APPFW_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S14 APPFW-000 — module registration contract (docs-first stub).
 * Module presence does not confer clinical clearance (ADR-0001).
 */

enum mdp_appfw_module_id {
    MDP_APPFW_NONE = 0,
    MDP_APPFW_PATIENT_MONITOR,
    MDP_APPFW_ECG,
    MDP_APPFW_PPG,
    MDP_APPFW_NIBP,
    MDP_APPFW_RESP,
    MDP_APPFW_TEMP,
    MDP_APPFW_GLUC,
    MDP_APPFW_INFUSION,
    MDP_APPFW_VENT,
    MDP_APPFW_AED,
    MDP_APPFW_LAB,
    MDP_APPFW_MATERNAL,
    MDP_APPFW_NEONATAL,
    MDP_APPFW_REHAB,
    MDP_APPFW_INFRA,
    MDP_APPFW_ALARM_POLICY
};

struct mdp_appfw_module {
    enum mdp_appfw_module_id id;
    const char *requirement_id;
    const char *evidence_pack_id;
    int (*init)(void);
};

int mdp_appfw_register(const struct mdp_appfw_module *module);
int mdp_appfw_unregister(enum mdp_appfw_module_id id);
int mdp_appfw_init_all(void);
size_t mdp_appfw_count(void);
void mdp_appfw_reset_for_test(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_APPFW_H_ */
