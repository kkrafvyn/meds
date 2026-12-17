# MDP-OS — Medical Device Platform Operating System

**Version:** see `app/VERSION` (authoritative); upgrade work is in progress
**RTOS baseline:** Zephyr RTOS 4.5.0  
**Board matrix:** 74 selected Zephyr target configurations across 13 board/processor families  
**Breakdown:** 49 primary, 23 optional and 2 virtual targets  
**Status:** Frozen v3.10.0 baseline plus Phase 1 security APIs (identity, OTA lifecycle, keys) and scaffolding toward connectivity/AI/safety/profiles/production/qualification/4.0.0. Hardware secure boot, RF qualification, HIL, and medical certification remain incomplete and are not claimed.

Current upgrade: [pinned libraries and 78-product dependency coverage](libraries/README.md),
[MB01 engineering port](docs/boards/MB01_REVA1_ENGINEERING.md).
Use `scripts/build-current.ps1` to build this source tree; no device is flashed.
All 78 runtime contracts remain draft and operation-blocked pending exact
requirements, drivers and pipeline evidence.



## v3.14.0 — Wi-Fi provisioning and board security hooks

Adds board evidence provider hooks, Wi-Fi sealed-credential helpers, BLE privacy policy gates, Ethernet link supervisor stub, health POST/BIT readiness flags, and startup power-recovery/OTA/identity wiring. See `RELEASE_NOTES_v3.14.0.md`.

## v3.13.0 — Production readiness security block

Implements the gated production-readiness first block: baseline freeze, requirements/ADRs, secure device foundation, firmware lifecycle/anti-rollback policy, key/crypto services, plus scaffolding for later connectivity, AI, safety, profiles, production engineering, and qualification packs. See `RELEASE_NOTES_v3.13.0.md`, `docs/release/`, and `MDP_OS_PRODUCTION_READINESS_PLAN.txt`.

## v3.10.0 — Reliable storage and recovery

NVS records are committed before sequence checkpoints, startup reconciles records left by interrupted checkpoint writes, missing/corrupt checkpoints can be reconstructed from valid ring entries, and individual corrupt reads are isolated. Runtime storage diagnostics expose append/read/corruption/write counters. See `docs/STORAGE_RECOVERY_V3_10.md` and `RELEASE_NOTES_v3.10.0.md` for limitations and target-validation requirements.

## v3.9.0 — Configuration migration and recovery diagnostics

- Adds v1-to-v2 runtime configuration schema migration, committed through the atomic backend before activation.
- Reports whether configuration came from defaults, persisted storage, migration, or recovery from invalid data.
- Restores and persists bounded defaults after corrupt or invalid stored configuration; unsupported future schemas and backend I/O failures fail closed.

See `RELEASE_NOTES_v3.9.0.md`.

## v3.8.0 — Persistent calibration recovery

- Adds an optional Zephyr NVS calibration provider with bounded per-instance slots, dual-copy revisions and CRC-checked recovery.
- Registers the provider during startup only when the board-enabled NVS backend is configured.
- NVS remains opt-in and requires a board-validated `storage_partition`; no flash geometry or clinical calibration validity is assumed.

See `RELEASE_NOTES_v3.8.0.md` and `docs/PERSISTENT_CALIBRATION_V3_8.md`.

## v3.7.0 — Safety runtime and alarm/watchdog lifecycle integration

- Adds a periodic Zephyr safety thread that evaluates alarms and supervises the secondary alarm path.
- Connects completed main-loop heartbeats to the software safety registry and secondary alarm supervisor.
- Feeds an explicitly aliased hardware watchdog only while required application heartbeats remain healthy.
- Uses board-provided `mdp-fallback-alarm`, optional `mdp-alarm-feedback`, and `watchdog0` Devicetree aliases; no GPIO pins are guessed.
- This remains an engineering integration, not an independent safety controller or validated alarm system.

See `RELEASE_NOTES_v3.7.0.md` and `docs/SAFETY_RUNTIME_V3_7.md`.

