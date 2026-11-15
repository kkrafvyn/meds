#ifndef MDP_BLE_PRIVACY_H_
#define MDP_BLE_PRIVACY_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_ble_bond_policy {
    MDP_BLE_BOND_DISABLED = 0,
    MDP_BLE_BOND_ALLOW,
    MDP_BLE_BOND_REQUIRE
};

enum mdp_ble_privacy_mode {
    MDP_BLE_PRIVACY_OFF = 0,
    MDP_BLE_PRIVACY_DEVICE,
    MDP_BLE_PRIVACY_NETWORK
};

struct mdp_ble_link_policy {
    enum mdp_ble_bond_policy bond_policy;
    enum mdp_ble_privacy_mode privacy_mode;
    bool require_encrypted_link;
    bool allow_patient_data; /* Must remain false for maintenance GATT. */
};

int mdp_ble_privacy_reset(void);
int mdp_ble_privacy_set_policy(const struct mdp_ble_link_policy *policy);
int mdp_ble_privacy_get_policy(struct mdp_ble_link_policy *out);
bool mdp_ble_privacy_allows_gatt_publish(bool link_encrypted, bool bonded);
int mdp_ble_privacy_note_link(bool encrypted, bool bonded);

#ifdef __cplusplus
}
#endif

#endif /* MDP_BLE_PRIVACY_H_ */
