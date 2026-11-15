#ifndef MDP_PRODUCT_REGISTER_H_
#define MDP_PRODUCT_REGISTER_H_

#include <stdbool.h>
#include <stddef.h>

#include "mdp/mdp_device_identity.h"
#include "mdp/mdp_profile.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Medical IoT Master Product Register (v1) catalogue.
 * Source: Medical_IoT_Master_Product_Register_v1.xlsx
 * Regenerated via scripts/import_product_register.py
 */

struct mdp_product_register_entry {
    const char *product_id;
    const char *product_name;
    enum mdp_intended_use_class use_class;
    bool requires_adr0007;
};

size_t mdp_product_register_count(void);
const struct mdp_product_register_entry *mdp_product_register_at(size_t index);
int mdp_product_register_find(const char *product_id,
                              const struct mdp_product_register_entry **out);

/* UI: select catalogue product → configure work role + persist product_id. */
int mdp_ui_configure_product(const char *product_id);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PRODUCT_REGISTER_H_ */