## v3.3.0 — MAX30102 PPG FIFO streaming foundation

See `RELEASE_NOTES_v3.3.0.md` and `docs/acquisition/MAX30102_PPG_FIFO_STREAMING.md`.

## v3.2.0 — Zephyr DMA streaming adapter

- Adds an opt-in one-block peripheral-to-memory adapter over Zephyr's generic DMA API.
- Configures a bounded 16-bit transfer, starts DMA before enabling the peripheral request source, and publishes completed blocks through the v3.1.0 stream ownership manager.
- Adds explicit thread-context rearming, error reporting and recovery hooks.
- Requires a board provider to supply the real DMA request slot, peripheral register address, trigger implementation, hardware-captured first-sample timestamp and DMA-safe memory/cache policy.
- Does not configure ADC cadence, timer triggering, circular DMA or linked-list DMA. No board-specific DMA build or physical test is claimed.

See `RELEASE_NOTES_v3.2.0.md` and `docs/acquisition/ZEPHYR_DMA_STREAMING.md`.

## v2.8.0 — Medical acquisition foundations

- Adds versioned per-instance calibration records, CRC-32 integrity checks and an atomic persistence-provider contract.
- Adds bounded sample conversion with range checks, sequence-gap tracking and explicit lead-off, saturation and uncalibrated quality handling.
- ECG/PPG front-end drivers, acquisition timing, target-specific lead-off detection, signal-quality algorithms and concrete NVM provider remain product integrations. No clinical accuracy or hardware qualification is claimed.

See `RELEASE_NOTES_v2.8.0.md` and `docs/acquisition/`.

## v2.6.0 — PSA credential protection and MCUboot update integration

- Extends the PSA persistent AES-256-GCM key service with authenticated credential sealing/opening, fresh PSA-generated 96-bit nonces, 128-bit tags and optional AAD binding.
- Clears caller plaintext output on AEAD authentication failure and maps common PSA errors to errno-style results.
- Adds an opt-in `prj_security.conf` integration fragment and deployment guidance covering signing keys, MCUboot slots, image confirmation, anti-rollback requirements and power-failure recovery.
- Existing MCUboot wrapper remains a transition-request/confirmation adapter; signature verification is performed by MCUboot, not by the application.
- PSA protected-storage strength, secure boot chain, signing policy, monotonic anti-rollback counter and OTA authorization remain target/platform integrations. No target build, signing test, OTA transfer or hardware security validation was performed.

See `RELEASE_NOTES_v2.6.0.md` and `docs/security/PSA_CREDENTIALS_AND_SECURE_UPDATE.md`.

## v2.5.0 — BLE maintenance GATT and Wi-Fi reconnection

- Adds a native Zephyr Bluetooth LE peripheral GATT service with read/notify maintenance status requiring an encrypted link, connection tracking and connectable advertising. The service deliberately excludes patient measurements, identifiers and therapy/alarm controls.
- Adds a cooperative Wi-Fi reconnect supervisor with bounded exponential backoff and a product-provided protected credential callback; temporary credential buffers are wiped and are not retained by the supervisor.
- Adds optional `prj_ble.conf` and updates `prj_wifi.conf` for the reconnect worker.
- BLE controller/radio, pairing/bonding/privacy policy and exact board integration remain target-specific. Matter and Zigbee still require their upstream/vendor stacks; Thread remains a stack integration profile.
- No Zephyr target build, tests, flashing, radio/hardware validation or clinical qualification was performed for v2.5.0.

See `RELEASE_NOTES_v2.5.0.md` and `docs/connectivity/BLE_GATT_AND_WIFI_RECONNECT.md`.

## v2.4.0 — Communications and core services code increment

- Adds optional Zephyr NVS storage/configuration and persistent outbound telemetry queue.
- Adds at-least-once outbox replay, idempotency keys and cooperative reconnect/backoff supervisor.
- Adds Zephyr CAN 2.0 and transmit-only UART/RS-485 adapters.
- Adds static int8 dense inference backend, PSA persistent AES key helper, MCUboot transition wrapper, Zephyr watchdog and GPIO alarm-output adapters.
- Adds functional sensor measurement roles, calibration-valid checks and alarm/watchdog requirements to product profiles.
- External radio/protocol stacks, exact flash partitions, key custody, board-specific alarm/watchdog wiring and all Phase F verification remain outstanding.

