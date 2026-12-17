
#include <stdio.h>
#include <errno.h>
#include "mdp/mdp_config.h"
#include "mdp/mdp_product_register.h"
#include "mdp/mdp_work_role.h"
#include "mdp/mdp_ui.h"
static int fail_save;
static int load(void*c,struct mdp_runtime_config*v){(void)c;(void)v;return -ENOENT;}
static int save(void*c,const struct mdp_runtime_config*v){(void)c;(void)v;return fail_save ? -EIO : 0;}
int mdp_ui_set_product_layout(enum mdp_ui_product_layout l){(void)l;return 0;}
int main(void){
 const struct mdp_config_backend_ops ops={.load=load,.save_atomic=save};
 const struct mdp_config_backend be={.ops=&ops};
 mdp_config_register_backend(&be);mdp_config_init();mdp_ui_configure_product("MDP-P01");
 fail_save=1;int rc=mdp_ui_configure_product("MDP-E02");
 enum mdp_intended_use_class role;mdp_work_role_get(&role);struct mdp_runtime_config cfg;mdp_config_get(&cfg);
 printf("failed_commit: rc=%d runtime_role=%d config_role=%u saved_product=%s (expected consistent previous product)\n",rc,role,cfg.work_role,cfg.selected_product_id);
 return 0;
}
