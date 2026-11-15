# Changelog

## [3.14.0] - 2026-11-06
- Add board security evidence hooks/provider (fail-closed defaults; no Kconfig inference).
- Add Wi-Fi credential seal/open/wipe helpers and provisioning state tracking.
- Add BLE bonding/privacy policy gates and Ethernet link supervisor stub.
- Extend health POST/BIT with security/safety readiness flags; wire startup recovery checklist.

## [3.13.0] - 2026-11-06
- Freeze v3.10.0 baseline evidence, requirements register, release gates G1–G10, and ADRs 0001–0005.
- Add secure device foundation: identity provisioning, evidence provider, manufacturing policy, security event log.
- Add OTA lifecycle, manifest validation, interrupted-update recovery, and anti-rollback policy APIs.
- Add crypto service facade and key rotation/revocation registry with Phase 1 negative-test host harness.
- Scaffold connectivity manager, cellular modem stub, AI preprocess/deploy controls, safe-state/plausibility/power recovery.
- Extend product profile evidence framework; add rehab and hospital infrastructure profiles.
- Add provisioning/factory/trace/fleet stubs, qualification templates, artifact manifest script, and 4.0.0 release-conditions package.

## [3.10.0] - 2026-11-06
- Commit NVS event records before updating sequence checkpoints; reconcile interrupted commits at startup.
- Reconstruct sequence state from valid ring records if the checkpoint is missing or unreadable.
- Isolate corrupt historical records and expose storage diagnostics counters.
- Add regression coverage for corruption isolation and continued writes.

## [3.9.0] - 2026-11-06

- Added schema v1-to-v2 runtime configuration migration with atomic commit before activation.
- Added explicit configuration recovery status and startup diagnostics.
- Restores validated defaults after invalid/corrupt persisted configuration; future schemas and backend I/O failures fail closed.

## [3.8.0] - 2026-11-06

- Added optional NVS-backed calibration persistence with two revision slots per bounded device instance.
- Added envelope integrity checks and fallback to a previous valid revision.
- Integrated calibration provider registration into optional NVS startup.


## [3.7.0] - 2026-11-06

- Integrated a periodic safety runtime thread into the application lifecycle.
- Added main-loop heartbeat supervision, alarm evaluation and optional secondary GPIO alarm integration.
- Hardware watchdog feeding is permitted only after required software heartbeat checks pass.
- Board devices are discovered only through explicit Devicetree aliases; no pins are assigned by assumption.

## [3.6.0] - 2026-11-06
- Added Zephyr GPIO fallback alarm output and optional physical feedback adapter.

## [3.5.0] - 2026-11-06
- Added secondary alarm supervisor with heartbeat timeout, primary-output fault detection and latched recovery.

## [3.4.0] - 2026-11-06
- Added AD8232 analog ECG acquisition foundation with bounded ADC blocks and optional lead-off GPIO inputs.

## [3.3.0] - 2026-11-06
- Added bounded MAX30102 RED/IR FIFO streaming backend for P01.
- Preserved 18-bit optical samples and reported FIFO overflow.

## [3.2.0] - 2026-11-06
- Added opt-in Zephyr generic DMA streaming adapter with board-specific routing requirements.

## [3.1.0] - 2026-11-06
- Added fixed-memory streaming buffers, ownership states, sequence tracking and overrun accounting.



## v2.8.0 — Medical acquisition foundations

- Added versioned per-instance calibration records with schema, revision, rational scaling, offset, raw limits and CRC-32 integrity checks.
- Added an atomic calibration backend contract; persistence depends on a registered product provider.
- Added bounded acquisition conversion with sequence-gap tracking, lead-off/saturation rejection, uncalibrated rejection and physical-range checks.
- Added ECG/PPG hardware integration checklist and documentation of non-implemented target-specific responsibilities.
- No Zephyr target build, tests, hardware acquisition, clinical validation or regulatory qualification was performed.


## v2.6.0 — PSA credential protection and MCUboot update integration

