#include <errno.h>
#include <string.h>

#include "mdp/mdp_config.h"
#include "mdp/mdp_product_register.h"
#include "mdp/mdp_work_role.h"
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
#include "mdp/mdp_product_runtime.h"
#include "mdp/mdp_setup.h"
#endif

static const struct mdp_product_register_entry k_register[] = {
#include "mdp_product_register.inc"
};

size_t mdp_product_register_count(void)
{
    return sizeof(k_register) / sizeof(k_register[0]);
}

const struct mdp_product_register_entry *mdp_product_register_at(size_t index)
{
    if (index >= mdp_product_register_count()) {
        return NULL;
    }
    return &k_register[index];
}

int mdp_product_register_find(const char *product_id,
                              const struct mdp_product_register_entry **out)
{
    if (product_id == NULL || product_id[0] == '\0') {
        return -EINVAL;
    }
    for (size_t i = 0U; i < mdp_product_register_count(); ++i) {
        if (strcmp(k_register[i].product_id, product_id) == 0) {
            if (out != NULL) {
                *out = &k_register[i];
            }
            return 0;
        }
    }
    return -ENOENT;
}

int mdp_ui_configure_product(const char *product_id)
{
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
    return mdp_product_activate(product_id, mdp_setup_active());
#else
    const struct mdp_product_register_entry *entry = NULL;
    struct mdp_runtime_config cfg;
    struct mdp_runtime_config applied;
    int rc;

    rc = mdp_product_register_find(product_id, &entry);
    if (rc != 0) {
        return rc;
    }

    rc = mdp_config_get(&cfg);
    if (rc == 0) {
        memset(cfg.selected_product_id, 0, sizeof(cfg.selected_product_id));
        strncpy(cfg.selected_product_id, entry->product_id,
                sizeof(cfg.selected_product_id) - 1U);
        cfg.work_role = (uint32_t)entry->use_class;
        rc = mdp_config_update(&cfg, &applied);
        if (rc != 0) {
            return rc;
        }
    } else { return rc; }

    rc = mdp_work_role_set(entry->use_class);
    if (rc == 0) rc = mdp_work_role_apply();
    if (rc != 0) {
        (void)mdp_config_rollback();
        if (mdp_config_get(&cfg) == 0) {
            (void)mdp_work_role_set((enum mdp_intended_use_class)cfg.work_role);
            (void)mdp_work_role_apply();
        }
    }
    return rc;
#endif
}
