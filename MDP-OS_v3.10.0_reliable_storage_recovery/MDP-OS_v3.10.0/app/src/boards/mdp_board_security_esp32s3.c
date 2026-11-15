#include <stdbool.h>

#include "mdp/mdp_board_security.h"

/*
 * ESP32-S3 board security evidence hooks (SEC-001, SEC-004, SEC-018).
 *
 * ADR-0002: never invent true from Kconfig alone. Lab evidence must be set
 * explicitly after physical verification; until then all queries stay false.
 */

static bool g_lab_secure_boot;
static bool g_lab_flash_enc;
static bool g_lab_debug_locked;
static bool g_lab_signed_update;
static bool g_lab_rollback;
static bool g_lab_rng;
static bool g_lab_cred_store;
static bool g_lab_overrides_set;

void mdp_board_security_esp32s3_set_lab_evidence(bool secure_boot,
                                                 bool flash_encryption,
                                                 bool debug_locked,
                                                 bool signed_update,
                                                 bool rollback,
                                                 bool trusted_rng,
                                                 bool credential_store)
{
    g_lab_secure_boot = secure_boot;
    g_lab_flash_enc = flash_encryption;
    g_lab_debug_locked = debug_locked;
    g_lab_signed_update = signed_update;
    g_lab_rollback = rollback;
    g_lab_rng = trusted_rng;
    g_lab_cred_store = credential_store;
    g_lab_overrides_set = true;
}

static bool esp32s3_secure_boot(void)
{
    return g_lab_overrides_set && g_lab_secure_boot;
}

static bool esp32s3_flash_enc(void)
{
    return g_lab_overrides_set && g_lab_flash_enc;
}

static bool esp32s3_cred_store(void)
{
    return g_lab_overrides_set && g_lab_cred_store;
}

static bool esp32s3_rng(void)
{
    return g_lab_overrides_set && g_lab_rng;
}

static bool esp32s3_debug_locked(void)
{
    return g_lab_overrides_set && g_lab_debug_locked;
}

static bool esp32s3_signed_update(void)
{
    return g_lab_overrides_set && g_lab_signed_update;
}

static bool esp32s3_rollback(void)
{
    return g_lab_overrides_set && g_lab_rollback;
}

int mdp_board_security_esp32s3_install_hooks(void)
{
    const struct mdp_board_security_hooks hooks = {
        .secure_boot_active = esp32s3_secure_boot,
        .flash_encryption_active = esp32s3_flash_enc,
        .secure_credential_store_ready = esp32s3_cred_store,
        .trusted_rng_ready = esp32s3_rng,
        .debug_interface_locked = esp32s3_debug_locked,
        .signed_update_enforced = esp32s3_signed_update,
        .rollback_protection_enforced = esp32s3_rollback,
    };
    return mdp_board_security_set_hooks(&hooks);
}