- Added PSA AES-GCM credential seal/open APIs using a generated 96-bit nonce, 128-bit authentication tag and optional additional authenticated data.
- Added explicit buffer validation, error mapping, and plaintext-output clearing on authentication failure.
- Added an opt-in security configuration fragment and detailed secure-update deployment requirements and limitations.
- MCUboot signature verification, production boot chain, anti-rollback counter, key custody and hardware qualification remain platform responsibilities.
- No Zephyr builds, signing, OTA, power-failure or hardware security tests were run.


- Added MDP display service wrapping Zephyr display capabilities, blanking, brightness, contrast, orientation, pixel format and bounds-checked rectangular writes.
- Added Zephyr Input event bridge for touch state and callback delivery, preferring the `zephyr,touch` chosen device when defined.
- Made touchscreen support opt-in, separated display-only and touch configuration fragments, and added an optional LVGL pointer-input fragment for boards with an explicit chosen touchscreen.
- Enabled the Zephyr LVGL mutex for the optional workqueue-driven engineering UI.
- Added optional LVGL engineering status UI, isolated behind Kconfig options.
- Added configurator Screens & Touch page with panel presets, resolution/pixel format/orientation, backlight, power, touch controller, input transforms, runtime, framebuffer budget and display export plan.
- Added a panel compatibility matrix and cross-vendor screen integration documentation.
- One primary `zephyr,display` node is supported by this baseline; panel detection, multiple simultaneous displays and product-specific clinical UI require further implementation.
- No Zephyr target builds, flash, or physical panel/touch tests were run.

## v1.8.0 — Cross-vendor pin multiplexing and GPIO peripheral modes

- Expanded the pin planner from ESP32-S3-only behavior to the full 74-target board selector.
- Added built-in reference manifests for ESP32-S3 DevKitC PROCPU, STM32 NUCLEO-F446RE, Nordic nRF52840 DK, Raspberry Pi Pico RP2040 and NXP FRDM-MCXN947 CPU0.
- Added exact-board manifest import/export-template support for targets without built-in pin data; imported custom manifests are marked unverified until their source and board mapping are reviewed.
- Added pin planning modes for hardware I3C, QSPI, PDM, RP2040-style programmable I/O, Ethernet MAC signals and USB DM/DP in addition to GPIO, I2C, SPI, UART, I2S, ADC, PWM, CAN, SDIO, 1-Wire and radio host-bus control.
- Added peripheral-controller association and documented-route matching for fixed-route boards; dynamic PSEL routing remains a distinct Nordic-style model.
- Added generic manifest voltage checks and stopped displaying an ESP32-specific voltage warning on other MCU families.
- Added I3C external pull-up acknowledgement to the firmware pin-claim validation and completed RP2040 UART/I2C/SPI capability requirements for its documented default routes.
- Added an NXP FRDM-MCXN947 CPU0 pin capability provider and partial board pin manifest with documented Flexcomm UART/I2C, I3C1, FlexSPI, SAI/I2S, Ethernet MAC, FlexCAN, USDHC/SDIO, LPADC, DAC and FlexPWM routes.
- Added NXP pad-sharing restrictions for UART/DAC and SAI/PWM conflicts, based on the exact board pinctrl reference.
- Added board-manifest templates for NXP, STM32, Nordic, TI, Silicon Labs, Infineon, Renesas and RISC-V families.
- These are configuration/planning and source-level additions. Five exact-board pin profiles are built in; the other 69 target configurations require imported exact-board manifests or additional providers before pin assignments can be treated as board-specific. No Zephyr target builds or hardware verification were run for v1.8.0.

# Changelog

## [3.10.0] - 2026-11-06
- Commit NVS event records before updating sequence checkpoints; reconcile interrupted commits at startup.
- Reconstruct sequence state from valid ring records if the checkpoint is missing or unreadable.
- Isolate corrupt historical records and expose storage diagnostics counters.
- Add regression coverage for corruption isolation and continued writes.

## [3.8.0] - 2026-11-06

- Added optional NVS-backed calibration persistence with two revision slots per bounded device instance.
- Added envelope integrity checks and fallback to a previous valid revision.
- Integrated calibration provider registration into optional NVS startup.


## v1.7.0 — GPIO and pin multiplexing foundation

