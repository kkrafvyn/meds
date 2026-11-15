# MDP-OS Wi-Fi radio and adapter support

**Baseline:** Zephyr 4.5.0  
**MDP layer:** `app/include/mdp/mdp_wifi.h`, `app/src/services/mdp_wifi.c`  
**Status:** Common station manager implemented in source; per-radio Zephyr builds and hardware bring-up are pending.

## Design

MDP-OS talks to a Zephyr Wi-Fi network interface (`struct net_if`) rather than hard-coding a particular card. The manager currently supports:

- discovering and enumerating Wi-Fi interfaces;
- selecting an interface by Zephyr network-interface index;
- submitting station connect and disconnect requests;
- open, WPA2-PSK and WPA3-SAE credentials;
- querying connection state, RSSI, channel, SSID and security type.

A returned success from `mdp_wifi_connect()` means the request was accepted by the network-management layer; it does **not** prove association or Internet access. Check `mdp_wifi_status_get()` or Wi-Fi management events for the outcome. The API does not save credentials or log them. Credential provisioning and protected storage belong in the product security layer.

This abstraction can select among multiple station-capable radios only when each radio creates a valid Zephyr Wi-Fi `net_if`. Several products can share a single build when their supported radio drivers create multiple interfaces, but no driver is synthesized by MDP-OS. It does not implement the bus protocol or radio firmware itself. The board must provide the correct device driver, Devicetree, Kconfig, pinctrl, reset/handshake GPIOs, power, clock and firmware.

## Candidate radio families

The table distinguishes an upstream Zephyr driver/binding from MDP qualification. The Zephyr 4.5.0 release notes list newly added Wi-Fi driver compatibles for Bouffalo, ESP-Hosted MCU, Realtek Ameba and ST67W611M1; the broader bindings catalogue also includes additional radio/module paths below. A binding is only one part of integration: the target driver, Kconfig, bus, firmware and security capabilities still have to match. These additions are not evidence that every module or carrier board has been built with this repository.

| Radio / module path | Example board or use | Zephyr integration path | MDP status |
|---|---|---|---|
| Espressif integrated Wi-Fi | ESP32-family boards with Wi-Fi-capable SoCs | Native Espressif Wi-Fi driver; exact SoC/board target and radio features vary | Generic manager can use the net_if; target build pending |
| Nordic nRF7002 Wi-Fi 6 companion | nRF7002 DK; supported nRF7002 host designs | Nordic nRF Wi-Fi driver and QSPI companion interface | Radio/board upstream path documented; MDP target build pending |
| Espressif ESP-Hosted MCU | ESP32-C3/C5/C6/S3-class coprocessor attached to another MCU | Zephyr `espressif,esp-hosted-mcu` binding includes SPI; co-processor firmware, reset/handshake/data-ready lines and host bus must match | Candidate for STM32/NXP/other MCU hosts; integration and firmware pairing pending |
| ST67W611M1 Wi-Fi 6 coprocessor | X-NUCLEO-67W61M1 expansion board | Zephyr `st,st67w611m1` driver; SPI host interface | Candidate for STM32 Nucleo hosts; board build and firmware loading pending |
| Realtek Ameba Wi-Fi | Ameba-family MCU/module designs | Zephyr `realtek,ameba-wifi` driver path | Exact SoC, board and firmware pairing must be checked before selecting a target |
| Bouffalo Wi-Fi 4 / Wi-Fi 6 | Bouffalo Lab SoC/module designs | Zephyr `bflb,wifi4` and `bflb,wifi6` driver compatibles | Exact chip/board binding and supported bus must be checked in the pinned Zephyr tree |
| NXP RW612 integrated Wi-Fi 6 | FRDM-RW612 | Native RW612 wireless driver/network interface | Candidate integrated-radio reference; MDP target build pending |
| Nordic nRF7000 / nRF7001 | Companion-radio designs with Nordic host SoCs | `nordic,nrf7000-qspi` / `nordic,nrf7000-spi`; equivalent nRF7001 bindings | Radio integration candidate; exact host/driver pairing must be confirmed |
| Atmel/Microchip WINC1500 | External SPI Wi-Fi module | `atmel,winc1500` | Legacy module path; check security and upstream driver support in the pinned tree |
| Espressif ESP-AT | ESP coprocessor connected over UART | `espressif,esp-at` | AT firmware/baud/flow-control compatibility required; separate from ESP-Hosted |
| Infineon AIROC | AIROC/CYW wireless module designs | `infineon,airoc-wifi` | Exact module, host bus and firmware must match |
| Inventek eS-WiFi | External SPI or UART Wi-Fi coprocessor | `inventek,eswifi` / `inventek,eswifi-uart` | Legacy module path; validate firmware/protocol revision |
| Silicon Labs SiWx91x | SiWx91x wireless MCU/module | `silabs,siwx91x-wifi` | Board and module support must be verified in the pinned Zephyr checkout |
| NXP Wi-Fi | NXP wireless-capable SoC/module designs | `nxp,wifi` | Generic binding; select an exact supported NXP target/module combination |
| Zephyr simulated Wi-Fi | `native_sim` / Wi-Fi hardware simulation | `zephyr,native-sim-wifi` or `zephyr,wifi-hwsim` | Useful for network-layer integration after source implementation phase |

