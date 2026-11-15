#ifndef MDP_BOARD_SECURITY_H_
#define MDP_BOARD_SECURITY_H_

#include <stdbool.h>

#include "mdp/mdp_security.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Board/boot hooks supply security evidence. Defaults return false.
 * Never invent true from Kconfig alone (ADR-0002).
 */
struct mdp_board_security_hooks {
    bool (*secure_boot_active)(void);
    bool (*flash_encryption_active)(void);
    bool (*secure_credential_store_ready)(void);
    bool (*trusted_rng_ready)(void);
    bool (*debug_interface_locked)(void);
    bool (*signed_update_enforced)(void);
    bool (*rollback_protection_enforced)(void);
};

int mdp_board_security_set_hooks(const struct mdp_board_security_hooks *hooks);
int mdp_board_security_register_provider(void);
int mdp_board_security_collect(struct mdp_security_evidence *out);

/* ESP32-S3 reference: install conservative hooks; lab evidence set separately. */
int mdp_board_security_esp32s3_install_hooks(void);
void mdp_board_security_esp32s3_set_lab_evidence(bool secure_boot,
                                                 bool flash_encryption,
                                                 bool debug_locked,
                                                 bool signed_update,
                                                 bool rollback,
                                                 bool trusted_rng,
                                                 bool credential_store);

#ifdef __cplusplus
}
#endif

#endif /* MDP_BOARD_SECURITY_H_ */
