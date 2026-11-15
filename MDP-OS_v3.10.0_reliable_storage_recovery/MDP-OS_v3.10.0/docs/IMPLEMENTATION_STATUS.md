# MDP-OS implementation status — v2.5.0 (v2.4.0 baseline plus v2.5.0 additions)

## Current v2.4.0 additions

- Optional Zephyr NVS backend for persistent configuration, CRC-protected records and a persistent telemetry outbox.
- Cooperative connectivity supervisor; Zephyr CAN 2.0 and transmit-only RS-485 adapters.
- Static int8 dense TinyML inference backend; PSA persistent AES key helper; MCUboot upgrade/confirm wrapper.
- Zephyr watchdog binding, GPIO alarm output adapter, and product measurement-role/calibration gates.
- No Zephyr compilation, tests, firmware signing, flashing, physical testing or clinical validation is claimed for this release.

See `docs/V2.4.0_CODE_IMPLEMENTATION.md` and `docs/PHASE_C_D_E_F_STATUS.md` for limitations and remaining integrations.


## Newly implemented foundations

| Area | Source status | Remaining evidence/work |
|---|---|---|
| Same-family sensor instances | Stable `instance_id`; multiple same-family registrations; instance-specific read/status/stream APIs | Convert every board driver registration to stable IDs; verify concurrent real sensors and bus arbitration |
| Bus identity probe contract | Callback-driven allow-listed probes for SPI, I3C, UART, ADC, 1-Wire and custom buses | Actual board-specific transactions, electrical diagnostics, safe isolation, and supported sensor ID tables are still required |
| Touch calibration persistence | Versioned NVM adapter interface with load/save and explicit missing-backend error | Register a real flash/NVS backend; add atomicity/CRC, migration and power-loss testing |
| Per-display renderer isolation | Backend descriptor and opaque context are per registered display; supports independent provider-owned renderers | Instantiate separate LVGL contexts/layouts, allocate separate buffers and workers, and qualify concurrency per board |

Host verification: `tests/host/run_sensor_manager_tests.sh` passes, including new multi-instance and bus-agnostic probe tests. The tests use host stubs and callback fakes; they are not physical hardware qualification or a Zephyr board cross-build.

## v1.8.0 — Cross-vendor GPIO/pinmux planner

| Area | Source status | Verification status | Remaining work |
|---|---|---|---|
| Board selector | Lists all 74 canonical Zephyr board target configurations | Board matrix source reused; no target build | Validate every build target in the pinned Zephyr workspace |
| Built-in pin manifests/providers | ESP32-S3 DevKitC PROCPU; STM32 NUCLEO-F446RE (partial defaults); Nordic nRF52840 DK (PSEL capability baseline); Raspberry Pi Pico RP2040 (documented default routes); NXP FRDM-MCXN947 CPU0 (partial pinctrl routes) | Source/documentation references only; no per-board electrical or physical qualification | Add further STM32/Nordic/NXP targets, TI, Silicon Labs, Infineon, Renesas, Arduino/Seeed and other exact board/module manifests |
| Manifest import | GUI accepts schema v1 JSON for the currently selected exact board target; custom manifests are labelled unverified | Not browser-tested in this change | Add signed manifests, schema migration, device-side manifest validation and provider generation |
| NXP FRDM-MCXN947 CPU0 provider | 45 pad descriptors and 53 route descriptors for documented Flexcomm UART/I2C, I3C1, FlexSPI, SAI, Ethernet MAC, CAN, USDHC, LPADC, DAC and FlexPWM paths | Source derived from Zephyr 4.5.0 pinctrl and board documentation; not cross-built or electrically qualified | Confirm routes against exact board revision, run target build, validate peripheral clocks/DMA and external PHY/power requirements |
| Peripheral pin planning | GPIO, I2C/I3C, SPI/QSPI, UART, I2S/PDM, ADC/DAC/PWM, CAN, SDIO, PIO, Ethernet MAC, USB, 1-Wire, external radio host buses and transceiver controls | Planner-level capability/route checks only | Generate and review Zephyr pinctrl/devicetree groups, clocks, DMA and peripheral instance constraints |
| Fixed and dynamic routing | Documented default routes for Pico and partial NUCLEO-F446RE; dynamic PSEL baseline for nRF52840; ESP32 GPIO-matrix baseline | Not compiled or exercised | Confirm exact board pinout/package and runtime mux conflicts per target |
| GPIO firmware manager | Bounded pin/route registry and claim validation; I3C external pull-up acknowledgement; RP2040 common peripheral caps included | No host suite or Zephyr build run for this change | Add descriptor enumeration, resource arbiter integration and controlled apply/rollback |