- Added bounded C pin capability registry and exclusive claim/release APIs.
- Added ESP32-S3 SoC-level pin capability provider and manifest with strap/debug/USB/console/flash/PSRAM cautions.
- Added GPIO-based protocol assignment planning for GPIO-I2C and 1-Wire, plus experimental software SPI/UART/pulse timing plans.
- Added hardware alternate-function planning for I2C, SPI, UART, I2S, ADC, PWM, CAN/TWAI and SDIO/SDMMC, plus radio host buses and external transceiver control.
- Added configurator pin validation, conflict checks, profile export and limited GPIO-I2C/1-Wire overlay templates.
- Clarified that Wi-Fi/BLE/Thread/Zigbee/Matter/NFC/UWB/cellular cannot be implemented by GPIO toggling alone; dedicated radio/PHY hardware and stacks are required.
- The manager reserves plans but does not dynamically program pinctrl. Other board-family manifests and board-specific pinctrl generation remain outstanding.
- No Zephyr target compile or hardware test was run for this source expansion.

## v1.6.0 — Device Configurator and sensor discovery

- Added a browser-based Device Configurator for sensor inventory, wiring/bus planning, communication selection, product profiles and local validation.
- Added profile JSON and I2C Devicetree overlay-template export.
- Added optional serial-shell command `mdp sensor scan` and machine-readable `MDP_JSON:` lines for USB/UART diagnostics.
- Added a read-only, board-allow-listed I2C sensor identity probe registry and detection status classifications.
- Added GUI-side checks that compare configured required/optional sensors with live discovery results and report missing required devices, address mismatches and unsupported discovery paths.
- Added sensor connection metadata (bus/controller name and address) to status records so an identified chip is not treated as configured merely because another instance of the same family is registered.
- Added optional `prj_configurator.conf` for serial-shell builds.
- No tests, Zephyr cross-builds or hardware scans were run for this source change.

## v1.5.0 — Multi-protocol communications foundation

- Added a bounded multi-link communication registry with link enumeration, lifecycle, send/status calls, receive delivery, frame-size enforcement and security capability checks.
- Added Matter C-port bridge contracts for ConnectedHomeIP platform integration, commissioning-window gating and non-clinical operational-status reporting.
- Added Zigbee C-port bridge contracts for external Zigbee stacks, network commissioning/leave, device role selection and non-clinical operational-status reporting.
- Added link profiles for Ethernet, BLE, Bluetooth Mesh, IEEE 802.15.4, Thread, cellular, LoRaWAN, USB CDC, UART, RS-232, RS-485, CAN, NFC, UWB, sub-GHz and satellite links.
- Added a communication adapter matrix, optional Kconfig profiles and integration/security guidance.
- Matter and Zigbee stack binaries, vendor drivers, board support and interoperability certification are not included or qualified by this release.

## 1.4.0 — Expanded sensor families and Wi-Fi radio catalogue

- Added optional Zephyr Sensor API registrations for ADT7420, HTS221, ICM42688, MPU6050, BMG160, DPS310, SHT3XD, ADXL345, MAX31875 and BME680.
- Increased the static sensor registry default to 24 devices to accommodate larger multi-sensor product designs.
- Expanded the Wi-Fi adapter catalogue to include nRF7000/nRF7001, Atmel WINC1500, Espressif ESP-AT, Infineon AIROC, Inventek eS-WiFi, Silicon Labs SiWx91x and generic NXP Wi-Fi binding paths.
- Kept adapter presence separate from MDP target-build, physical-radio and security qualification status.
- No host tests or Zephyr target builds were run; these remain deferred until the implementation batch is complete.

## 1.3.0 — Sensor and Wi-Fi expansion candidate