See `RELEASE_NOTES_v2.4.0.md` and `docs/V2.4.0_CODE_IMPLEMENTATION.md`. No Zephyr build, tests, signing, flashing or physical/clinical validation was performed for v2.4.0.

## v2.2.0 — Sensor instances and extensible display/discovery foundations

- Supports multiple physical devices of the same sensor family using stable `instance_id` keys and instance-specific read/status/stream APIs.
- Adds board-owned read-only identity probe callbacks for SPI, I3C, UART, ADC, 1-Wire and custom buses. These callbacks are explicit adapters, not blind bus scans or built-in electrical drivers.
- Adds a versioned touch-calibration storage adapter. Calibration is only persistent when a product registers a real NVM implementation; RAM-only calibration is explicitly reported as non-persistent.
- Clarifies that each registered display has its own renderer/backend context. Product code must instantiate a separate LVGL context/renderer for each physical panel; raw frame fan-out does not scale or duplicate an LVGL application.
- Adds host regression tests for multi-instance sensors and bus-agnostic identity probes.

See `RELEASE_NOTES_v2.2.0.md` and `docs/V2.2.0_DISPLAY_SENSOR_FOUNDATION.md`. No new vendor DMA/GPU, physical SPI/I3C/UART/ADC/1-Wire driver, clinical acquisition path or safety qualification is claimed.

## v2.1.0 — Display reliability and calibrated waveform foundations

See `docs/screens/DISPLAY_REMEDIATION_V2_1.md` for new multi-display fan-out, explicit waveform calibration, DMA backend contracts and independent alarm output fault reporting.

## v2.0.0 — Multi-display, waveform and product UI foundations

- Added a multi-display registry with explicit per-display IDs, capability snapshots, independent blanking/brightness, rectangular writes, and routes for status, waveform, alarm, configuration and diagnostics views.
- Added explicit optional Zephyr chosen-node registration for `mdp-display-secondary`, `mdp-display-tertiary`, `mdp-display-alarm` and `mdp-display-configuration`. The board must define real display devices and drivers; no generic panel scan is attempted. The secondary route defaults to waveform, and the alarm chosen node defaults to alarm route.
- Added an optional board render backend for DMA/GPU blits, buffer/pitch alignment and cache-clean hooks. No MCU family is assumed to have an accelerator; a board/display provider must register and implement it.
- Added optional board-specific alarm presentation callback on the selected alarm display route. The LVGL primary overlay remains a secondary annunciator, and all registered displays can be woken while an alarm is active. These display functions are not a guaranteed safety alarm path.
- Added an allocation-free bounded waveform history for ECG I/II/III, PPG Red/IR, pleth, respiration and auxiliary channels, a software RGB565 renderer, and an LVGL chart page refreshed by a work item independent from acquisition threads.
- Added waveform channel, unit, sample rate and signal-quality labels. The current LVGL chart normalizes each snapshot for visualization and explicitly labels itself a normalized preview, not a calibrated diagnostic trace. The per-channel ring metadata also records timestamps, nominal sample period, sequence discontinuities and rolling-history state; a sample-rate change clears the prior history to avoid mixing timebases.
- Added range and optional Q16.16 affine touchscreen coordinate mapping, with coefficient bounds and non-degenerate matrix checks. Nine-point nonlinear mapping remains an external board calibration provider.
- Added compact, two-column and task-focused layout behavior and six machine-readable product layout templates: engineering, patient monitor, wearable, diagnostics, neonatal and infusion.
- Added GUI configuration/export for display routing, history, UI refresh interval, alarm presentation policy, display power policy, renderer/backend requests, touch calibration, product layout and accessibility settings.
- Added `mdp_ui_set_alarm_policy()` to control dedicated alarm route use and all-display wake behavior. The default wakes all registered displays and uses the dedicated route when provided.
- Added `CONFIG_MDP_UI_WAVEFORM_REFRESH_MS`; this controls UI refresh only and never changes sensor acquisition or alarm evaluation rates. Per-display power providers may also implement a controller-specific sleep/wake callback; the generic fallback is blanking only.
- Does not add a vendor-specific DMA/GPU driver, does not auto-discover arbitrary additional display controllers, does not make LVGL appear on every secondary display automatically, and does not establish clinically validated traces or alarms.
- The display power policy is opt-in at runtime and must be applied per display; the GUI exports policy values but does not dynamically push configuration into a running device.
- No full Zephyr target build, physical display/touch qualification, clinical waveform validation or human-factors study was performed for this source increment.

