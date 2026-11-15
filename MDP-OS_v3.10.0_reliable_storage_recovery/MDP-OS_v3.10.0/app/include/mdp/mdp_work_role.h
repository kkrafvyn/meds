#ifndef MDP_WORK_ROLE_H_
#define MDP_WORK_ROLE_H_

#include <stdbool.h>
#include <stdint.h>

#include "mdp/mdp_appfw.h"
#include "mdp/mdp_profile.h"
#include "mdp/mdp_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Device "kind of work" is selected at UI configuration time and persisted.
 * Compile-time MDP_PROFILE remains a capability/build ceiling, not the runtime role.
 */

struct mdp_work_role_selection {
    enum mdp_intended_use_class use_class;
    enum mdp_ui_product_layout layout;
    enum mdp_appfw_module_id primary_module;
    const char *requirement_id;
    const char *label;
    bool requires_adr0007;
};

int mdp_work_role_reset(void);
int mdp_work_role_describe(enum mdp_intended_use_class use_class,
                           struct mdp_work_role_selection *out);
int mdp_work_role_get(enum mdp_intended_use_class *out);
int mdp_work_role_set(enum mdp_intended_use_class use_class);
int mdp_work_role_apply(void); /* applies layout + registers primary APPFW module */
bool mdp_work_role_is_configured(void);
const char *mdp_work_role_label(enum mdp_intended_use_class use_class);

/* UI configuration entry: persist + apply. */
int mdp_ui_configure_work_role(enum mdp_intended_use_class use_class);

#ifdef __cplusplus
}
#endif

#endif /* MDP_WORK_ROLE_H_ */
