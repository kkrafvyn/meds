# MDP-OS Phase C–F implementation status — v2.4.0 development

This document distinguishes common service logic and adapter contracts from vendor stacks, exact board drivers and verified product implementations.

## Phase C — Communications

| Item | Current implementation | Remaining work / evidence required |
|---|---|---|
| Wi-Fi across vendors | Zephyr `net_if` station manager, interface enumeration/selection and a documented radio adapter catalogue | Exact module firmware, bus/IRQ/reset Devicetree, credentials, association/IP/DHCP/TLS and builds per supported target. Catalogue entries are not working adapters. |
| Matter | Commissioning/status port contract with local authorization gate | ConnectedHomeIP stack, platform bridge, commissioning storage and target integration. Disabled builds return `-ENOTSUP`. |
| Zigbee | Role/commissioning/status port contract with local authorization gate | ZBOSS/other supported stack integration, radio/802.15.4 platform and target qualification. Disabled builds return `-ENOTSUP`. |
| Thread | Generic communication link type exists | OpenThread stack, border-router/commissioning integration and target-specific radio support are not included. |
| BLE | Generic communication link type exists | GATT services, pairing/bond persistence, privacy, MTU/throughput and Zephyr controller/host integration remain. |
| Ethernet | Generic communication link type exists | MAC/PHY driver, PHY reset/clock, network stack and TLS integration remain per board. |
| Cellular | Generic communication link type exists | Modem driver, AT/PPP/QMI as applicable, SIM/eSIM provisioning, carrier attach and TLS integration remain. |
| CAN | Zephyr CAN 2.0 adapter added for standard frames and RX filter delivery | Exact controller/transceiver, bitrate, bus-off recovery, CAN-FD and product protocol remain |
| RS-485 | Zephyr UART + GPIO-DE transmit adapter added; no peer detection or receive framing | Exact transceiver, DE timing validation, receive/framing, termination/bias and isolation remain |
| LoRaWAN | Generic communication link type exists | Radio driver, regional parameters, join credentials, MAC stack and network-server integration remain. |
| Provisioning/reconnect/offline delivery | Cooperative bounded-backoff supervisor; optional NVS-persistent outbox with sequence ordering and idempotency-key replay; TLS peer/client-auth policy remains enforced by transport configuration | No full credential lifecycle or automatic radio provisioning; transport backend must be registered and ACKs must be authenticated. Replay is at-least-once. NVS records are not encrypted by this backend; do not queue PHI/secrets without verified at-rest encryption. |

No end-to-end protocol stack or radio integration is claimed by the generic `mdp_comm` registry. Each registered link must supply a real backend. The `mdp_comm` security capability bits are adapter declarations and must be grounded in the actual link security implementation.

## Phase D — Core services

| Item | Current implementation | Remaining work / evidence required |
|---|---|---|
| Persistent configuration | Optional Zephyr NVS backend; alternating CRC-protected revision slots; existing update/rollback API | Exact `storage_partition` Devicetree definition, wear/power-loss testing and schema migration policy. Disabled unless explicitly enabled. |
| Reliable storage | Zephyr NVS append-record backend with CRC, sequence metadata and bounded ring IDs | Flash erase geometry, wear budget, recovery/power-cut verification and capacity policy per board. |
| Secure boot / signed firmware | MCUboot upgrade/confirm wrapper and external-key signing helper/config template | Actual MCUboot bootloader, partition map, key custody, debug lock, anti-rollback counters and exact target build. |
| Protected credentials | Optional PSA persistent AES-256-GCM key import/destroy wrapper | PSA secure-storage implementation, key lifecycle/rotation, TLS certificate integration and evidence of hardware isolation. Not a general certificate vault. |
| Secure OTA | MCUboot image state wrapper and MCUmgr configuration template | Authenticated transport, signed manifest policy, anti-rollback, recovery slot, power-fail behavior and target integration. |
| TinyML / edge inference | Built-in static int8 dense-network backend; no heap allocation; bounded layer count and dimension/scale checks | TFLM/ONNX/vendor NPU integrations, model packaging, preprocessing, benchmarks and validation. Built-in backend has no confidence head; no clinical model included. |
| Independent safety | Software heartbeat supervisor, Zephyr watchdog binding/feed gate and GPIO audible/visual alarm backend | External/independent safety controller, separate power path, output feedback, reset-cause/fault recovery and fault-injection. GPIO/WDT support alone is not independent safety qualification. |

