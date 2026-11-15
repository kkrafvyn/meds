# MDP-OS communications architecture

**Release:** 1.5.0  
**Baseline:** Zephyr 4.5.0  
**Source:** `app/include/mdp/mdp_comm.h`, `mdp_matter.h`, `mdp_zigbee.h` and matching files under `app/src/services/`

## Architecture

MDP-OS separates **physical/link interfaces** from **network and application protocols**. A medical product can have more than one registered link (for example, BLE for local setup, Wi-Fi for IP telemetry, and USB CDC for service diagnostics). Each platform adapter registers a link with a bounded frame size, capabilities and start/stop/send/status operations.

The generic manager does not implement a radio driver or vendor firmware. A link is usable only after the target's Zephyr driver, Devicetree, Kconfig, pins, power/reset signals, firmware and board integration are present. Driver adapters must synchronously consume or copy a transmitted frame before returning. Receive-capable adapters deliver frames through `mdp_comm_deliver_received()`.

### Link families

| MDP link | Typical technologies/modules | Intended role | Integration status in v1.5.0 |
|---|---|---|---|
| Wi-Fi | 802.11 b/g/n/ac/ax; ESP, nRF700x, RW612, ST67W611M1 and other supported modules | IP telemetry, local network access, Matter over Wi-Fi | Existing Zephyr Wi-Fi station manager; radio-specific qualification pending |
| Ethernet | 10/100/1000BASE-T, RMII/RGMII MAC+PHY, USB Ethernet adapters with supported drivers | Reliable wired IP connection; optional PoE power path | Generic communication link type; target driver/PHY integration pending |
| Bluetooth LE | BLE 4.x/5.x, GATT, L2CAP | Phone/tablet setup, local service, limited nearby data | Generic link type; Zephyr Bluetooth stack and controller required |
| Bluetooth Mesh | BLE advertising/provisioning and mesh bearer | Building/device control networks | Generic link type; Zephyr Bluetooth Mesh stack and board support required |
| IEEE 802.15.4 | 2.4 GHz or sub-GHz 802.15.4 radio | MAC/PHY for Thread or Zigbee | Generic link type; matching radio driver required |
| Thread | OpenThread over IEEE 802.15.4; IPv6/6LoWPAN | Low-power IP mesh; Matter over Thread | Generic link type; Zephyr OpenThread configuration and compatible radio required |
| Zigbee | Zigbee PRO/3.0 over IEEE 802.15.4 | Low-power interoperable mesh for facility/ancillary devices | New MDP port interface; external Zigbee stack adapter required |
| Cellular | LTE-M, NB-IoT, LTE Cat 1/4, 5G modem; PPP or modem sockets | Wide-area telemetry and remote maintenance | Generic link type; modem, SIM/eSIM, operator and antenna integration required |
| LoRaWAN | Regional sub-GHz LoRaWAN devices/gateways | Small, delay-tolerant status messages and remote sites | Generic link type; LoRaWAN stack, regional plan and gateway required |
| USB CDC | USB CDC-ACM serial function | Local diagnostics, manufacturing/service console | Generic link type; USB device stack and descriptors required |
| UART / RS-232 | UART, RS-232 transceiver | Local peripherals, legacy instruments, service adapters | Generic link type; UART and level-shifting hardware required |
| RS-485 | Half/full-duplex RS-485 transceiver | Cabled multidrop device/facility integration | Generic link type; UART, DE/RE timing and termination required |
| CAN / CAN-FD | Classical CAN, CAN-FD | Internal device modules and rugged equipment buses | Generic link type; CAN controller/transceiver and protocol layer required |
| NFC | ISO/IEC 14443 / NFC Forum tags and readers | Tap-to-provision, identity handoff and service access | Generic link type; NFC controller/driver required; not a continuous telemetry path |
| UWB | IEEE 802.15.4z-capable ranging radios | Secure distance/ranging or localization assistance | Generic link type; UWB radio, ranging protocol and calibration required |
| Sub-GHz proprietary | Regional ISM-band FSK/OOK radios | Long-range low-rate device-to-gateway links | Generic link type; vendor driver, regional radio rules and link security required |
| Satellite | NTN / satellite IoT modem modules | Remote/out-of-coverage delay-tolerant reporting | Generic link type; external modem, service plan and antenna required |

### Application and network protocols

| Protocol | Runs over | MDP-OS treatment |
|---|---|---|
| Matter | IPv6 over Wi-Fi, Ethernet or Thread; BLE is normally used for commissioning | New dedicated port bridge; ConnectedHomeIP/Matter SDK integration required |
| Zigbee | IEEE 802.15.4 | New dedicated port bridge; an external Zigbee stack such as ZBOSS, EmberZNet, TI Z-Stack or ESP Zigbee is required |
| OpenThread | IEEE 802.15.4 | Use Zephyr's OpenThread integration; Matter may use this network layer |
| MQTT / MQTT-SN | TCP/IP or sensor-network gateways | Application messaging option; secure TLS or a secured gateway path is required for remote data |
| CoAP / OSCORE | UDP/IP; OSCORE provides object security | Constrained-device request/response option; configure authenticated peers and replay protection |
| LwM2M | CoAP/IP | Device management, provisioning and firmware-management integration option |
| HTTPS | TCP/IP | Service APIs and protected remote operations; certificate validation is mandatory |
| Modbus RTU / TCP | RS-485/serial or TCP/IP | Facility and instrument integration; not an authentication or encryption mechanism by itself |
| CANopen | CAN / CAN-FD | Optional device/facility bus protocol; stack and object dictionary required |
| SNTP/NTP, DNS-SD/mDNS | IP | Time synchronization and service discovery; never use network time as the only safety clock source |

