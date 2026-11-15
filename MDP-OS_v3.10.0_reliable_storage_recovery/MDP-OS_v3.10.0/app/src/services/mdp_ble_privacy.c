#include <errno.h>
#include <string.h>

#include "mdp/mdp_ble_privacy.h"
#include "mdp/mdp_security_log.h"

static struct mdp_ble_link_policy policy = {
    .bond_policy = MDP_BLE_BOND_ALLOW,
    .privacy_mode = MDP_BLE_PRIVACY_DEVICE,
    .require_encrypted_link = true,
    .allow_patient_data = false
};

static bool last_encrypted;
static bool last_bonded;

int mdp_ble_privacy_reset(void)
{
    policy.bond_policy = MDP_BLE_BOND_ALLOW;
    policy.privacy_mode = MDP_BLE_PRIVACY_DEVICE;
    policy.require_encrypted_link = true;
    policy.allow_patient_data = false;
    last_encrypted = false;
    last_bonded = false;
    return 0;
}

int mdp_ble_privacy_set_policy(const struct mdp_ble_link_policy *in)
{
    if (in == NULL) {
        return -EINVAL;
    }
    if (in->allow_patient_data) {
        /* Maintenance path must not carry patient data. */
        (void)mdp_security_log_record(MDP_SEC_LOG_DEBUG_POLICY_MISMATCH, -EPERM);
        return -EPERM;
    }
    policy = *in;
    return 0;
}

int mdp_ble_privacy_get_policy(struct mdp_ble_link_policy *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = policy;
    return 0;
}

int mdp_ble_privacy_note_link(bool encrypted, bool bonded)
{
    last_encrypted = encrypted;
    last_bonded = bonded;
    return 0;
}

bool mdp_ble_privacy_allows_gatt_publish(bool link_encrypted, bool bonded)
{
    if (policy.allow_patient_data) {
        return false;
    }
    if (policy.require_encrypted_link && !link_encrypted) {
        return false;
    }
    if (policy.bond_policy == MDP_BLE_BOND_REQUIRE && !bonded) {
        return false;
    }
    (void)last_encrypted;
    (void)last_bonded;
    return true;
}