The 74-target selector is not a claim that all 74 boards have verified pin maps. Five exact board profiles are built into this version; the other target configurations require exact-board manifests. Imported GUI manifests are planning metadata and are not yet compiled into a firmware provider automatically.

# MDP-OS implementation status — v1.8.0 development candidate

This status separates source implementation, host tests, Zephyr target compilation and physical hardware qualification.

| Area | Source status | Verification status | Remaining work |
|---|---|---|---|
| Common MDP framework | Present | Host tests pass in prior baseline | Target build and runtime verification |
| Generic Zephyr board adapter | Present | Host adapter test passed in prior baseline | Compile and boot each selected target |
| Board matrix | 74 target configurations across 13 families | JSON/CSV integrity test passes | Validate every target in pinned Zephyr 4.5.0 workspace and compile |
| Board build scripts | Standard and sysbuild target support added | POSIX syntax check passed; mock-`west` argument-generation check passed for all 74 entries including 4 sysbuild entries | Run on Windows/PowerShell and Linux with the pinned Zephyr workspace; resolve any target build failures |
| ESP32-S3 | Existing P01 overlay/profile | Host-side tests only | Physical DevKitC build, boot, bus and sensor validation |
| Other Espressif | ESP32, C3, C5, C6, C61, H2, P4, P4X and S3-BOX-3 target entries | Not cross-built | Target build, memory/security/radio and physical tests |
| STM32 | F401, F446, F746, G474, G491, H563, H753, L4R5, U545, U575, U585, WB55, WL33 and N657 entries | Not cross-built | Compile per target; verify flash/debug, ADC/DMA, security and special boot paths; WL33 peripheral support is limited upstream |
| Nordic nRF | nRF52840, nRF5340, Audio DK, nRF54L15/LV10, XIAO nRF54LM20A, nRF9160, nRF9151, Thingy:53 and nRF7002 entries | Not cross-built | Target builds, BLE/LTE/Wi-Fi/IPC/TrustZone and secure/non-secure image validation; XIAO nRF54LM20A has no active upstream maintainer |
| NXP | FRDM-MCXN947, FRDM-RW612, FRDM-IMXRT1152 and FRDM-IMXRT700 entries | Not cross-built | Target builds, dual-core/IPC, external memory, audio and radio/peripheral validation; RT700 DSP cores are not supported by the current board port |
| Arduino / Seeed | Nano Connect, GIGA, Portenta, UNO R4, Nicla Sense ME, Nicla Vision, XIAO RP2350 entries | Not cross-built | Core-specific builds, board module drivers and power/peripheral tests |
| TI / Silicon Labs | CC1352P7, CC2340R5 and xG24 entries | Not cross-built | Validate maintenance/toolchain/blobs, radio, debug and peripheral integration |
| Infineon / Renesas | PSoC Edge E84 and RA8D1 AI Kit entries | Not cross-built | Sysbuild, boot flow, NPU/runtime and external memory/AI profiling |
| Virtual testing | QEMU RISC-V32/64 | Matrix syntax checked | QEMU application runtime and CI integration |
| Sensor integration | Optional scalar adapters/registrations for 24 families: MAX30101/02, BME280/BME680, BMP390, DPS310, SHT4x/SHT3XD, HTS221, LIS2DH, ADXL345/ADXL355, LSM6DSL, ICM42688, MPU6050, BMG160, LPS22HH, BMI270, TMP112, MCP9808, ADT7420, MAX30210/MAX31875 and MAX31865; pressure unit conversion added | Not built or tested for this change | Per-target Zephyr builds, real overlay/bus integration, high-rate FIFO/IRQ/DMA streams, analog ECG and acoustic drivers, calibration and product qualification |
| DSP | General primitives present in prior baseline | Host tests passed in prior baseline | Product-specific filters and reference verification |
| Core services | Time, config, record API and health snapshot present in prior baseline | Host tests passed with fakes | Real RTC, flash backend, wear and power-loss tests |
| Alarm/safety | Software lifecycle and heartbeat contracts present | Host tests passed in prior baseline | Independent hardware alarm path, WDT, fault injection and safety testing |
| MDP-AI | Model/backend interfaces present | Host fake-backend tests passed in prior baseline | Actual runtime, models, preprocessing, target profiling and validation |
| Connectivity/security | Existing state/outbox/policy contracts plus generic Zephyr Wi-Fi manager, multi-interface enumeration/selection and station connect/disconnect/status API | Not built or tested for this change; no radio attached | Per-radio Zephyr builds, bus/device-tree integration, association/event handling, DHCP/IP, TLS transport, credential provisioning, hardware security and persistent outbox |
| Wi-Fi radio catalogue | ESP32 native, nRF7000/7001/7002, ESP-Hosted MCU, ESP-AT, ST67W611M1, Atmel WINC1500, Infineon AIROC, Inventek eS-WiFi, Silicon Labs SiWx91x, Realtek Ameba, Bouffalo, NXP and Zephyr simulation paths documented | Upstream binding/catalogue references only; no MDP target build | Confirm each exact module, firmware revision, bus, board target and driver Kconfig in pinned Zephyr 4.5.0 checkout |