See `docs/screens/DISPLAY_SUPPORT.md` and `boards/display_panels/ui_profiles/` for implementation details and product layout templates.

## v1.7.0 — GPIO capabilities and pin multiplexing

- Added a bounded C pin manager with SoC pin descriptors, capability/restriction checks, exclusive pin claims and release APIs.
- Added the first SoC-level provider and machine-readable capability manifest for ESP32-S3. This is not yet a per-DevKit header pinout and does not establish support on the other 73 target configurations.
- Added configurator support for GPIO input/output/interrupt/wake, hardware I2C/SPI/UART/I2S/PWM/ADC/CAN/SDIO signal plans, GPIO-I2C, 1-Wire, experimental bit-banged SPI/UART/pulse interfaces, radio host buses, chip-select, reset/enable and RS-485 direction signals.
- Added local pin conflict checks, electrical-mode validation, restriction acknowledgement, pull-up/transceiver checks, profile export and GPIO-I2C/1-Wire overlay templates.
- Added `docs/GPIO_PINMUX.md` with electrical constraints, ESP32-S3 restrictions, API behavior and next implementation requirements.
- The pin manager reserves/validates assignments; it does not dynamically apply pinctrl. Board-specific Devicetree/pinctrl integration and hardware qualification remain pending.
- No Zephyr compile or physical GPIO/peripheral test was run for v1.7.0.

## v1.6.0 — Device Configurator and sensor discovery

- Adds a browser-based Device Configurator at `tools/configurator/index.html` for product profiles, sensor inventory, bus/address/pin planning, communication profiles, local validation and export.
- Adds a USB/UART serial diagnostics command (`mdp sensor scan`) that streams machine-readable sensor identity results to the GUI when built with `prj_configurator.conf`.
- Adds a read-only, allow-listed I2C identity-probe framework for selected sensors on the board's explicitly enabled `i2c0` controller.
- The GUI compares configured required/optional sensors with probe results, flagging missing required sensors and known-address mismatches while treating absent optional sensors as informational.
- Distinguishes present/ready, detected-but-unconfigured, driver fault, no response, identity mismatch and unavailable bus states.
- Exports a profile JSON file and an I2C Devicetree overlay template. The overlay must be reviewed against the exact board and breakout before building.
- Does not claim universal hot-plug discovery: I2C identity probes cover only listed sensor IDs; SPI, ADC, I2S, UART, GPIO and 1-Wire need their own board/protocol-specific discovery providers.
- Does not yet apply edited profiles directly to a running device; the configurator exports build-time artifacts and reads diagnostics.

## v1.2.0 highlights

- Expands the matrix from 60 to 74 target configurations with 14 additional targets.
- Adds ESP32-C61 DevKitC, ESP32-S3-BOX-3 and ESP32-P4X Function EV Board targets.
- Adds additional STM32 acquisition/control and low-power targets: NUCLEO-G491RE, NUCLEO-U545RE-Q and NUCLEO-WL33CC1.
- Adds Nordic nRF54LV10 DK and Seeed XIAO nRF54LM20A application/companion-core targets.
- Adds NXP FRDM-IMXRT1152 and dual-core FRDM-IMXRT700 targets.
- Tracks `build_mode` (`standard` or `sysbuild`) and upstream maintenance state per target.
- Keeps experimental, companion-core, low-memory and not-actively-maintained targets optional.
- Adds matrix checks for the expanded target set and core/build-mode distinctions.

