# BLE maintenance GATT and Wi-Fi reconnection

## BLE GATT service

`mdp_ble_gatt.c` is a native Zephyr Bluetooth LE peripheral implementation.
It enables the Bluetooth subsystem, registers a static custom GATT service,
starts connectable advertising, tracks connection state, and exposes one
read/notify characteristic. The 8-byte little-endian payload is:

| Offset | Length | Meaning |
|---:|---:|---|
| 0 | 1 | Device reachable (0/1) |
| 1 | 1 | Battery value valid (0/1) |
| 2 | 1 | Battery percentage (0..100 when valid) |
| 3 | 1 | Service required (0/1) |
| 4 | 4 | Firmware version (uint32 little-endian) |

This is a maintenance-only service. It intentionally does not expose patient
measurements, patient identifiers, alarm silencing, therapy control, or clinical
configuration. The characteristic requires an encrypted BLE link and the profile enables Zephyr SMP. The product must still define its pairing method, MITM/authenticated identity policy, privacy, persistent bonding policy and radio-specific qualification. Encryption alone does not prove the central is an authorized maintainer. Do not treat advertising or a connected GATT central as authenticated identity.

Build configuration: merge `app/prj_ble.conf` with the exact target's board
configuration. The selected board must provide a supported Zephyr Bluetooth
controller and its required HCI transport/firmware.

API: `mdp_ble_gatt_init()`, `mdp_ble_gatt_publish_status()`,
`mdp_ble_gatt_is_connected()`.

## Wi-Fi reconnection supervisor

`mdp_wifi_reconnect.c` provides a cooperative delayed-work supervisor with
bounded exponential backoff. The product registers a credentials-provider
callback backed by its protected credential store. The supervisor uses
caller-owned temporary buffers and wipes them after each connect request; it
does not persist or log credentials. The provider must not return secrets from
plaintext configuration files or source code.

The supervisor does not itself implement provisioning UI, credential storage,
DHCP policy, TLS, certificate validation, or an application transport. Those
remain product integrations. It polls the selected Zephyr station interface;
call `mdp_wifi_init()` and select/configure the intended interface before
starting the supervisor.

Build configuration: `app/prj_wifi.conf` enables the Wi-Fi manager and
reconnection supervisor. A real Zephyr radio driver, bus, Devicetree and
network configuration are still required.

## Matter, Zigbee and Thread status

MDP v2.5 retains the existing Matter and Zigbee platform-port contracts and
Thread integration profile. They require the appropriate upstream/vendor
protocol stack and radio integration. This release does not claim to bundle
ConnectedHomeIP, ZBOSS/EmberZNet/TI Z-Stack, or OpenThread, and does not claim
commissioning/interoperability qualification.