## Board matrix v1.2.0

The canonical list is `boards/board_matrix.json`; the CSV export is `boards/board_matrix.csv`. The matrix contains 74 Zephyr target configurations: 49 primary, 23 optional and 2 virtual. Of these, 58 are hardware-reference configurations, 14 are companion-core images and 2 are QEMU virtual targets. Multiple configurations may refer to the same physical development board.

The matrix includes per-target `build_mode` (`standard` or `sysbuild`) and an upstream-maintenance annotation. New entries added in v1.2.0 were checked against Zephyr 4.5.0 board documentation. The pre-existing v1.1.1 rows are marked `not_rechecked_in_v1_2` for the upstream-maintenance field rather than carrying an unverified assertion.


## v1.4.0 sensor and Wi-Fi source changes

- Sensor registration descriptors are optional and selected only by product Devicetree node labels. The list is in `docs/SENSOR_SUPPORT_MATRIX.csv`; the optional registry now defaults to 24 entries. The current registry uses one descriptor per sensor family ID, so multiple physical instances of the same family still need an instance-ID extension.
- The common scalar sensor adapter maps temperature, pressure, humidity, acceleration and gyro channels. The pressure mapping converts Zephyr's kPa representation to MDP pascals.
- `MDP_QUALITY_UNKNOWN` remains the initial quality for all raw driver readings. No clinical algorithm, calibration or SpO₂ accuracy is included.
- The Wi-Fi manager is implemented over Zephyr network management and enumerates multiple Wi-Fi `net_if` instances. `boards/wifi_adapter_matrix.csv` and `docs/WIFI_ADAPTERS.md` enumerate integrated and coprocessor radios including Nordic nRF7000/7001/7002, Atmel WINC1500, Espressif ESP-AT and ESP-Hosted, Infineon AIROC, Inventek eS-WiFi, Silicon Labs SiWx91x, ST67W611M1, Realtek, Bouffalo and NXP.
- A Wi-Fi manager API is not a radio driver. Each adapter still requires a working Zephyr driver, bus and Devicetree configuration.
- Tests and target builds were intentionally not run for this code expansion. The previous v1.2.0 baseline's validation results do not validate these new source changes.

## Immediate execution order

1. Confirm the Zephyr 4.5.0 workspace and installed SDK/toolchains.
2. Run `west boards` and confirm the selected board identifiers exist in the exact checkout.
3. Run `scripts/boards/build_matrix.ps1` for primary targets.
4. Run optional and virtual builds separately; sysbuild entries must invoke `--sysbuild`.
5. Fix compilation errors one target at a time and record compiler, SDK, Zephyr commit, board and build configuration.
6. Flash/boot each physical board individually after confirming the exact model, revision and debug runner.
7. Verify the console, GPIO, I2C/SPI, ADC/DMA/timers, flash, radio, clocks and power behavior.
8. Create sensor overlays only from verified schematic and Device Tree information.
9. Run product-specific waveform, alarm, storage, AI, connectivity and security tests on target hardware.
10. Complete product-specific electrical safety, EMC, usability, clinical validation and regulatory work before clinical use.

## Current validation evidence