## Sensor coverage expansion (v1.4.0)

The board adapter now has optional Zephyr Sensor API registrations for MAX30101, MAX30102, BME280, BME680, BMP390, DPS310, SHT4x, SHT3XD, HTS221, LIS2DH, ADXL345, ADXL355, LSM6DSL, ICM42688, MPU6050, BMG160, LPS22HH, BMI270, TMP112, MCP9808, ADT7420, MAX30210, MAX31875 and MAX31865 (for PT100/PT1000 RTDs). The current implementation exposes 24 optional sensor-family registrations (one registered instance per family ID). Each registration is enabled only when the product's Devicetree overlay defines the corresponding node label (`max30101_sensor`, `max30102_sensor`, `bme280_sensor`, and so on) and its node status is `okay`.

The shared adapter preserves fixed-point values and applies the documented pressure unit conversion from Zephyr's kPa channel to MDP pascals. Temperature, pressure, humidity and motion readings start with `MDP_QUALITY_UNKNOWN`. Device Tree nodes, bus wiring, addresses, power rails and interrupts remain product/board-specific; see `docs/SENSOR_FRAMEWORK.md` and `docs/DRIVER_INTEGRATION.md`.

These registrations are scalar/polling adapters. They do not replace interrupt/FIFO/DMA streaming drivers for ECG, PPG, acoustic signals or high-rate motion. AD8232 analog ECG front ends, PT100/PT1000 RTDs, MLX90614 and microphone/audio paths still require product-specific acquisition drivers and front-end circuitry.

## Wi-Fi radio expansion (v1.4.0)

MDP-OS now includes a radio-independent Wi-Fi manager over Zephyr's Wi-Fi network-management API. It can enumerate multiple Wi-Fi network interfaces, select an interface by Zephyr `net_if` index, submit station connect/disconnect requests for open, WPA2-PSK and WPA3-SAE networks, and query interface status. It does not store/log credentials. Connection completion is asynchronous and must be confirmed from status/events.

The Wi-Fi manager is a shared control API, not a driver for every module. A radio must have a Zephyr 4.5-compatible driver and the right board/SoC Devicetree, Kconfig and bus wiring. The candidate adapter list now covers integrated ESP32, ESP-Hosted and ESP-AT coprocessors, nRF7000/7001/7002 companions, ST67W611M1, Infineon AIROC, Inventek eS-WiFi, Atmel WINC1500, Silicon Labs SiWx91x, Realtek Ameba, Bouffalo, NXP Wi-Fi and simulation; see `docs/WIFI_ADAPTERS.md`; a Wi-Fi association is not the same as an authenticated TLS telemetry transport.

Use `app/prj_wifi.conf` as an optional networking configuration layer for a target that already has a supported radio driver. Do not add SSIDs, passphrases, certificates or private keys to source control. Provision credentials through a protected product-specific mechanism.

## Board support is not the same as hardware qualification

The matrix lists Zephyr board targets selected for MDP-OS porting. It does not state that an MDP-OS image has been cross-compiled, flashed, physically booted, sensor-tested, safety-tested or clinically validated on all listed targets. QEMU targets are virtual test environments, not physical boards. Dual-core companion targets are separate firmware images and are not full standalone MDP-OS devices. Some targets are different cores or boot configurations on the same physical board, so 74 target configurations are not 74 distinct physical boards.

See:
- `docs/CONFIGURATOR.md` — desktop setup, GUI workflow, serial diagnostics protocol and configuration export.
- `docs/GPIO_PINMUX.md` — GPIO alternate functions, GPIO-based buses, electrical requirements, pin claim API and board-specific limits.
- `docs/SENSOR_AUTODETECTION.md` — safe identity probing, fault classification and bus limitations.
- `docs/screens/DISPLAY_SUPPORT.md` — supported display classes, touch integration, board/shield setup and UI limits.