- Added optional Zephyr Sensor API registrations for MAX30101/MAX30102, BME280, BMP390, SHT4x, LIS2DH, ADXL355, LSM6DSL, LPS22HH, BMI270, TMP112, MCP9808, MAX30210 and MAX31865 (PT100/PT1000 RTD converter).
- Added a per-channel scale factor to the Zephyr sensor adapter and corrected pressure normalization from kPa to MDP pascals.
- Added a Zephyr Wi-Fi manager with multi-interface enumeration/selection, station connect/disconnect and interface status for open, WPA2-PSK and WPA3-SAE.
- Added Wi-Fi radio integration matrix covering native ESP32, nRF7002, ESP-Hosted MCU, ST67W611M1, Realtek Ameba, Bouffalo Wi-Fi, NXP RW612 and simulated radios.
- Added sensor and Wi-Fi integration documents and an optional Wi-Fi configuration fragment.
- No tests or Zephyr target builds were run for this change; validation remains deliberately deferred per the implementation-first workflow. No physical module has been qualified.

## 1.2.0 — Expanded multi-board catalogue

- Expanded the selected Zephyr board-target matrix from 60 to 74 target configurations across 13 normalized families.
- Added 14 target configurations: ESP32-C61, ESP32-S3-BOX-3, ESP32-P4X HP/LP cores, STM32 NUCLEO-G491RE/U545RE-Q/WL33CC1, Nordic nRF54LV10 and XIAO nRF54LM20A cores, and NXP FRDM-IMXRT1152/IMXRT700 cores.
- Added board-specific notes for low-memory, companion-core, limited-feature and no-active-maintainer targets.
- Extended `build_mode` handling and matrix integrity tests for additional sysbuild targets.
- Updated board documentation and Windows build instructions.
- Clarified again that matrix inclusion is not a build, boot, hardware or medical qualification result.


## 1.1.1 — Expanded multi-board target matrix

- Expanded the selected Zephyr target matrix from 20 to 22 entries.
- Added ESP32-P4 Function-EV-Board high-performance and separate low-power core targets.
- Normalized Nano RP2040 Connect, UNO R4 and Sipeed M0S Dock to fully qualified board/SoC targets in the matrix.
- Updated board matrix checks to require capabilities and an explicit MDP port-verification status.
- Clarified that board selection and host tests do not constitute Zephyr cross-build or hardware qualification.

## 1.1.0 — Multi-board support foundation

- Replaced the ESP32-S3-only board adapter with a generic Zephyr board adapter.
- Made console the only generic boot prerequisite; GPIO and I2C are optional, board-dependent resources.
- Added compile-time board-target identification.
- Added a machine-readable board matrix with 20 selected Zephyr targets across ESP32, STM32, Nordic nRF, RP2040, Arduino-form-factor and RISC-V families.
- Added explicit roles for primary hardware references, companion-core images and virtual QEMU targets.
- Added multi-board build scripts for PowerShell and POSIX shells. Scripts build only and do not flash.
- Added board-matrix validation and updated host tests.
- Clarified that upstream board availability does not imply MDP-OS cross-build, physical boot, sensor qualification or medical-device approval.

## 1.0.0 — Integration candidate

- Integrated board resource status, sensor registration, DSP primitives, core services, alarm/safety interfaces, AI contracts and connectivity/security contracts.
- Host tests use native C and test-only Zephyr stubs; target compilation and hardware verification remain separate gates.

## 0.9.0 — Connectivity and security contracts

- Added backend-neutral connectivity state machine and bounded RAM outbox with idempotency keys, publish attempts, acknowledgements, timeout retry and failed-message handling.
- Added transport policy requiring TLS, peer verification and client authentication; actual network adapter and credentials remain outstanding.
- Added security evidence assessment for secure boot, flash encryption, protected credentials, device identity, trusted RNG, debug lock, signed updates and rollback protection.
- Added host tests for connectivity and security policy.

## 0.8.0 — MDP-AI interfaces

- Added bounded model/backend registration, model identity/version/purpose, input schemas and range checks, output validation, confidence gating and inference time-budget reporting.
- Added research-only and invalid-result flags and fail-closed behavior for invalid model results or backend faults.
- Includes fake-backend host tests only; no production inference runtime or trained clinical model is bundled.

## 0.7.0 — Alarm and safety framework

- Added alarm registration, lifecycle, acknowledgement, policy-limited silence, latching and manual clear.
- Added board output callbacks and software heartbeat supervision.
- Physical alarm outputs, independent safety circuit and hardware watchdog integration remain outstanding.

## 0.6.0 — Core services foundation