- Board matrix JSON/CSV integrity: 74 target configurations, 13 families, 49 primary / 23 optional / 2 virtual; 58 hardware-reference / 14 companion-core / 2 virtual roles.
- New v1.2.0 targets add 4 sysbuild entries overall: ESP32-P4X low-power core, nRF54LV10 FLPR, nRF54L15 FLPR and PSoC Edge CM55.
- New board matrix test: verifies schema, duplicate IDs/targets, target coverage, sysbuild markers, tier/role counts and JSON/CSV consistency.

## Not yet proven

No Zephyr 4.5.0 cross-build was performed for the v1.3.0/v1.4.0 sensor/Wi-Fi additions. The prior v1.2.0 baseline results do not apply to this new source. No board was flashed or physically booted. No MCU peripheral, sensor, radio, secure boot, flash encryption, alarm hardware, AI inference, clinical algorithm or medical electrical safety characteristic is qualified by this package. Upstream support is not equivalent to MDP-OS compatibility until the target build and hardware qualification gates pass.


## v1.6.0 configuration GUI and sensor discovery additions

| Area | Source status | Verification status | Remaining work |
|---|---|---|---|
| Device Configurator | Browser GUI for sensor/profile/communication setup, bus/controller/pin planning, local checks, configured-required-sensor vs discovery comparison, JSON export and I2C overlay templates | JavaScript syntax checked; no firmware connection or hardware verification | Device-side profile apply, persistent storage/rollback, signed desktop packaging, broader board pin databases and full configuration schema integration |
| Serial diagnostics bridge | Optional Zephyr shell command `mdp sensor scan` emits `MDP_JSON:` result lines | Not built or exercised on target | Validate UART/USB CDC backend per board and add command authentication/access control for production |
| Sensor auto-detection | Read-only allow-listed I2C identity probes on enabled `i2c0` for MAX30102, BME280, LIS2DH, LSM6DSL, ADXL345 and HTS221 | Not built or tested | Add I2C controllers beyond `i2c0`, other validated sensor IDs, SPI ID probes, I3C enumeration and protocol-specific UART/1-Wire providers |
| Wrong-connection diagnostics | Distinguishes non-response, identity mismatch, bus unavailable, chip detected but driver unconfigured, and driver fault | Source only; no electrical fault injection | Add bus-line diagnostics where hardware allows, sensor power/rail checks, periodic link-loss detection, more precise per-board error maps |
| Sensor instance model | Sensor status now carries bus name/address so detection checks the physical configured address | Not tested | Replace family-only sensor lookup with stable per-instance IDs to support multiple sensors of the same model independently |

## v1.5.0 communication additions

| Area | Source status | Remaining work |
|---|---|---|
| Generic multi-link registry | Implemented in MDP source (register/list/start/stop/send/status/RX callback) | Driver adapters, target builds, queueing/backpressure and link fault-recovery qualification |
| Matter | MDP C port bridge and operational-status API added | Integrate ConnectedHomeIP platform/C++ bridge, fabric credentials, DNS-SD, commissioning and per-board transport; interoperability/certification |
| Zigbee | MDP C port bridge added | Integrate selected vendor stack (ZBOSS/EmberZNet/TI Z-Stack/ESP Zigbee), ZCL endpoints/clusters, secure join and per-board driver |
| Thread / IEEE 802.15.4 | Link profile and documented integration path | Select Zephyr OpenThread build, radio, border-router plan and RF coexistence tests |
| BLE / BLE Mesh, Ethernet, cellular, LoRaWAN, USB, serial, CAN, NFC, UWB, sub-GHz, satellite | Link types/capability framework and matrix added | Implement/qualify target-specific link adapters and protocol stacks |
| MQTT, MQTT-SN, CoAP/OSCORE, LwM2M, HTTPS, Modbus, CANopen | Protocol profiles documented | Add product-specific protocol backends, object/cluster models, credential lifecycle and integration tests |

**Important:** v1.5.0 adds reusable MDP interfaces and stack integration points. It does not include vendor Matter/Zigbee stack binaries, prove a specific radio/board combination, or claim Matter/Zigbee interoperability certification. General IP transport support does not make a clinical data path approved. The default Matter/Zigbee status APIs intentionally exclude patient identifiers, vital signs, waveform data and diagnoses.



## v1.6.0 verification and limitations