- `boards/board_matrix.json` — canonical board target list.
- `boards/board_matrix.csv` — spreadsheet-friendly export.
- `docs/boards/BOARD_SUPPORT_MATRIX.md` — board families, limits, build commands and qualification gates.
- `docs/boards/BOARD_PORTING_RULES.md` — porting rules and hardware safety boundaries.

## Selected target families

| Family | Selected examples |
|---|---|
| Espressif ESP32 | ESP32, ESP32-S3, ESP32-C3/C5/C6/C61, ESP32-H2, ESP32-P4/P4X, ESP32-S3-BOX-3 |
| STM32 | NUCLEO-F401/F446/F746/G474/G491/H563/H753/L4R5/U575/U545/WB55/WL33, B-U585, N657 |
| Nordic nRF | nRF52840, nRF5340, nRF54L15/LV10, nRF9160/9151, nRF7002, Thingy:53, XIAO nRF54LM20A |
| NXP | FRDM-MCXN947, FRDM-RW612, FRDM-IMXRT1152, FRDM-IMXRT700 |
| Arduino / Seeed | Nano RP2040 Connect, GIGA R1, Portenta H7, UNO R4, Nicla Sense ME, Nicla Vision, XIAO RP2350 |
| RP2040 / RP2350 | Raspberry Pi Pico, Pico 2 and alternate RP2350 M33/RISC-V targets |
| TI SimpleLink | CC1352P7 and CC2340R5 evaluation targets |
| Silicon Labs | xG24 Dev Kit |
| Infineon | PSoC Edge E84 AI Kit |
| Renesas | AI Kit RA8D1 |
| RISC-V | Sipeed M0S Dock and QEMU RISC-V32/64 |

The matrix defines 13 normalized vendor/processor families; the table above groups a few related categories for readability.

## v1.8.0 GPIO and pin-multiplexing update

The configurator now lists the canonical 74 Zephyr target configurations and provides built-in pin manifests for ESP32-S3 DevKitC PROCPU, STM32 NUCLEO-F446RE, Nordic nRF52840 DK, Raspberry Pi Pico RP2040 and NXP FRDM-MCXN947 CPU0. It supports JSON manifest import for other exact board targets, with `custom_unverified` profiles clearly marked. Planned interface modes include hardware I3C, QSPI, PDM, programmable I/O, Ethernet MAC signals and USB, in addition to GPIO, I2C, SPI, UART, I2S, ADC, PWM, CAN, SDIO, 1-Wire and radio host-bus control.

This is intentionally not ESP-only. The board matrix still spans 13 normalized vendor/processor families. However, matrix inclusion is not equivalent to a pin manifest: only these five exact board targets have built-in pin capability maps in v1.8.0. Additional STM32/Nordic variants, TI, Silicon Labs, Infineon, Renesas, Arduino/Seeed and RISC-V boards still require an exact-board manifest or a new provider. NXP MCXN947 CPU0 now has a partial documented provider; other NXP families and carrier variants still need their own maps. The configurator blocks unlisted pin assignments instead of guessing.


### Built-in cross-vendor pin maps

| Exact Zephyr target | Routing model | Source coverage |
|---|---|---|
| `esp32s3_devkitc/esp32s3/procpu` | ESP32 GPIO matrix | SoC capability map; module/DevKit exposure restrictions apply |
| `nucleo_f446re` | STM32 alternate function/pinctrl | Partial default route table; not a complete package AF database |
| `nrf52840dk/nrf52840` | Nordic PSEL | Capability baseline with board reservations; route choice remains peripheral-instance dependent |
| `rpi_pico/rp2040` | RP2040 function select + PIO | Documented default UART/I2C/SPI routes and PIO capability |
| `frdm_mcxn947/mcxn947/cpu0` | NXP IOMUX/pinctrl | Partial board-documented routes including I2C/I3C, UART, QSPI, SAI, Ethernet, CAN, SDIO, ADC/DAC and PWM |