- Added monotonic time, optional wall-clock synchronization, validated RAM configuration, CRC32 record API and health snapshots.
- Persistent flash backend, wear management and power-loss durability remain outstanding.

## 0.5.0 — DSP foundation

- Added allocation-free biquad filtering, DC tracking, peak detection and fixed-window statistics.
- Product-specific calibrated physiological algorithms remain outstanding.

## 0.4.0 — MAX30102 upstream-driver integration

- Added a P01 Device Tree overlay template and upstream Zephyr MAX30101/MAX30102 driver adapter for raw RED/IR readings.
- High-rate PPG streaming, SpO2 calculation and accuracy validation remain outstanding.

## 0.3.0 — ESP32-S3 board-support foundation

- Added initial resource inventory and an ESP32-S3 DevKitC P01 overlay template.
- The v1.1.0 generic board adapter supersedes the original ESP32-S3-only board probe.

## Validation note for 1.1.1

- Native host suite: 12/12 CTest targets passed.
- Static board-matrix validator: 22 targets across the original categories passed.
- No Zephyr cross-compilation was run in the authoring environment because `west`/Zephyr SDK were not installed. No physical boards were flashed or booted.

## Validation note for 1.2.0

- Board matrix JSON/CSV integrity: 74 target configurations across 13 families; 49 primary, 23 optional and 2 virtual; 58 hardware-reference, 14 companion-core and 2 virtual roles.
- Host regression suite: 12/12 CTest tests passed with native GCC.
- POSIX board matrix build-script syntax check passed. A mock-`west` invocation check exercised all 74 target command constructions and confirmed 4 `--sysbuild` commands.
- No Zephyr cross-compilation was run; no development board was flashed or physically booted.


## 2.0.0 — Multi-display, waveform and product UI foundations

- Multi-display registry and per-purpose display routing, with optional additional Zephyr chosen-node registration.
- Board-specific renderer/DMA/GPU extension hooks with explicit alignment and cache-maintenance contracts.
- Routed alarm display callback, all-display wake policy and LVGL top-layer alarm overlay as supplementary annunciation only.
- Bounded multi-channel waveform buffer, RGB565 software rendering and optional LVGL waveform page with deferred refresh.
- Range and Q16.16 affine touchscreen coordinate calibration.
- Product layout templates and accessibility settings; six JSON templates are marked engineering-only and unvalidated.
- Configurator now exports multiple display routing, waveform, alarm, power, render-backend, touch-calibration and accessibility settings.
- No vendor accelerator backend, full multi-display LVGL rendering stack, device-side JSON profile loader, Zephyr cross-build or physical/clinical validation is claimed.

### v2.0.0 display follow-through

- Waveform metadata now tracks a monotonic per-channel batch sequence, sequence discontinuities, sample period, last-sample timestamp and rolling-history state. A sample-rate change clears the old ring to avoid presenting mixed timebases as a uniform trace. These are display diagnostics only, not a complete acquisition integrity monitor.
- Added an optional per-display hardware sleep/wake callback to the render provider contract. The portable sleep fallback remains Zephyr display blanking; a panel-specific low-power command is only available when the exact board provider supplies it.
- Fixed display activity handling so every registered activity event resets the idle timer; configured touch wake now calls the optional panel wake provider, unblanks and restores active brightness.
- Affine touch coefficients are only validated when affine calibration is enabled, allowing disabled calibration profiles to retain empty coefficient fields.
- Updated implementation status and display support documentation to distinguish implemented interfaces from vendor providers and clinical/hardware verification that are still outstanding.

## v2.1.0 - Display reliability and calibrated waveform foundations

- Added multi-display frame fan-out while retaining per-display renderer/backend state.
- Tightened DMA/accelerated backend registration requirements for explicit buffer
  alignment and a real provider callback.
- Added explicit per-channel waveform engineering calibration records and a calibrated
  renderer that refuses uncalibrated data and does not auto-normalize traces.
- Exposed the most recent independent alarm output-driver error for supervisor handling.
- Added display remediation architecture, hardware integration contracts and qualification
  checklist. Vendor DMA/GPU drivers, calibration certification and clinical verification
  remain board/product-specific work.

## [2.2.0] - 2026-11-06