## What is not automatically supported

- A generic USB Wi-Fi dongle does not become usable merely because MDP-OS has a Wi-Fi manager. It needs a compatible USB host stack and a driver that exposes a Zephyr Wi-Fi interface.
- M.2/PCIe laptop Wi-Fi cards are generally Linux-host devices; do not assume an MCU-class Zephyr target can enumerate or drive them.
- Arbitrary SPI/SDIO modules need a Zephyr radio driver and a board port. The MDP manager does not bit-bang vendor protocols.
- ESP-Hosted transports and the Zephyr upstream binding are not interchangeable claims: the ESP-Hosted ecosystem documents several transports, while the Zephyr binding used by this project must be checked for the precise transport and firmware version supported by the pinned 4.5.0 checkout.

## Product build configuration

`app/prj_wifi.conf` enables the generic networking and supplicant features. Add it only to a board build whose Zephyr target already selects a valid Wi-Fi device driver and bus configuration. Example from the repository root (replace the board identifier with the exact supported Zephyr target):

```powershell
west build -p always -b <zephyr-board-target> app -- -DEXTRA_CONF_FILE=prj_wifi.conf
```

For boards requiring sysbuild, use that board's documented `--sysbuild` flow. Do not use the same overlay or pin mapping across boards without checking the board schematic and shield documentation.

## Security and medical-device network boundary

Wi-Fi association only provides a link. MDP telemetry must still use the approved authenticated transport: TLS with peer verification and device identity, bounded offline handling, explicit retry policy, and protected key/certificate storage. Never embed a patient-data Wi-Fi password, private key, certificate or provisioning token in `prj.conf`, overlays, logs or source control. Remote connectivity is not required for local acquisition, safety alarms or deterministic control.

## Source references

- Zephyr 4.5.0 release notes: <https://docs.zephyrproject.org/latest/releases/release-notes-4.5.html>
- Zephyr Wi-Fi management API: <https://docs.zephyrproject.org/latest/doxygen/html/group__wifi__mgmt.html>
- Nordic nRF7002 DK: <https://docs.zephyrproject.org/latest/boards/nordic/nrf7002dk/doc/index.html>
- ST X-NUCLEO-67W61M1 shield: <https://docs.zephyrproject.org/latest/boards/shields/x_nucleo_67w61m1/doc/index.html>
- Zephyr Devicetree bindings catalogue (including Wi-Fi radio bindings): <https://docs.zephyrproject.org/latest/build/dts/api/bindings.html>
- Espressif ESP-Hosted MCU Zephyr binding: <https://docs.zephyrproject.org/latest/build/dts/api/bindings/wifi/espressif%2Cesp-hosted-mcu.html>
- Espressif ESP-Hosted MCU transport/host guide: <https://github.com/espressif/esp-hosted-mcu/blob/main/docs/getting-started-mcu.md>
