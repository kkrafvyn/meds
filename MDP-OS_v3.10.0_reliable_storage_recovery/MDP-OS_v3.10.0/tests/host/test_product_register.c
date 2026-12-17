#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_appfw.h"
#include "mdp/mdp_config.h"
#include "mdp/mdp_product_register.h"
#include "mdp/mdp_ui.h"
#include "mdp/mdp_work_role.h"

static struct mdp_runtime_config persisted;
static bool persisted_present;
static bool fail_save;
static enum mdp_ui_product_layout last_layout = MDP_UI_LAYOUT_ENGINEERING;

static int test_load(void *ctx, struct mdp_runtime_config *cfg)
{
    (void)ctx;
    if (!persisted_present) {
        return -ENOENT;
    }
    *cfg = persisted;
    return 0;
}

static int test_save(void *ctx, const struct mdp_runtime_config *cfg)
{
    (void)ctx;
    if (fail_save) return -EIO;
    persisted = *cfg;
    persisted_present = true;
    return 0;
}

static const struct mdp_config_backend_ops ops = { .load = test_load, .save_atomic = test_save };
static const struct mdp_config_backend be = { .ops = &ops, .context = NULL };

int mdp_ui_set_product_layout(enum mdp_ui_product_layout layout)
{
    if (layout < 0 || layout >= MDP_UI_LAYOUT_COUNT) {
        return -EINVAL;
    }
    last_layout = layout;
    return 0;
}

int mdp_ui_product_layout_get(enum mdp_ui_product_layout *layout)
{
    if (layout == NULL) {
        return -EINVAL;
    }
    *layout = last_layout;
    return 0;
}

static void test_catalogue_lookup(void)
{
    const struct mdp_product_register_entry *entry = NULL;

    assert(mdp_product_register_count() == 78U);
    assert(mdp_product_register_find("MDP-P01", &entry) == 0);
    assert(strcmp(entry->product_id, "MDP-P01") == 0);
    assert(entry->use_class == MDP_USE_CLASS_PATIENT_MONITOR);
    assert(!entry->requires_adr0007);

    assert(mdp_product_register_find("MDP-T01", &entry) == 0);
    assert(entry->use_class == MDP_USE_CLASS_SURGICAL_INFUSION);
    assert(entry->requires_adr0007);

    assert(mdp_product_register_find("MDP-I01", &entry) == 0);
    assert(entry->use_class == MDP_USE_CLASS_HOSPITAL_INFRA);
    assert(!entry->requires_adr0007);

    assert(mdp_product_register_find("MDP-NOPE", &entry) == -ENOENT);
    assert(mdp_product_register_at(78U) == NULL);
}

static void test_ui_configure_product(void)
{
    struct mdp_runtime_config cfg;
    enum mdp_intended_use_class role;

    memset(&persisted, 0, sizeof(persisted));
    persisted_present = false;
    mdp_work_role_reset();
    mdp_appfw_reset_for_test();
    last_layout = MDP_UI_LAYOUT_ENGINEERING;

    assert(mdp_config_register_backend(&be) == 0 ||
           mdp_config_register_backend(&be) == -EBUSY);
    assert(mdp_config_init() == 0);

    assert(mdp_ui_configure_product("MDP-P01") == 0);
    assert(last_layout == MDP_UI_LAYOUT_PATIENT_MONITOR);
    assert(mdp_work_role_get(&role) == 0);
    assert(role == MDP_USE_CLASS_PATIENT_MONITOR);
    assert(mdp_config_get(&cfg) == 0);
    assert(strcmp(cfg.selected_product_id, "MDP-P01") == 0);
    assert(cfg.work_role == (uint32_t)MDP_USE_CLASS_PATIENT_MONITOR);
    assert(cfg.schema_version == MDP_CONFIG_SCHEMA_VERSION);

    fail_save = true;
    assert(mdp_ui_configure_product("MDP-E02") == -EIO);
    assert(mdp_work_role_get(&role) == 0);
    assert(role == MDP_USE_CLASS_PATIENT_MONITOR);
    assert(mdp_config_get(&cfg) == 0);
    assert(strcmp(cfg.selected_product_id, "MDP-P01") == 0);
    fail_save = false;
    assert(mdp_ui_configure_product("MDP-E02") == 0);
    assert(mdp_config_get(&cfg) == 0);
    assert(strcmp(cfg.selected_product_id, "MDP-E02") == 0);
    assert(cfg.work_role == (uint32_t)MDP_USE_CLASS_EMERGENCY_RESPIRATORY);
}

int main(void)
{
    test_catalogue_lookup();
    test_ui_configure_product();
    puts("product_register: PASS");
    return 0;
}