- Added independent physical sensor instance IDs and instance-addressed read/status/stream APIs.
- Added a bus-agnostic, read-only identity probe adapter contract for SPI, I3C, UART, ADC, 1-Wire and custom buses.
- Added versioned touch-calibration NVM adapter registration with explicit non-persistence reporting when no backend is installed.
- Added host tests for duplicate-family sensor instances and a generic SPI identity probe callback.
- Clarified that display backend contexts are per-display renderer isolation points and that raw frame fan-out does not perform scaling or UI duplication.
- No vendor-specific DMA/GPU or physical bus driver is claimed as qualified by this release.

## [2.3.0] - 2026-11-05

- Added optional persistent configuration backend registration, validated boot-time load, atomic-save-before-apply updates and rollback to the prior configuration revision.
- Added selectable development profile declarations for patient monitors, wearables, maternal/neonatal devices, portable diagnostics/digital stethoscopes, infusion/surgical support and home-care/emergency monitoring.
- Added a consolidated Phase C–F status document that explicitly separates common interfaces from actual vendor stack, hardware and product qualification.
- No new radio stacks, secure bootloader, signed OTA implementation, protected credential vault, AI runtime provider or independent hardware safety controller is claimed.
- No builds, broad tests, flashing, hardware or clinical verification were run for this increment.


## [2.4.0] - 2026-11-05

- Added optional Zephyr NVS persistent configuration, records and outbound queue.
- Added reconnect supervisor and durable at-least-once telemetry replay.
- Added Zephyr CAN 2.0 and transmit-only RS-485 adapters.
- Added bounded static int8 dense inference backend.
- Added PSA persistent AES key provisioning wrapper and MCUboot transition helpers.
- Added Zephyr watchdog and GPIO alarm output adapters.
- Added measurement-role and calibration gates to product profiles.
- No target build, tests, signing, flashing or physical verification claimed.

## v3.0.0 — Product integration candidate foundations
- Added a synchronous Zephyr ADC block-acquisition adapter with caller-owned bounded buffers, channel setup, configurable resolution and explicit driver-error propagation.
- Registered the ADC adapter in the application build source list.
- The adapter exposes raw ADC codes only; it does not provide a guaranteed sampling rate, DMA path, analog front end, calibration, filtering or medical interpretation.


## v3.1.0 — Streaming acquisition and DMA foundations
- Added a fixed-memory double-buffer stream manager with explicit buffer ownership transitions.
- Added backend start/stop/recovery contract, ISR completion handoff, sequence/timestamp metadata and ready notification hooks.
- Added sequence-gap, partial-block and overrun reporting; saturating counters; alignment validation and post-DMA cache invalidation hook.
- Added acquisition streaming integration documentation.
- This is not a vendor DMA driver or hardware-trigger implementation; concrete SoC backends and physical timing validation remain outstanding.


## v3.2.0 — Zephyr DMA streaming adapter

- Added an opt-in Zephyr generic DMA API adapter for bounded 16-bit peripheral-to-memory blocks.
- Added DMA-before-trigger ordering, completion-to-stream handoff, explicit thread-context rearming, error reporting and recovery hooks.
- Added `prj_dma_stream.conf` and board-provider integration requirements.
- The adapter does not select a vendor DMA request slot or configure ADC/timer trigger cadence; no board build or physical DMA validation is claimed.

## [3.4.0] - AD8232 ECG acquisition foundation
- Added bounded Zephyr ADC block acquisition for the AD8232 analog output.
- Added optional lead-off GPIO reporting, ADC rail detection, sequence metadata and estimated timestamps.
- Documented that sample interval support/timing is ADC-driver dependent and that DMA/hardware triggering are not implied.
- Deferred exact P01 ECG pin assignments pending confirmed carrier wiring.

## 3.5.0
- Added latched secondary alarm-path supervision for heartbeat, primary-output
  error, and optional physical feedback failure.
- Added explicit recovery and board integration contract. No board pin mapping
  or independent hardware controller is claimed.

## 3.6.0
- Added Zephyr GPIO fallback alarm output adapter and optional physical
  healthy-feedback input, without assigning unverified board pins.