- Browser configurator script passes a JavaScript syntax check. No full browser workflow test has been run.
- No Zephyr compile, shell run, physical I2C scan or electrical fault-injection test has been run for v1.6.0.
- The current safe I2C probe provider is registered only for `i2c0` and six sensor families. It is not universal sensor plug-and-play.
- The configurator exports build-time profile JSON and Devicetree overlay templates; it does not apply configuration directly to a running target. Its local profile comparison can report a missing required sensor or a known device at a different address, but only for the six current `i2c0` identity-probe families; other buses/families are explicitly marked for manual verification.
- A no-response result reports likely causes; it cannot uniquely diagnose swapped SDA/SCL, missing supply, a wrong address, broken solder joint or damaged module without additional board-level measurements.


## v1.7.0 GPIO/pin multiplexing additions

| Area | Source status | Verification status | Remaining work |
|---|---|---|---|
| Pin capability manager | Bounded registry, claim/release, capability checks, restriction acknowledgement, external pull-up and experimental-function gates | Source review and configurator JavaScript syntax check only; no Zephyr build or target execution | Integrate into per-board pinctrl generation and verify thread/API behavior on target |
| ESP32-S3 pin provider | SoC-level list of 45 GPIO pads with ADC/RTC and peripheral-route capability metadata; strap, USB/JTAG, console, flash/PSRAM cautions | JSON structure and source inspection only; not a board-header or module-level electrical verification | Freeze exact module/DevKit revision and validate exported pins and peripheral routing against schematic |
| GPIO communication plans | Hardware I2C/SPI/UART/I2S/PWM/ADC/CAN/SDIO; GPIO-I2C, 1-Wire; experimental GPIO SPI/UART/pulse timing; radio host-bus and transceiver control plans | Configurator local validation and profile export only; no generated overlay was built | Implement selected interfaces, verify Zephyr bindings, clock/stretching, electrical timing and fault behavior |
| Configurator pin planner | GPIO & pin-mux page, capability selection, duplicate-claim checks, electrical mode validation, restriction/pull-up/transceiver acknowledgements, JSON export and GPIO-I2C/1-Wire template export | JavaScript syntax check only; no browser workflow or connected hardware test | Board-specific manifests, full pinctrl overlay generation and controlled profile apply/rollback |

The pin manager is a planner/claim registry: it does not dynamically program pin mux or peripheral hardware. GPIO bit-banging is experimental where indicated and must not be used for high-rate physiological sampling or safety-critical timing. GPIOs do not replace dedicated RF, modem, PHY or transceiver hardware.


## Next recommended implementation sequence after v1.7.0

1. Freeze the exact first reference hardware: ESP32-S3 module SKU, DevKit revision, schematic, sensor breakouts, power rails, and intended connector/header mapping. Without this, GPIO availability and pinctrl overlays cannot be made reliable.
2. Convert the ESP32-S3 SoC capability baseline into a board/module pin manifest and verify every exposed header pin, strapping constraint, flash/PSRAM conflict, USB/JTAG and console use.
3. Add the next real board provider (recommended: one specific STM32 board) and generate reviewed pinctrl/Devicetree overlays for only its supported interfaces.
4. Implement actual GPIO-I2C and 1-Wire Zephyr instances required by the chosen sensors; add bus recovery, timeout, stuck-line and power-cycle diagnostics.
5. Implement timer/capture/DMA waveform acquisition for ECG/PPG and required motion/audio paths using dedicated hardware peripherals, not software bit-banging.
6. Connect the pin planner to signed/persistent device profiles with schema validation, rollback and role-based authorization.
7. Finish the selected first product vertical slice: sensor acquisition, signal quality, local alarms, persistent storage, secure connectivity and offline operation.
8. Only after implementation: run the target build matrix, bench bring-up, electrical fault injection, sensor reference measurements, radio coexistence, EMC/electrical safety and product risk verification.


## Display / local UI — v2.0.0

