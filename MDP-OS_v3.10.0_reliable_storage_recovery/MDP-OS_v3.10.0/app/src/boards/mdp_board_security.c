#include <errno.h>
#include <string.h>

#include "mdp/mdp_board_security.h"
#include "mdp/mdp_device_identity.h"

#if defined(CONFIG_BOOTLOADER_MCUBOOT)
#include <zephyr/dfu/mcuboot.h>
#endif

static struct mdp_board_security_hooks hooks;
static bool hooks_set;
static bool provider_registered;

static bool default_false(void)
{
    return false;
}

#if defined(CONFIG_BOOTLOADER_MCUBOOT)
/* Confirmed running image is not proof that signature verification is enforced.
 * It only indicates the application reached a confirmable MCUboot state. */
static bool mcuboot_image_confirmed(void)
{
    return boot_is_img_confirmed();
}
#endif

#if defined(CONFIG_MDP_PSA_CREDENTIALS)
static bool psa_credentials_compiled(void)
{
    return true;
}
#endif

int mdp_board_security_set_hooks(const struct mdp_board_security_hooks *in)
{
    if (in == NULL) {
        return -EINVAL;
    }
    hooks = *in;
    hooks_set = true;
    return 0;
}

static bool query(bool (*fn)(void))
{
    if (fn == NULL) {
        return false;
    }
    return fn();
}

int mdp_board_security_collect(struct mdp_security_evidence *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    memset(out, 0, sizeof(*out));

    if (!hooks_set) {
        /* Conservative defaults: never claim readiness from Kconfig alone. */
#if defined(CONFIG_BOOTLOADER_MCUBOOT)
        out->signed_update_enforced = false;
        (void)mcuboot_image_confirmed;
#endif
#if defined(CONFIG_MDP_PSA_CREDENTIALS)
        out->secure_credential_store_ready = false;
        (void)psa_credentials_compiled;
#endif
        out->device_identity_provisioned = mdp_device_identity_is_provisioned();
        return 0;
    }

    out->secure_boot_active = query(hooks.secure_boot_active);
    out->flash_encryption_active = query(hooks.flash_encryption_active);
    out->secure_credential_store_ready = query(hooks.secure_credential_store_ready);
    out->trusted_rng_ready = query(hooks.trusted_rng_ready);
    out->debug_interface_locked = query(hooks.debug_interface_locked);
    out->signed_update_enforced = query(hooks.signed_update_enforced);
    out->rollback_protection_enforced = query(hooks.rollback_protection_enforced);
    out->device_identity_provisioned = mdp_device_identity_is_provisioned();
    return 0;
}

static int board_evidence_provider(void *context, struct mdp_security_evidence *out)
{
    (void)context;
    return mdp_board_security_collect(out);
}

int mdp_board_security_register_provider(void)
{
    if (provider_registered) {
        return -EALREADY;
    }
    if (!hooks_set) {
        const struct mdp_board_security_hooks empty = {
            .secure_boot_active = default_false,
            .flash_encryption_active = default_false,
            .secure_credential_store_ready = default_false,
            .trusted_rng_ready = default_false,
            .debug_interface_locked = default_false,
            .signed_update_enforced = default_false,
            .rollback_protection_enforced = default_false,
        };
        (void)mdp_board_security_set_hooks(&empty);
    }
    provider_registered = true;
    return mdp_security_register_evidence_provider(board_evidence_provider, NULL);
}
