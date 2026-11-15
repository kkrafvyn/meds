# MDP-OS v2.5.0 — BLE maintenance GATT and Wi-Fi reconnection

## Implemented in source

- Added a native Zephyr Bluetooth LE peripheral GATT maintenance/status service.
- Added a read/notify status characteristic with a fixed 8-byte little-endian
  payload for reachability, battery validity/percentage, service-required flag
  and firmware version.
- Added connection tracking and connectable advertising; the status characteristic requires an encrypted link.
- Explicitly excluded patient measurements, patient identifiers, therapy
  control and alarm silencing from the BLE service.
- Added a Wi-Fi reconnect supervisor with bounded exponential backoff and a
  product-supplied protected credential provider.
- Added temporary credential-buffer wiping and no credential logging/storage
  in the reconnect supervisor.
- Added optional Zephyr configuration fragments and integration documentation.

## Not claimed

- No radio driver is bundled or qualified by this release.
- BLE pairing/bonding, privacy, authenticated maintenance authorization and
  radio interoperability require product security configuration and testing.
- Matter and Zigbee remain external stack bridges; Thread remains an integration
  profile. No upstream protocol stack is bundled in this source increment.
- Wi-Fi provisioning UI, protected credential vault, DHCP/application transport,
  TLS identity and server validation remain product integrations.
- No target build, test suite, firmware flash, hardware test, fault injection,
  clinical validation or certification was performed for this release.