| Capability | Source status | Verification / remaining work |
|---|---|---|
| Zephyr Display API adapter | Implemented for primary `zephyr,display` | Cross-build and exact panel hardware verification pending |
| Multi-display registry | Static registry with independent device IDs, capability snapshots, brightness/blanking and rectangular writes; configured maximum 1–8 (default 5) | Register exact additional Zephyr devices and validate concurrent panel operation per board |
| Display routing | Status, waveform, alarm, configuration and debug routes; optional chosen nodes for secondary, tertiary, alarm and configuration displays | A route selects one target; LVGL does not automatically mirror or instantiate an independent UI on every panel |
| Render/DMA provider contract | Per-display write/alarm/power hooks, alignment checks and cache-clean callback contract | No vendor-specific DMA/GPU backend included; provider and cache/tearing/lifetime validation are per controller |
| Waveform history | Bounded per-channel rings for ECG I/II/III, PPG red/IR, pleth, respiration and auxiliary; records sample rate, timestamps, sequence gaps, min/max and rolling-history state | Data ingestion, acquisition timing, loss detection and clinical scale require signal-source and hardware verification |
| Waveform UI | Optional LVGL chart page refreshed from a work item; labels channel, units, quality, rate and sequence gaps | Normalized preview only, not calibrated diagnostic traces; validate timebase, gain, sweep, lead labels and dropped-sample behavior |
| Alarm presentation | LVGL top-layer overlay, textual priority/code, optional dedicated alarm renderer callback and display-wake request | Best-effort screen annunciation only; independent alarm hardware/state machine is mandatory where risk controls require it; visibility is not guaranteed |
| Touch input and calibration | Zephyr Input bridge with explicit `zephyr,touch` preference, range/swap/invert and optional Q16.16 affine transform | Validate calibration against a known grid and qualify exact touch controller, IRQ, disconnection and multiple input-device behavior |
| Display power | Per-display idle dim/sleep worker, alarm override, touch activity and optional hardware sleep/wake provider hook | Portable fallback is display blanking; actual panel/controller low-power support depends on a registered provider and panel driver |
| Product UI/accessibility | Six engineering template profiles; compact/two-column layouts; high contrast, text scaling, reduced-motion intent, color-independent labels and minimum touch-target controls | Templates remain unvalidated. Complete screen-reader/focus/localization/usability and IEC 62366-1/risk-related work for intended product |
| Configurator | Export for display routes, waveform, alarm, power, render backend, touch calibration, product layout and accessibility | Export is a build-time plan; device-side authenticated profile loader and physical/browser workflow validation remain outstanding |

**Important:** Zephyr display API availability does not establish support for every panel or board. Additional devices require exact enabled display drivers, Devicetree, pinctrl, bus, power and input configurations. The multi-display registry routes independent display devices, but a second LVGL application or mirrored screen requires an explicit display renderer/provider. Software alarm presentation is not a guaranteed safety output. No clinical trace, alarm system, panel/accelerator or human-factors validation is claimed in this source increment.

**Important:** panel binding availability is not equivalent to MDP-OS support on every target. The upstream examples document nRF52840 DK + Adafruit 2.8-inch touch shield and FRDM-K64F + SSD1306 generic shield; exact board, shield, touch revision, pinctrl, power and driver settings remain mandatory.


## v2.4.0 implementation increment

See `docs/V2.4.0_CODE_IMPLEMENTATION.md` and `docs/PHASE_C_D_E_F_STATUS.md` for new NVS persistence, outbox replay, connectivity supervision, CAN/RS-485 adapters, int8 dense inference, PSA key provisioning, MCUboot wrappers, watchdog/alarm GPIO adapters and product measurement-role gates. Hardware-specific stacks and Phase F verification remain outstanding.


## v2.5.0 source additions

| Capability | Source status | Remaining qualification |
|---|---|---|
| BLE maintenance GATT | Native Zephyr GATT service, read/notify maintenance status, connection callbacks and connectable advertising | Exact controller/radio driver, board DTS, pairing/bonding/privacy policy, authenticated maintenance access and target build |
| Wi-Fi reconnect | Delayed-work supervisor, bounded exponential backoff, credential-provider callback and temporary-buffer wiping | Protected credential provider, actual radio driver, association/DHCP events, TLS transport and target build |
| Matter | Existing platform bridge contract | ConnectedHomeIP stack integration, device model, commissioning and interoperability |
| Zigbee | Existing platform bridge contract | Vendor/upstream stack, radio integration, commissioning and interoperability |
| Thread | Existing integration profile | OpenThread stack, 802.15.4 radio and border-router/product integration |

The BLE service publishes only non-clinical maintenance metadata. It is not a patient-data transport and does not provide therapy or alarm-control characteristics. No build or test result is claimed for these additions.
