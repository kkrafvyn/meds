#include <errno.h>

#include "mdp/mdp_profile.h"
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
#include "mdp/mdp_product_runtime.h"
#endif
#ifdef MDP_BUILD_PRODUCT_ID
#include "mdp/mdp_product_register.h"
#endif

extern const struct mdp_device_profile mdp_active_profile;

const struct mdp_device_profile *mdp_profile_get(void)
{
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
    const struct mdp_device_profile *runtime = mdp_product_selected_profile();
    if (runtime != NULL) return runtime;
#endif
#ifdef MDP_BUILD_PRODUCT_ID
    static struct mdp_device_profile selected;
    static bool initialized;
    if (!initialized) {
        const struct mdp_product_register_entry *entry = NULL;
        selected = mdp_active_profile;
        if (mdp_product_register_find(MDP_BUILD_PRODUCT_ID, &entry) == 0) {
            selected.product_id = entry->product_id;
            selected.product_name = entry->product_name;
            selected.intended_use_class = entry->use_class;
            selected.profile_version = "0.1.0-family-baseline";
            /* The selected identity does not qualify a family's evidence for
             * this product. Require a separate product integration package. */
            selected.evidence_pack_id = NULL;
            selected.regulatory_notes = "Family baseline only; product hardware and behavior unverified";
        }
        initialized = true;
    }
    return &selected;
#else
    return &mdp_active_profile;
#endif
}

int mdp_profile_production_gate(const struct mdp_device_profile *profile,
                                bool security_ready,
                                bool safety_ready)
{
    if (profile == NULL) {
        return -EINVAL;
    }
    if (profile->intended_use_class == MDP_USE_CLASS_ENGINEERING) {
        return 0;
    }
    if (!security_ready || !safety_ready) {
        return -EACCES;
    }
    if (profile->evidence_pack_id == NULL || profile->evidence_pack_id[0] == '\0') {
        return -ENOENT;
    }
    return 0;
}

extern const struct mdp_sensor_requirement *mdp_profile_build_sensor_requirements(size_t *count);
const struct mdp_sensor_requirement *mdp_profile_sensor_requirements(size_t *count)
{
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
    if (mdp_product_selected_manifest() != NULL) return mdp_product_selected_requirements(count);
#endif
    return mdp_profile_build_sensor_requirements(count);
}