The 74-target selector is broader than the built-in pin-map database. Targets without an exact built-in map must import a reviewed manifest for the exact SoC package, board revision and carrier. A family name alone is not enough to infer pin availability.

## Shared MDP-OS architecture

MDP-OS maintains the MDP-owned framework above upstream Zephyr: product profiles, sensor abstractions, normalized measurement types, waveform streaming, diagnostics, AI interfaces, storage, alarms, connectivity and security contracts. Each board/product combination receives a separately built firmware image; we do not assume one binary, pin map, sensor bus, AI model or MCU fits every product.

The generic board adapter discovers the chosen console and optional common GPIO resources. An application/product Device Tree overlay must explicitly define any additional resource aliases after the board's actual schematic and Device Tree have been checked. External sensor pins, I2C addresses, chip selects, IRQs, regulators and analog routes are never guessed.

## Build a single target

From an initialized Zephyr 4.5.0 workspace with the required SDK/toolchains installed:

```powershell
west build -p always -b esp32s3_devkitc/esp32s3/procpu applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b nucleo_u545re_q/stm32u545xx applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b frdm_imxrt700/mimxrt798s/cm33_cpu0 applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b esp32p4x_function_ev_board/esp32p4/lpcore --sysbuild applications/mdp-os/app -- -DMDP_PROFILE=reference
```

Use the exact target strings in `boards/board_matrix.json`. The `p01_sepsis` profile remains restricted to the ESP32-S3 DevKitC target because its sensor overlay is specific to that board and its research wiring; use `reference` for the broader build matrix.

## Build the board matrix

Windows PowerShell (primary targets by default):

```powershell
.\scripts\boards\build_matrix.ps1
```

Include optional and virtual targets explicitly:

```powershell
.\scripts\boards\build_matrix.ps1 -IncludeOptional -IncludeVirtual
```

Build one target by MDP ID or Zephyr target:

```powershell
.\scripts\boards\build_matrix.ps1 -Only esp32s3_devkitc_esp32s3_procpu
```

POSIX shell (primary targets by default):

```sh
./scripts/boards/build_matrix.sh
MDP_INCLUDE_OPTIONAL=1 MDP_INCLUDE_VIRTUAL=1 ./scripts/boards/build_matrix.sh
```

These scripts build only. They do not flash boards, alter bootloaders, provision security fuses, lock debug access or perform irreversible lifecycle operations. Sysbuild targets are passed `--sysbuild` according to the matrix.

## Host tests

With CMake, Ninja and a native C compiler:

```powershell
.\tests\host\run_host_tests.ps1
py -3.12 .\tests\host\test_board_matrix.py
```

Or:

```sh
cmake -S tests/host -B build/host -G Ninja
cmake --build build/host
ctest --test-dir build/host --output-on-failure
python3 tests/host/test_board_matrix.py
```

Host tests exercise MDP-owned pure-C logic and test-only Zephyr stubs. They do not replace Zephyr cross-builds or hardware testing.

## Outstanding qualification work

1. Install and pin the Zephyr 4.5.0 workspace, SDK and required architecture toolchains.
2. Run `west boards` in the exact checkout and confirm all selected identifiers exist.
3. Cross-compile primary targets first; build optional/sysbuild/virtual targets separately.
4. Resolve target-specific build errors and record compiler, Zephyr commit, board and configuration.
5. Flash and physically boot each physical board after confirming exact model/revision and runner.
6. Verify buses, DMA, timers, clocks, power, radio, memory and pin conflicts against the board schematic.
7. Add sensor overlays only after electrical and Device Tree review.
8. Run waveform, alarm, storage, AI, connectivity and security tests on each intended hardware profile.
9. Complete product-specific electrical safety, EMC, usability, clinical validation and regulatory work before any clinical deployment.

See `docs/IMPLEMENTATION_STATUS.md` and `docs/boards/BOARD_SUPPORT_MATRIX.md` for detailed status.


## Multi-protocol communications (v1.5.0)

