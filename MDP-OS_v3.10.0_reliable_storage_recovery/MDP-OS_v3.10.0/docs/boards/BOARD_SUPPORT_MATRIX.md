# MDP-OS Multi-Board Support Matrix (v1.2.0)

## Scope

MDP-OS uses upstream Zephyr board ports instead of maintaining a private fork of every vendor board definition. The shared MDP board adapter discovers common resources through Zephyr Device Tree. Product overlays describe the actual sensors, buses, addresses, interrupt pins, regulators and pinctrl for a specific PCB/board revision.

`boards/board_matrix.json` is the machine-readable source of truth. Version 1.2.0 contains **74 Zephyr target configurations across 13 board/processor families**: 49 primary targets, 23 optional targets and 2 virtual test targets. These are target configurations, not 74 distinct physical development boards. The matrix includes alternate CPU architectures, companion cores, secure/non-secure configurations and sysbuild targets.

**Important status distinction:** inclusion means an upstream Zephyr target is documented and selected for an MDP-OS port. It does not mean MDP-OS has been cross-compiled, flashed, physically booted, sensor-tested, safety-tested or qualified for a product. The matrix tracks `build_mode` so the scripts can invoke `west build --sysbuild` for targets that require it.

## Target selection by family

### Espressif ESP32

- `esp32_devkitc/esp32/procpu`
- `esp32s3_devkitc/esp32s3/procpu` — MDP-OS first reference target
- `esp32c3_devkitm/esp32c3`
- `esp32c6_devkitc/esp32c6/hpcore`
- `esp32c5_devkitc/esp32c5/hpcore`
- `esp32h2_devkitm/esp32h2`
- `esp32c61_devkitc/esp32c61`
- `esp32s3_box3/esp32s3/appcpu` (AIoT/display evaluation platform)
- `esp32p4_function_ev_board/esp32p4/hpcore` (primary)
- `esp32p4_function_ev_board/esp32p4/lpcore` (optional companion core)
- `esp32p4x_function_ev_board/esp32p4/hpcore` (revision 3.1 P4X board)
- `esp32p4x_function_ev_board/esp32p4/lpcore` (optional; `sysbuild` required)

The P4X is a different hardware revision/PCB from the earlier P4 Function EV board. Do not reuse a P4 v1.3 pinout or flash configuration on the P4X board. The P4X board's ESP32-C6 wireless co-processor communicates through SDIO and needs compatible ESP-Hosted-MCU firmware.

C-series and H2 targets use RISC-V. H2 is a BLE/802.15.4-oriented radio target, not a Wi-Fi board. P4 high-performance and low-power cores are separate firmware images. Do not share pin assignments between variants.

### STM32

- `nucleo_f401re`
- `nucleo_f446re`
- `nucleo_f746zg`
- `nucleo_g474re`
- `nucleo_g491re`
- `nucleo_h563zi`
- `nucleo_h753zi`
- `nucleo_l4r5zi`
- `nucleo_u575zi_q/stm32u575xx`
- `nucleo_u545re_q/stm32u545xx`
- `nucleo_wb55rg`
- `nucleo_wl33cc1/stm32wl33xx` (optional; several peripherals/radio modes not yet supported upstream)
- `b_u585i_iot02a/stm32u585xx`
- `nucleo_n657x0_q/stm32n657xx/sb` (optional special serial-boot target)
- `nucleo_n657x0_q` (optional default boot/debug target)

The NUCLEO-H753ZI is included as a current H7 alternative. NUCLEO-H743ZI is deliberately not added because upstream documentation marks that board obsolete. N657 targets have special boot configuration instructions; follow the upstream board page before flashing.

### Nordic nRF

Primary application targets:

- `nrf52840dk/nrf52840`
- `nrf5340dk/nrf5340/cpuapp`
- `nrf5340_audio_dk/nrf5340/cpuapp`
- `nrf54l15dk/nrf54l15/cpuapp`
- `nrf54lv10dk/nrf54lv10a/cpuapp`
- `nrf9160dk/nrf9160`
- `nrf9151dk/nrf9151`
- `thingy53/nrf5340/cpuapp`
- `nrf7002dk/nrf5340/cpuapp`

Optional companion or security-related targets:

- `nrf5340dk/nrf5340/cpunet`
- `nrf5340_audio_dk/nrf5340/cpunet`
- `nrf54l15dk/nrf54l15/cpuflpr` (`sysbuild` required)
- `nrf54lv10dk/nrf54lv10a/cpuflpr` (`sysbuild` required)
- `xiao_nrf54lm20a/nrf54lm20a/cpuapp` (optional; no active upstream maintainer)
- `xiao_nrf54lm20a/nrf54lm20a/cpuflpr` (optional companion; no active upstream maintainer)
- `thingy53/nrf5340/cpunet`
- `nrf7002dk/nrf5340/cpunet`
- `nrf9151dk/nrf9151/ns` (requires a matching secure image and merge/provisioning flow)

Audio DK, Thingy:53 and XIAO nRF54LM20A provide useful audio/sensor research platforms. The XIAO nRF54LM20A has an onboard IMU, PMIC and PDM audio hardware, but upstream currently lists no active maintainer, so it remains optional. The nRF54LV10 DK is a low-power target with a constrained memory budget. nRF9160/nRF9151 are cellular targets. nRF7002 is a Wi-Fi companion IC hosted by nRF5340; radio firmware and QSPI integration must be verified. Companion-core images are not independent complete medical-device images.

### NXP

- `frdm_mcxn947/mcxn947/cpu0`
- `frdm_rw612`
- `frdm_imxrt1152/mimxrt1152`
- `frdm_imxrt700/mimxrt798s/cm33_cpu0`
- `frdm_imxrt700/mimxrt798s/cm33_cpu1` (optional companion core)

FRDM-IMXRT1152 is a high-performance Cortex-M7 crossover target with large external memory and Ethernet. FRDM-IMXRT700 exposes two Cortex-M33 targets and PDM audio input; the integrated HiFi DSP cores are not currently supported by this Zephyr board port. CPU1 is a companion image, not a complete independent device.

FRDM-MCXN947 CPU0 is the standalone target; its CPU1 companion requires coordinated sysbuild/IPC configuration and is not listed as an independently buildable MDP image. FRDM-RW612 combines Wi-Fi 6, BLE and 802.15.4 and is a strong connected-device/gateway candidate.

### Arduino

- `arduino_nano_connect/rp2040`
- `arduino_giga_r1/stm32h747xx/m7` (primary)
- `arduino_giga_r1/stm32h747xx/m4` (optional companion core)
- `arduino_portenta_h7/stm32h747xx/m7` (primary)
- `arduino_portenta_h7/stm32h747xx/m4` (optional companion core)
- `arduino_uno_r4@minima/r7fa4m1ab3cfm`
- `arduino_uno_r4@wifi/r7fa4m1ab3cfm`
- `arduino_nicla_sense_me`
- `arduino_nicla_vision/stm32h747xx/m7` (primary)
- `arduino_nicla_vision/stm32h747xx/m4` (optional companion core)

Arduino is a board ecosystem/form factor, not one MCU family. Nicla Sense ME and Nicla Vision are research boards with environmental/motion or camera/audio sensors. Their onboard modules require individual driver, pin and calibration verification; they do not become medical sensors merely by being attached to a patient.

### RP2040 and RP2350

- `rpi_pico/rp2040`
- `arduino_nano_connect/rp2040`
- `rpi_pico2/rp2350a/m33_0`
- `rpi_pico2/rp2350a/hazard3_0` (optional alternate RISC-V target)
- `xiao_rp2350/rp2350a/m33_0`
- `xiao_rp2350/rp2350a/hazard3_0` (optional alternate RISC-V target)

The RP2350 names use the Zephyr 4.5.0 `m33_0` and `hazard3_0` qualifiers. Zephyr supports building for either architecture, but these are separate single-core images; do not assume the second physical core is running as a coordinated SMP MDP system. Pico 2W radio firmware/blob requirements are distinct from the base board target.

### TI SimpleLink

- `cc1352p7_lp` (optional; external/downstream OpenOCD workflow)
- `lp_em_cc2340r5/cc2340r5` (optional; no active maintainer listed upstream)

These targets are retained for low-power and sub-GHz/BLE/802.15.4 research. They are not primary MDP-OS platforms until toolchain, debug and maintenance risks are cleared.

### Silicon Labs

