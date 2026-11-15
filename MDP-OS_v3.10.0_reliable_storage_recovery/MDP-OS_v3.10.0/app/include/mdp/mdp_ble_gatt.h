#ifndef MDP_BLE_GATT_H_
#define MDP_BLE_GATT_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Maintenance-only BLE status. Patient measurements and identifiers are never
 * exposed by this GATT service. Multi-byte fields are serialized little-endian. */
struct mdp_ble_device_status {
    bool reachable;
    bool battery_valid;
    uint8_t battery_percent;
    bool requires_service;
    uint32_t firmware_version;
};

/* Initializes Zephyr Bluetooth, registers the static GATT service and starts
 * connectable advertising. Requires CONFIG_BT_PERIPHERAL and CONFIG_BT_GATT. */
int mdp_ble_gatt_init(void);
/* Updates the cached maintenance status and sends a notification if subscribed. */
int mdp_ble_gatt_publish_status(const struct mdp_ble_device_status *status);
/* Returns current BLE connection state. */
bool mdp_ble_gatt_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_BLE_GATT_H_ */