## Phase E — Product profiles

v2.3 introduced selectable development profile declarations; v2.4 adds functional measurement-role and calibration gates for:

- Patient monitor
- Wearable monitor
- Maternal/neonatal monitor
- Portable diagnostics/digital stethoscope
- Infusion/surgical support
- Home-care/emergency monitor

The six profiles now declare SKU-neutral measurement roles (for example ECG, PPG, body temperature, respiration, motion, auscultation audio and infusion flow/pressure) and calibration-valid requirements. Sensor drivers must register the matching role and set calibration validity only after loading/verifying an approved record. Exact sensor SKUs, calibration coefficients/reference methods, board mappings, alarm risk controls and intended-use requirements remain product-specific. The existing P01 sepsis profile remains research-only and not a clinical product.

## Phase F — Final verification (deferred)

No Phase F tests, builds, flashing or physical verification were run for this implementation increment. v2.4.0 source has not been Zephyr-compiled in this review. The 74 board-matrix entries are build candidates, not 74 verified targets. The final campaign must include:

1. Pin and peripheral validation against exact board revision, package and Zephyr version.
2. Cross-compilation for primary, optional, companion-core/sysbuild and virtual targets with results recorded separately.
3. Unit, integration, regression, static analysis and dependency/security checks.
4. Hardware-in-loop testing of sensors, radios, displays, storage and alarm outputs.
5. Fault injection: sensor disconnect/stuck bus, DMA timeout, queue exhaustion, network loss, power loss during commit/OTA, watchdog and alarm-output failure.
6. Electrical safety and EMC testing for the final device design, plus IEC 62366-1 usability engineering where applicable.
7. Device-specific clinical validation and regulatory submissions/clearance as applicable. No certification or clinical readiness is implied by this software release.

## Implementation-first next tasks

1. Add a real authenticated IP transport backend (for example MQTT/TLS) and connect provisioning to the PSA credential lifecycle.
2. Integrate BLE GATT, OpenThread, Matter and Zigbee against their actual upstream/vendor SDKs and supported radios.
3. Complete cellular modem, LoRaWAN, Ethernet PHY and bidirectional RS-485 integrations on exact board targets.
4. Add target-specific MCUboot bootloader/partition configuration, anti-rollback and authenticated OTA transport.
5. Add TFLite Micro/CMSIS-NN/vendor NPU adapters and approved model packaging; retain the dense int8 runtime for small static networks.
6. Add persistent calibration records and coefficient application, then populate each profile from approved BOMs and board manifests.
7. Integrate hardware alarm feedback and external safety supervision.
8. Only after implementation freeze, run Phase F verification and report target-by-target evidence.


## v2.4.0 implementation increment notes

- Added `mdp_zephyr_nvs` provider (optional, requires a `storage_partition` node label).
- Added persistent outbound queue hooks and NVS implementation.
- Added `mdp_net_supervisor_step()` cooperative reconnect/replay worker.
- Added Zephyr CAN 2.0 and RS-485 transmit adapters.
- Added int8 dense TinyML backend, PSA persistent AES key helper, MCUboot wrapper, Zephyr watchdog and GPIO alarm-output adapters.
- Added profile measurement-role and calibration gates.
- External Matter/Zigbee/Thread/BLE/cellular/LoRaWAN stacks and Ethernet PHY integrations remain incomplete; no stub is described as a complete protocol implementation.