- `xg24_dk2601b`

The board includes on-board microphones and environmental/motion sensors. BLE use requires the upstream documented Silicon Labs HAL blobs. Blob provenance and licensing must be checked before a product release.

### Infineon PSoC Edge

- `kit_pse84_ai/pse846gps2dbzc4a/m33`
- `kit_pse84_ai/pse846gps2dbzc4a/m55` (optional, `sysbuild` required)

This is an AI-oriented evaluation kit with Cortex-M33 boot core, Cortex-M55 and Ethos-U55 NPU. The M55 image needs a companion CM33 launcher generated by sysbuild. Presence of an NPU on the board does not prove an MDP AI runtime or accelerator driver is available; benchmark and validate it separately.

### Renesas RA

- `aik_ra8d1`

The RA8D1 AI Kit has Cortex-M85/Helium, camera, microphones and external SDRAM, making it a candidate for multimodal signal-processing and edge-AI research. Check each peripheral driver and memory layout before product selection.

### RISC-V and virtual testing

- `maix_m0s_dock/bl616c50q2i` (physical development board)
- `qemu_riscv32` (virtual test target)
- `qemu_riscv64` (virtual test target)

QEMU supports application and OS logic tests, not physical sensor timing, electrical safety or clinical validation. The Maix M0S Dock needs separate peripheral, resource and security evaluation.

## Build commands

Build the first reference target:

```sh
west build -p always -b esp32s3_devkitc/esp32s3/procpu path/to/MDP-OS/app -- -DMDP_PROFILE=reference
```

Build the PSoC Edge CM55 target using sysbuild:

```sh
west build -p always -b kit_pse84_ai/pse846gps2dbzc4a/m55 --sysbuild path/to/MDP-OS/app -- -DMDP_PROFILE=reference
west build -p always -b esp32p4x_function_ev_board/esp32p4/lpcore --sysbuild path/to/MDP-OS/app -- -DMDP_PROFILE=reference
west build -p always -b nrf54lv10dk/nrf54lv10a/cpuflpr --sysbuild path/to/MDP-OS/app -- -DMDP_PROFILE=reference
```

Build an auxiliary low-power core using sysbuild (examples):

```sh
west build -p always -b nrf54l15dk/nrf54l15/cpuflpr --sysbuild path/to/MDP-OS/app -- -DMDP_PROFILE=reference
west build -p always -b nrf54lv10dk/nrf54lv10a/cpuflpr --sysbuild path/to/MDP-OS/app -- -DMDP_PROFILE=reference
```

Build all primary physical targets on Windows:

```powershell
.\scripts\boards\build_matrix.ps1
```

Include optional and virtual targets explicitly:

```powershell
.\scripts\boards\build_matrix.ps1 -IncludeOptional -IncludeVirtual
```

Build one target by MDP ID or Zephyr build target:

```powershell
.\scripts\boards\build_matrix.ps1 -Only esp32s3_devkitc_esp32s3_procpu
```

The POSIX script supports the same tier controls with `MDP_INCLUDE_OPTIONAL=1` and `MDP_INCLUDE_VIRTUAL=1`. Both scripts read `build_mode` and add `--sysbuild` only for the entries that require it. The scripts build only; they never flash devices.

The `p01_sepsis` profile remains restricted to `esp32s3_devkitc/esp32s3/procpu` because the existing sensor overlay is specific to that board and wiring assumptions. Do not reuse it on another target without checking schematics and creating a board-specific overlay.

## Port qualification gates

For each physical board and core configuration, maintain evidence for:

1. Exact board model/revision, SoC, core and target identifier.
2. Upstream Zephyr baseline, board docs and any required blobs/tool versions.
3. Clean MDP-OS build log, generated devicetree and memory map.
4. Physical boot log and console verification.
5. GPIO/I2C/SPI/ADC/DMA/timer/flash peripheral readiness.
6. Product-specific overlay, pin conflict and electrical-level review.
7. Sensor identity, sampling rate, timestamps, throughput and error recovery.
8. Power, thermal, timing, low-power and long-duration tests.
9. Security and update path verification.
10. Product-specific safety, usability, clinical and regulatory evidence.

A successful compile is a build qualification result only. It is not evidence that a board or product is suitable for patient use.