## Matter support

The MDP layer now exposes a C bridge in `mdp_matter.h`. An integration port supplies the actual ConnectedHomeIP/Matter SDK calls for stack start/stop, operational status reporting, commissioning-window control and status queries. This keeps the main MDP application C-based while allowing a platform-specific C++ Matter bridge to be built alongside it.

Matter is an IP application protocol, not a radio. A Matter product needs one of:

- Wi-Fi with IPv6;
- Ethernet with IPv6; or
- Thread over IEEE 802.15.4.

BLE can be used for commissioning, but it is not the normal Matter operational network. A Matter-over-Thread device needs both a Thread radio/stack and the Matter application stack. Thread Border Router infrastructure is required for communication from the Thread mesh to other IP networks.

The MDP default Matter data structure deliberately exposes only device-operational fields (reachable, battery status, service-needed flag and firmware version). It does **not** expose patient identifiers, waveforms, vital signs, diagnoses or clinical alarm details. Do not map protected health information into generic Matter clusters. A future clinical data exchange path must have a separately reviewed data model, identity/access policy, audit trail and regulatory assessment.

`mdp_matter_open_commissioning_window()` requires an explicit `local_authorized` argument and limits the requested window to 900 seconds. The platform bridge must additionally require physical/local presence, use the Matter commissioning security model, close the window on timeout and persist fabric credentials in protected storage.

## Zigbee support

The MDP layer now exposes a C bridge in `mdp_zigbee.h`: stack registration, start with end-device/router/coordinator role, commissioning, leaving a network, non-clinical device status reporting and status queries.

The selected Zigbee stack is supplied by the board/vendor SDK. Examples include Nordic's ZBOSS-based Zigbee add-on for nRF Connect SDK, Silicon Labs EmberZNet, TI Z-Stack and Espressif ESP Zigbee. Do not assume these stacks are source- or binary-compatible with upstream Zephyr alone. Check SDK, stack, SoC, license, certification mode, radio and firmware compatibility for the exact product target.

The MDP Zigbee status API is limited to device maintenance metadata. Patient data must not be sent over the default Zigbee API. Zigbee network keys and install codes must be provisioned and stored by the underlying secure stack; do not place them in source code, `prj.conf`, logs or ordinary flash configuration.

## Multiple radios and coexistence

The communication manager supports multiple independent links, but this does not guarantee simultaneous RF operation. Wi-Fi, BLE, Thread and Zigbee can compete for 2.4 GHz airtime. Concurrent Thread/Zigbee/BLE operation on one radio requires an SoC/controller and vendor multiprotocol scheduler explicitly designed for it. Otherwise select one active 802.15.4 protocol per radio or provide separate radios. Do not assume a generic MCU with one 802.15.4 radio can run Matter-over-Thread and Zigbee concurrently.

## Medical-device communication boundaries

- Local acquisition, deterministic alarms, watchdogs and safety control must work without any network, gateway, cloud or phone.
- LoRaWAN and satellite paths are delay-tolerant reporting channels; never use them as the sole path for urgent clinical alarms.
- BLE, NFC and USB service interfaces require authenticated service workflows and must not become alternate paths around device access controls.
- Use authenticated encryption for remote telemetry. MQTT, Modbus, CAN and serial framing alone do not provide end-to-end security.
- Device-to-device status and diagnostics should be separated from patient-identifiable records. The unified records integration remains a later project phase.
- Link capability flags are declarations made by a trusted platform adapter; they are not cryptographic proof. Security review and target verification are still required.

## Configuration

`CONFIG_MDP_COMM` is enabled by default. Enable `CONFIG_MDP_MATTER` and/or `CONFIG_MDP_ZIGBEE` only when the corresponding external stack port is included in the product build. Other `CONFIG_MDP_*` options select MDP integration profiles; they do not independently enable a radio, vendor firmware, or Zephyr driver.

Example optional overlay for a product that has already integrated both external stacks:

```ini
CONFIG_MDP_COMM=y
CONFIG_MDP_MATTER=y
CONFIG_MDP_ZIGBEE=y
CONFIG_MDP_THREAD=y
CONFIG_MDP_BLE=y
CONFIG_MDP_COMM_MAX_LINKS=12
CONFIG_MDP_COMM_MAX_FRAME_SIZE=512
```

Do not merge this sample into the base build until the selected board and SDK provide the required radios and platform adapters.

## Source references

- Zephyr networking technologies and protocols: <https://docs.zephyrproject.org/latest/connectivity/networking/overview.html>
- Zephyr IEEE 802.15.4 and Thread: <https://docs.zephyrproject.org/latest/connectivity/networking/api/ieee802154.html>
- Zephyr Thread/OpenThread: <https://docs.zephyrproject.org/latest/connectivity/networking/api/thread.html>
- Zephyr Bluetooth LE host/GATT: <https://docs.zephyrproject.org/latest/services/connectivity/bluetooth/bluetooth-le-host.html>
- Zephyr network protocols: <https://docs.zephyrproject.org/latest/services/connectivity/networking/api/protocols.html>
- Matter / ConnectedHomeIP: <https://github.com/project-chip/connectedhomeip>
- Matter nRF Connect / Zephyr reference: <https://github.com/project-chip/connectedhomeip/tree/master/examples/lighting-app/nrfconnect>
- Nordic Zigbee R23 add-on: <https://nrfconnectdocs.nordicsemi.com/addons/ncs-zigbee/latest/index.html>
- Nordic SDK vs upstream Zephyr capabilities: <https://www.nordicsemi.com/Products/Development-software/nRF-Connect-SDK/Zephyr>
