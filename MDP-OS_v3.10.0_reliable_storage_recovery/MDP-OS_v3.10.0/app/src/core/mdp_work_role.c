#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "mdp/mdp_config.h"
#include "mdp/mdp_work_role.h"

static enum mdp_intended_use_class active_role = MDP_USE_CLASS_ENGINEERING;
static bool configured;
static enum mdp_appfw_module_id registered_primary = MDP_APPFW_NONE;
static int primary_init(void)
{
    return 0;
}
static struct mdp_appfw_module primary_mod;

static const struct mdp_work_role_selection table[] = {
    { MDP_USE_CLASS_ENGINEERING, MDP_UI_LAYOUT_ENGINEERING, MDP_APPFW_NONE,
      "CORE-012", "Engineering / setup", false },
    { MDP_USE_CLASS_PATIENT_MONITOR, MDP_UI_LAYOUT_PATIENT_MONITOR, MDP_APPFW_PATIENT_MONITOR,
      "APPFW-001", "Patient monitoring", false },
    { MDP_USE_CLASS_DIAGNOSTIC_LAB, MDP_UI_LAYOUT_DIAGNOSTICS, MDP_APPFW_LAB,
      "APPFW-011", "Diagnostic laboratory", false },
    { MDP_USE_CLASS_MATERNAL_NEONATAL, MDP_UI_LAYOUT_NEONATAL, MDP_APPFW_MATERNAL,
      "APPFW-012", "Maternal / neonatal", false },
    { MDP_USE_CLASS_HOME_WEARABLE, MDP_UI_LAYOUT_WEARABLE, MDP_APPFW_PPG,
      "APPFW-003", "Home / wearable monitoring", false },
    { MDP_USE_CLASS_EMERGENCY_RESPIRATORY, MDP_UI_LAYOUT_PATIENT_MONITOR, MDP_APPFW_VENT,
      "APPFW-009", "Emergency / respiratory", true },
    { MDP_USE_CLASS_SURGICAL_INFUSION, MDP_UI_LAYOUT_INFUSION, MDP_APPFW_INFUSION,
      "APPFW-008", "Surgical / infusion", true },
    { MDP_USE_CLASS_REHAB_ASSISTIVE, MDP_UI_LAYOUT_ENGINEERING, MDP_APPFW_REHAB,
      "APPFW-014", "Rehab / assistive", false },
    { MDP_USE_CLASS_HOSPITAL_INFRA, MDP_UI_LAYOUT_ENGINEERING, MDP_APPFW_INFRA,
      "APPFW-015", "Hospital infrastructure", false },
};

int mdp_work_role_describe(enum mdp_intended_use_class use_class,
                           struct mdp_work_role_selection *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    for (size_t i = 0U; i < sizeof(table) / sizeof(table[0]); ++i) {
        if (table[i].use_class == use_class) {
            *out = table[i];
            return 0;
        }
    }
    return -ENOENT;
}

const char *mdp_work_role_label(enum mdp_intended_use_class use_class)
{
    struct mdp_work_role_selection sel;
    if (mdp_work_role_describe(use_class, &sel) != 0) {
        return "Unknown";
    }
    return sel.label;
}

static void clear_registered_primary(void)
{
    if (registered_primary != MDP_APPFW_NONE) {
        (void)mdp_appfw_unregister(registered_primary);
        registered_primary = MDP_APPFW_NONE;
    }
}

int mdp_work_role_reset(void)
{
    clear_registered_primary();
    active_role = MDP_USE_CLASS_ENGINEERING;
    configured = false;
    return 0;
}

int mdp_work_role_get(enum mdp_intended_use_class *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = active_role;
    return 0;
}

bool mdp_work_role_is_configured(void)
{
    return configured && active_role != MDP_USE_CLASS_ENGINEERING;
}

int mdp_work_role_set(enum mdp_intended_use_class use_class)
{
    struct mdp_work_role_selection sel;

    if (mdp_work_role_describe(use_class, &sel) != 0) {
        return -EINVAL;
    }
    if (active_role != use_class) {
        clear_registered_primary();
    }
    active_role = use_class;
    configured = true;
    return 0;
}

int mdp_work_role_apply(void)
{
    struct mdp_work_role_selection sel;
    int rc;

    if (mdp_work_role_describe(active_role, &sel) != 0) {
        return -EINVAL;
    }

    rc = mdp_ui_set_product_layout(sel.layout);
    if (rc != 0) return rc;

    if (sel.primary_module == MDP_APPFW_NONE) {
        clear_registered_primary();
        return 0;
    }

    if (registered_primary == sel.primary_module) {
        return 0;
    }

    clear_registered_primary();
    primary_mod.id = sel.primary_module;
    primary_mod.requirement_id = sel.requirement_id;
    primary_mod.evidence_pack_id = sel.label;
    primary_mod.init = primary_init;
    rc = mdp_appfw_register(&primary_mod);
    if (rc != 0) {
        return rc;
    }
    registered_primary = sel.primary_module;
    (void)mdp_appfw_init_all();
    return 0;
}

int mdp_ui_configure_work_role(enum mdp_intended_use_class use_class)
{
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
    (void)use_class;
    return -ENOTSUP; /* Use exact product contracts; broad family roles cannot activate a product. */
#else
    struct mdp_runtime_config cfg;
    struct mdp_runtime_config applied;
    int rc;

    rc = mdp_config_get(&cfg);
    if (rc == 0) {
        cfg.work_role = (uint32_t)use_class;
        memset(cfg.selected_product_id, 0, sizeof(cfg.selected_product_id));
        rc = mdp_config_update(&cfg, &applied);
        if (rc != 0) {
            return rc;
        }
    } else { return rc; }
    rc = mdp_work_role_set(use_class);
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
