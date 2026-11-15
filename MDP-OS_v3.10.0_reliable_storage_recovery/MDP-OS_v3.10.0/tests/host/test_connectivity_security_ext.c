#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_ble_privacy.h"
#include "mdp/mdp_board_security.h"
#include "mdp/mdp_ethernet_link.h"
#include "mdp/mdp_security.h"
#include "mdp/mdp_security_log.h"
#include "mdp/mdp_wifi_credentials_store.h"

static bool lab_secure_boot;

static bool hook_secure_boot(void)
{
    return lab_secure_boot;
}

static bool hook_false(void)
{
    return false;
}

static void test_board_security_provider(void)
{
    struct mdp_security_evidence evidence;
    struct mdp_board_security_hooks hooks = {
        .secure_boot_active = hook_secure_boot,
        .flash_encryption_active = hook_false,
        .secure_credential_store_ready = hook_false,
        .trusted_rng_ready = hook_false,
        .debug_interface_locked = hook_false,
        .signed_update_enforced = hook_false,
        .rollback_protection_enforced = hook_false
    };

    mdp_security_log_reset();
    lab_secure_boot = false;
    assert(mdp_board_security_set_hooks(&hooks) == 0);
    assert(mdp_board_security_register_provider() == 0);
    assert(mdp_security_collect_evidence(&evidence) == 0);
    assert(!evidence.secure_boot_active);

    lab_secure_boot = true;
    assert(mdp_security_collect_evidence(&evidence) == 0);
    assert(evidence.secure_boot_active);
    assert(!evidence.debug_interface_locked);
}

static void test_wifi_cred_wipe_and_state(void)
{
    struct mdp_wifi_credentials creds;
    struct mdp_wifi_sealed_credentials sealed;

    memset(&creds, 0xA5, sizeof(creds));
    strncpy(creds.ssid, "test", sizeof(creds.ssid) - 1U);
    strncpy(creds.password, "secret", sizeof(creds.password) - 1U);
    creds.security = MDP_WIFI_SECURITY_WPA2_PSK;

    assert(mdp_wifi_provision_set_state(MDP_WIFI_PROVISION_EMPTY) == 0);
    assert(mdp_wifi_provision_get_state() == MDP_WIFI_PROVISION_EMPTY);

    /* Without PSA, seal is unavailable; wipe must still clear secrets. */
    assert(mdp_wifi_credentials_seal(1U, &creds, &sealed) == -ENOTSUP);
    mdp_wifi_credentials_wipe(&creds);
    assert(creds.ssid[0] == '\0');
    assert(creds.password[0] == '\0');
}

static void test_ble_privacy_and_ethernet(void)
{
    struct mdp_ble_link_policy policy;
    struct mdp_ethernet_link_status eth;

    assert(mdp_ble_privacy_reset() == 0);
    assert(mdp_ble_privacy_get_policy(&policy) == 0);
    assert(policy.require_encrypted_link);
    assert(!policy.allow_patient_data);
    assert(mdp_ble_privacy_allows_gatt_publish(true, false));
    assert(!mdp_ble_privacy_allows_gatt_publish(false, false));

    policy.allow_patient_data = true;
    assert(mdp_ble_privacy_set_policy(&policy) == -EPERM);

    policy.allow_patient_data = false;
    policy.bond_policy = MDP_BLE_BOND_REQUIRE;
    assert(mdp_ble_privacy_set_policy(&policy) == 0);
    assert(!mdp_ble_privacy_allows_gatt_publish(true, false));
    assert(mdp_ble_privacy_allows_gatt_publish(true, true));

    assert(mdp_ethernet_link_reset() == 0);
    assert(mdp_ethernet_link_set_ipv4_ready(true) == -EINVAL);
    assert(mdp_ethernet_link_set_carrier(true) == 0);
    assert(mdp_ethernet_link_set_ipv4_ready(true) == 0);
    assert(mdp_ethernet_link_get_status(&eth) == 0);
    assert(eth.state == MDP_ETHERNET_LINK_IP_READY);
    assert(eth.link_up_count == 1U);
}

int main(void)
{
    test_board_security_provider();
    test_wifi_cred_wipe_and_state();
    test_ble_privacy_and_ethernet();
    puts("connectivity_security_ext: PASS");
    return 0;
}
