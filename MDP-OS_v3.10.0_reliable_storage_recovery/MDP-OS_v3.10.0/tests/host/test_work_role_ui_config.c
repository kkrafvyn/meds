#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_appfw.h"
#include "mdp/mdp_config.h"
#include "mdp/mdp_ui.h"
#include "mdp/mdp_work_role.h"

static struct mdp_runtime_config persisted;
static bool persisted_present;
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
    persisted = *cfg;
    persisted_present = true;
    return 0;
}

static const struct mdp_config_backend_ops ops = { .load = test_load, .save_atomic = test_save };
static const struct mdp_config_backend be = { .ops = &ops, .context = NULL };

/* Host stub — avoid linking full LVGL UI. */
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

static void test_describe_and_apply(void)
{
    struct mdp_work_role_selection sel;
    enum mdp_intended_use_class role;

    mdp_work_role_reset();
    mdp_appfw_reset_for_test();
    assert(mdp_work_role_describe(MDP_USE_CLASS_PATIENT_MONITOR, &sel) == 0);
    assert(sel.layout == MDP_UI_LAYOUT_PATIENT_MONITOR);
    assert(sel.primary_module == MDP_APPFW_PATIENT_MONITOR);
    assert(!sel.requires_adr0007);

    assert(mdp_work_role_describe(MDP_USE_CLASS_SURGICAL_INFUSION, &sel) == 0);
    assert(sel.requires_adr0007);

    assert(mdp_work_role_set(MDP_USE_CLASS_PATIENT_MONITOR) == 0);
    assert(mdp_work_role_apply() == 0);
    assert(last_layout == MDP_UI_LAYOUT_PATIENT_MONITOR);
    assert(mdp_appfw_count() == 1U);
    assert(mdp_work_role_get(&role) == 0);
    assert(role == MDP_USE_CLASS_PATIENT_MONITOR);
    assert(mdp_work_role_is_configured());
}

static void test_ui_configure_persists(void)
{
    struct mdp_runtime_config cfg;

    memset(&persisted, 0, sizeof(persisted));
    persisted_present = false;
    mdp_work_role_reset();
    mdp_appfw_reset_for_test();
    last_layout = MDP_UI_LAYOUT_ENGINEERING;

    assert(mdp_config_register_backend(&be) == 0 ||
           mdp_config_register_backend(&be) == -EBUSY);
    assert(mdp_config_init() == 0);

    assert(mdp_ui_configure_work_role(MDP_USE_CLASS_HOME_WEARABLE) == 0);
    assert(last_layout == MDP_UI_LAYOUT_WEARABLE);
    assert(mdp_config_get(&cfg) == 0);
    assert(cfg.work_role == (uint32_t)MDP_USE_CLASS_HOME_WEARABLE);
    assert(cfg.schema_version == MDP_CONFIG_SCHEMA_VERSION);
    assert(mdp_work_role_is_configured());
}

static void test_role_switch_clears_previous_appfw(void)
{
    mdp_work_role_reset();
    mdp_appfw_reset_for_test();

    assert(mdp_work_role_set(MDP_USE_CLASS_PATIENT_MONITOR) == 0);
    assert(mdp_work_role_apply() == 0);
    assert(mdp_appfw_count() == 1U);

    assert(mdp_work_role_set(MDP_USE_CLASS_DIAGNOSTIC_LAB) == 0);
    assert(mdp_work_role_apply() == 0);
    assert(mdp_appfw_count() == 1U);

    assert(mdp_work_role_set(MDP_USE_CLASS_ENGINEERING) == 0);
    assert(mdp_work_role_apply() == 0);
    assert(mdp_appfw_count() == 0U);
}

int main(void)
{
    test_describe_and_apply();
    test_ui_configure_persists();
    test_role_switch_clears_previous_appfw();
    puts("work_role_ui_config: PASS");
    return 0;
}