MDP-OS now has a bounded multi-link manager and platform port contracts for Matter and Zigbee. The communication catalogue also covers Ethernet, BLE/Bluetooth Mesh, IEEE 802.15.4, Thread, cellular, LoRaWAN, USB CDC, UART/RS-232/RS-485, CAN/CAN-FD, NFC, UWB, sub-GHz and satellite-modem links. Application-protocol profiles include MQTT/MQTT-SN, CoAP/OSCORE, LwM2M, HTTPS, Modbus RTU/TCP, CANopen and time/service discovery.

See [`docs/COMMUNICATIONS.md`](docs/COMMUNICATIONS.md) and [`boards/communication_adapter_matrix.csv`](boards/communication_adapter_matrix.csv). Matter and Zigbee use external stack adapters; this release adds MDP interfaces, not the vendor stack binaries or RF qualification. The default Matter/Zigbee data APIs expose device-operational metadata only, never patient measurements or identifiers.



## v1.9.0 — Display, touch and local UI foundation

The v1.9.0 baseline added the Zephyr Display API adapter, Zephyr Input touch-event bridge, LVGL engineering status UI, display configuration page, board-aware panel catalog and display export plan. The v2.0.0 increment adds multi-display routing, waveform preview, alarm presentation hooks, touch affine calibration, per-display power policies and product layout templates. Clinical UI and hardware qualification remain future work.

Reference combinations include the documented nRF52840 DK + Adafruit ILI9341 touch shield and FRDM-K64F + SSD1306 shield. These examples demonstrate cross-vendor integration; they are not blanket display-support claims for every board in the 74-target matrix.

To enable display support, add `app/prj_display.conf` to the board build. Touch is separate and opt-in through `app/prj_display_touch.conf`. To enable the optional LVGL engineering UI, layer `app/prj_display_lvgl.conf`; the optional `app/prj_display_lvgl_touch.conf` adds LVGL pointer input only when the board defines a valid `zephyr,touch` chosen node. Exact board/shield Devicetree, pinctrl, display driver, touch driver and module integration remain required. No Zephyr cross-build or physical display/touch verification is claimed in this package.

### Display reliability follow-up (v2.1)

See `docs/screens/DISPLAY_REMEDIATION_V2_1.md` for multi-display fan-out, renderer/DMA
provider contracts, explicit engineering calibration for waveform rendering, independent
alarm-output fault reporting, touch-calibration persistence requirements and the remaining
board/product qualification checklist.

## Phase C–F development status

See [`docs/PHASE_C_D_E_F_STATUS.md`](docs/PHASE_C_D_E_F_STATUS.md) for the current communications, core-service, product-profile and final-verification status. The selectable product profiles are development declarations; they do not imply a completed medical device.


## v2.4.0 code increment

The current development increment adds optional Zephyr NVS persistence, persistent outbox replay, a cooperative reconnect supervisor, CAN/RS-485 adapters, a small int8 dense inference runtime, PSA persistent-key provisioning, MCUboot transition helpers, watchdog/alarm GPIO backends and product-neutral sensor-role/calibration gates. See `docs/V2.4.0_CODE_IMPLEMENTATION.md`. These additions are not a claim of complete vendor stacks, board qualification or medical-device readiness.


## v2.9.0 acquisition handoff additions
See `RELEASE_NOTES_v2.9.0.md` for the bounded sample queue and sensor freshness/sequence monitor. These components require target-provided synchronization and sampling drivers.


## v3.1.0 streaming acquisition foundation

The new `mdp_acquisition_stream` module provides two caller-owned `uint16_t` sample buffers, explicit DMA ownership states, sequence/timestamp metadata, overrun and gap accounting, and ISR-to-thread notification hooks. It defines a contract for hardware-specific backends; it does **not** itself implement peripheral DMA or hardware-triggered sampling. See `docs/acquisition/STREAMING_DMA_FRAMEWORK_V3_1.md` and `RELEASE_NOTES_v3.1.0.md` for constraints and integration requirements.
