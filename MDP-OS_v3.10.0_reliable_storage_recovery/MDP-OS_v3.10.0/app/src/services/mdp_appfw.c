#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_appfw.h"

#ifndef MDP_APPFW_MAX_MODULES
#define MDP_APPFW_MAX_MODULES 16U
#endif

static const struct mdp_appfw_module *mods[MDP_APPFW_MAX_MODULES];
static size_t count;

int mdp_appfw_register(const struct mdp_appfw_module *module)
{
    if (module == NULL || module->id == MDP_APPFW_NONE || module->requirement_id == NULL) {
        return -EINVAL;
    }
    for (size_t i = 0U; i < count; ++i) {
        if (mods[i]->id == module->id) {
            return -EALREADY;
        }
    }
    if (count >= MDP_APPFW_MAX_MODULES) {
        return -ENOMEM;
    }
    mods[count++] = module;
    return 0;
}

int mdp_appfw_unregister(enum mdp_appfw_module_id id)
{
    size_t i;

    if (id == MDP_APPFW_NONE) {
        return -EINVAL;
    }
    for (i = 0U; i < count; ++i) {
        if (mods[i]->id == id) {
            for (size_t j = i; j + 1U < count; ++j) {
                mods[j] = mods[j + 1U];
            }
            mods[count - 1U] = NULL;
            count--;
            return 0;
        }
    }
    return -ENOENT;
}

int mdp_appfw_init_all(void)
{
    int first_err = 0;

    for (size_t i = 0U; i < count; ++i) {
        if (mods[i]->init != NULL) {
            const int rc = mods[i]->init();
            if (rc != 0 && first_err == 0) {
                first_err = rc;
            }
        }
    }
    return first_err;
}

size_t mdp_appfw_count(void)
{
    return count;
}

void mdp_appfw_reset_for_test(void)
{
    count = 0U;
}
