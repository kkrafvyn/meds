#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_ble_gatt.h"
#include "mdp/mdp_ble_privacy.h"

#if defined(CONFIG_MDP_BLE_GATT)
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/sys/byteorder.h>

/* MDP maintenance service UUID: 7f3a0001-6b2d-4a91-9d20-6d64706f7300.
 * Characteristic UUID ends in 0002. This service deliberately carries only
 * device-maintenance metadata, not physiological observations. */
#define BT_UUID_MDP_MAINT_SERVICE_VAL \
    BT_UUID_128_ENCODE(0x7f3a0001, 0x6b2d, 0x4a91, 0x9d20, 0x6d64706f7300)
#define BT_UUID_MDP_MAINT_STATUS_VAL \
    BT_UUID_128_ENCODE(0x7f3a0002, 0x6b2d, 0x4a91, 0x9d20, 0x6d64706f7300)

static struct bt_uuid_128 mdp_service_uuid = BT_UUID_INIT_128(BT_UUID_MDP_MAINT_SERVICE_VAL);
static struct bt_uuid_128 mdp_status_uuid = BT_UUID_INIT_128(BT_UUID_MDP_MAINT_STATUS_VAL);
static struct k_mutex status_lock;
static struct mdp_ble_device_status cached_status;
static bool initialized;
static bool connected;
static uint8_t status_wire[8];

static void encode_status_locked(void)
{
    status_wire[0] = cached_status.reachable ? 1U : 0U;
    status_wire[1] = cached_status.battery_valid ? 1U : 0U;
    status_wire[2] = cached_status.battery_valid ? cached_status.battery_percent : 0U;
    status_wire[3] = cached_status.requires_service ? 1U : 0U;
    sys_put_le32(cached_status.firmware_version, &status_wire[4]);
}

static ssize_t read_status(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                           void *buf, uint16_t len, uint16_t offset)
{
    ssize_t result;
    ARG_UNUSED(attr);
    k_mutex_lock(&status_lock, K_FOREVER);
    encode_status_locked();
    result = bt_gatt_attr_read(conn, attr, buf, len, offset,
                               status_wire, sizeof(status_wire));
    k_mutex_unlock(&status_lock);
    return result;
}

static void ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    ARG_UNUSED(attr);
    ARG_UNUSED(value);
}

BT_GATT_SERVICE_DEFINE(mdp_maintenance_service,
    BT_GATT_PRIMARY_SERVICE(&mdp_service_uuid),
    BT_GATT_CHARACTERISTIC(&mdp_status_uuid.uuid,
        BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
        BT_GATT_PERM_READ_ENCRYPT, read_status, NULL, NULL),
    BT_GATT_CCC(ccc_changed, BT_GATT_PERM_READ_ENCRYPT | BT_GATT_PERM_WRITE_ENCRYPT)
);

static void connected_cb(struct bt_conn *conn, uint8_t err)
{
    ARG_UNUSED(conn);
    k_mutex_lock(&status_lock, K_FOREVER);
    connected = (err == 0U);
    k_mutex_unlock(&status_lock);
    /* Encrypted/bonded details are board/stack specific; note link best-effort. */
    (void)mdp_ble_privacy_note_link(false, false);
}

static void disconnected_cb(struct bt_conn *conn, uint8_t reason)
{
    ARG_UNUSED(conn);
    ARG_UNUSED(reason);
    k_mutex_lock(&status_lock, K_FOREVER);
    connected = false;
    k_mutex_unlock(&status_lock);
    (void)mdp_ble_privacy_note_link(false, false);
}

BT_CONN_CB_DEFINE(mdp_ble_conn_callbacks) = {
    .connected = connected_cb,
    .disconnected = disconnected_cb,
};

int mdp_ble_gatt_init(void)
{
    static const struct bt_data advertising[] = {
        BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
                sizeof(CONFIG_BT_DEVICE_NAME) - 1U),
    };
    int rc;

    if (initialized) {
        return -EALREADY;
    }
    k_mutex_init(&status_lock);
    memset(&cached_status, 0, sizeof(cached_status));
    rc = bt_enable(NULL);
    if (rc != 0 && rc != -EALREADY) {
        return rc;
    }
    rc = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, advertising,
                         ARRAY_SIZE(advertising), NULL, 0U);
    if (rc != 0 && rc != -EALREADY) {
        return rc;
    }
    initialized = true;
    return 0;
}

int mdp_ble_gatt_publish_status(const struct mdp_ble_device_status *status)
{
    uint8_t notification[sizeof(status_wire)];
    int rc = 0;
    if (status == NULL || (status->battery_valid && status->battery_percent > 100U)) {
        return -EINVAL;
    }
    if (!initialized) {
        return -ENODEV;
    }
    /* Characteristic already requires encryption; bonding may still be required. */
    {
        struct mdp_ble_link_policy policy;
        bool bonded_ok = true;

        if (mdp_ble_privacy_get_policy(&policy) == 0 &&
            policy.bond_policy == MDP_BLE_BOND_REQUIRE) {
            bonded_ok = false; /* require an explicit bonded note from the stack */
        }
        if (!mdp_ble_privacy_allows_gatt_publish(true, bonded_ok)) {
            return -EACCES;
        }
    }
    k_mutex_lock(&status_lock, K_FOREVER);
    cached_status = *status;
    encode_status_locked();
    memcpy(notification, status_wire, sizeof(notification));
    k_mutex_unlock(&status_lock);

    /* A notification is best-effort; a disconnected central can still read the
     * latest value after reconnecting. No patient data is included. */
    rc = bt_gatt_notify(NULL, &mdp_maintenance_service.attrs[2],
                        notification, sizeof(notification));
    if (rc == -ENOTCONN) {
        return 0;
    }
    return rc;
}

bool mdp_ble_gatt_is_connected(void)
{
    bool value;
    if (!initialized) {
        return false;
    }
    k_mutex_lock(&status_lock, K_FOREVER);
    value = connected;
    k_mutex_unlock(&status_lock);
    return value;
}
#else
int mdp_ble_gatt_init(void) { return -ENOTSUP; }
int mdp_ble_gatt_publish_status(const struct mdp_ble_device_status *status)
{ (void)status; return -ENOTSUP; }
bool mdp_ble_gatt_is_connected(void) { return false; }
#endif
