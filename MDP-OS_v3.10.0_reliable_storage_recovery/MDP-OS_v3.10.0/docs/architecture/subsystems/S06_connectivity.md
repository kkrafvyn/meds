# S06 — Connectivity manager

**Subsystem ID:** S06  
**Requirement prefix:** CONN-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S06 (Connectivity manager) as defined for MDP-OS 4.0.

## Capabilities

- Wi-Fi
- BLE
- Ethernet
- Cellular
- USB
- CAN
- RS-485
- LoRaWAN
- Zigbee
- Thread
- Matter
- MQTT
- HTTPS
- WebSockets
- CoAP
- Secure offline queues
- Connection recovery
- Network diagnostics
- Discovery/pairing
- Gateway integration
- Hospital interoperability interfaces

## Dependencies

S01, S10 credentials, S09 outbox

## Existing interfaces (v3.14.0)

`mdp_wifi*.h, mdp_ble*.h, mdp_comm.h, mdp_connectivity*.h, mdp_cellular_modem.h, mdp_ethernet_link.h, mdp_zephyr_can.h, mdp_zephyr_rs485.h, mdp_matter.h, mdp_zigbee.h`

## Maturity (v3.14.0)

scaffolded / partial host_tested

## Acceptance tests

Host: manager/backoff/credential wipe. Lab: per-transport checklist. Compile != qualified.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `CONN-`.
