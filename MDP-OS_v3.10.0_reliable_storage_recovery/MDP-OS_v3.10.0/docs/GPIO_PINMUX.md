# GPIO, pin multiplexing and peripheral communications — v1.8.0

## Purpose

MDP-OS v1.8.0 extends the pin planner from an ESP32-S3-only UI to an exact-target, manifest-driven workflow across the 74-target Zephyr board matrix. Built-in reference manifests/providers are provided for ESP32-S3 DevKitC PROCPU, STM32 NUCLEO-F446RE, Nordic nRF52840 DK, Raspberry Pi Pico RP2040 and NXP FRDM-MCXN947 CPU0. The configurator lists all matrix targets and accepts an exact-board JSON manifest for targets that do not yet have a built-in pin map.

A GPIO pin may be used in several ways, depending on the MCU and exact pad/package route:

1. **Native GPIO:** digital input/output, edge/level interrupts, wake, chip-select, reset/enable and transceiver control.
2. **Hardware peripheral alternate function:** I²C, I3C, SPI, QSPI, UART, I²S, PDM, PWM, ADC, DAC, CAN, SDIO, Ethernet MAC signals or USB DM/DP. The GPIO pad is only the signal connection; the dedicated peripheral controller generates/receives the protocol.
3. **Programmable I/O:** a programmable peripheral such as RP2040 PIO may implement additional deterministic-ish digital interfaces within its own hardware/timing model. This is not universal GPIO support.
4. **GPIO-driven bit-banged link:** supported low-rate cases include GPIO-I²C and 1-Wire; experimental software SPI/UART and pulse timing are explicitly restricted to noncritical use.
5. **External component control/host link:** GPIO may provide IRQ, reset, enable, chip-select or DE/RE; separate radios, PHYs, modems and transceivers still provide the physical communications function.

The configurator lets the user select a pin mode, signal, peripheral controller instance and electrical requirements. The available modes are specific to each pad and exact board manifest; not every GPIO can perform every protocol. The configurator reserves and validates pin plans. It does not dynamically reprogram the running MCU pin controller. Build-time Zephyr Devicetree/pinctrl/Kconfig must match the selected board and peripheral.

## Peripheral modes exposed by the planner

| Mode | Typical GPIO/pad role | What else is required |
|---|---|---|
| GPIO input/output/IRQ/wake | Digital pad | Input threshold, pull network, drive/slew, interrupt source and low-power restrictions |
| Hardware I²C | SDA/SCL | I²C controller, open-drain-compatible pads, pull-ups and exact controller routes |
| Hardware I3C | SDA/SCL | I3C controller, supported pad route, bus topology and mixed open-drain/push-pull electrical design |
| GPIO-I²C | SDA/SCL | GPIO-I²C driver, open-drain behavior, external pull-ups; low-rate noncritical devices only |
| Hardware SPI | SCK/MOSI/MISO/CS | SPI controller and exact routes; one CS per peripheral unless hardware CS is intentionally used |
| QSPI | SCK/CS/IO0–IO3 | QSPI controller and exact six-signal group |
| Hardware UART | TX/RX/RTS/CTS | UART controller, pin routing, voltage compatibility and baud/flow-control setup |
| I²S / PDM | Clocks and data | Audio controller and compatible clock/data route; no bit-banged audio |
| ADC / DAC / PWM | Analog input/output or timer waveform | ADC/DAC/timer resource, channel, reference, trigger and DMA allocation |
| CAN | CAN_TX/CAN_RX | CAN controller plus external CAN transceiver and termination |
| Ethernet MAC | MDC/MDIO and MII/RMII data/clock signals | MAC, external PHY, board clock and magnetics/connector design |
| USB | DM/DP | USB controller, dedicated pads, controlled differential PCB routing and ESD protection |
| SDIO/SDMMC | CLK/CMD/D0–D3 (or wider) | Dedicated host controller, supported signal group and storage/radio module |
| RP2040 PIO | IN/OUT/SIDESET etc. | PIO block, program allocation, state machine and DMA/resource budget |
| 1-Wire GPIO | DATA | GPIO 1-Wire driver, pull-up and timing/power budget |
| External-radio host bus | UART or SPI + IRQ/RESET | Separate supported radio module, its firmware, driver and RF design |

**GPIO cannot synthesize an RF transceiver.** Wi-Fi, BLE, Zigbee, Thread, Matter-over-Thread, NFC, UWB, sub-GHz and cellular require dedicated radio/modem hardware and a host stack/driver. Matter is an application-layer IP protocol; it is not a pin function. Ethernet requires a MAC plus PHY; CAN and RS-485 need physical-layer transceivers.

## Cross-vendor board manifests

Built-in reference manifests and providers in this source package:

| Board target | Routing model | Pin data status |
|---|---|---|
| `esp32s3_devkitc/esp32s3/procpu` | ESP32-S3 GPIO matrix | SoC-level capability baseline; module/header restrictions still apply |
| `nrf52840dk/nrf52840` | Nordic PSEL/peripheral pin selection | Board DTS reference; pad-sharing and onboard resource restrictions apply |
| `rpi_pico/rp2040` | RP2040 function select + PIO | Documented default UART/I²C/SPI routes; PIO needs its own program/resources |
| `nucleo_f446re` | STM32 alternate-function/pinctrl | Partial documented default UART/I²C routes; not a full STM32F446 package AF table |
| `frdm_mcxn947/mcxn947/cpu0` | NXP IOMUX/pinctrl | Partial board-documented UART/I²C/I3C, QSPI, SAI/I²S, Ethernet, CAN, SDIO, ADC/DAC/PWM routes |

The 74-target matrix also includes STM32, Nordic, NXP, TI, Silicon Labs, Infineon, Renesas, Arduino/Seeed, Espressif and RISC-V targets. Five targets have built-in reference pin maps; the remaining targets are selectable but do not yet have complete exact-board pin maps. The configurator does not pretend all 74 targets have a complete verified pin map. For a board without a built-in manifest, import a manifest generated for the exact Zephyr board target, SoC package and carrier/module revision. Templates exist for NXP, STM32, Nordic, TI, Silicon Labs, Infineon, Renesas and RISC-V. An imported `custom_unverified` manifest is visibly marked unverified.

### Why this is board-specific

Pin routing models differ: STM32 commonly uses fixed alternate-function/pinctrl combinations, Nordic nRF peripherals use PSEL-style routing, and RP2040 uses GPIO function-select plus its PIO blocks. ESP32 GPIO matrix routing is another distinct model. Do not copy a pin assignment from another MCU, another package, or even another module in the same family. A SoC-capable pad may not be exposed on the board header.

## Configurator workflow

1. Select the exact Zephyr board target from the full board matrix.
2. Review the displayed manifest level, pin list, reservations and default routes.
3. Import a board-specific JSON manifest when none is built in. The `board_id` must match the selected target.
4. Pick a pin function, signal, peripheral controller instance, voltage and electrical mode.
5. Confirm external pull-ups, transceivers, module variants and restrictions.
6. Review conflicts and protocol signal-group completeness, then export the profile/overlay template.
7. Add the exact pinctrl/Devicetree overlay for the selected board and build firmware for that specific target.

The planner checks one active function per pad by default. Shared buses reuse the same SDA/SCL or SCK/MOSI/MISO pins for multiple devices, but each sensor/module has its own bus address or chip select. The manifest route policy can restrict a selection to documented default routes or allow dynamic pin selection only on SoCs where that behavior is documented.

## Electrical and medical-safety constraints

- Never apply a voltage higher than the pad's absolute maximum. A manifest maximum is not a substitute for per-pin datasheet limits, board-level level shifting or transient protection.
- I²C and 1-Wire require the electrical pull-up design to match the bus voltage, capacitance, cable length and device requirements. I3C has mixed signaling phases and requires a compatible I3C controller and bus design.
- ADC inputs require a defined analog reference, input range, impedance, anti-aliasing and protection. The pin planner cannot diagnose every analog fault by inspecting a pin.
- Bit-banged links depend on task/interrupt latency. Do not use GPIO-driven timing for ECG/PPG acquisition, medical alarms, infusion control or other safety-critical timing.
- High-rate ECG/PPG and acoustic acquisition require hardware timers, FIFO, interrupt/capture and DMA (or an external acquisition AFE), not general-purpose software toggling.
- A pin assignment is not proof of board wiring, peripheral availability, signal integrity, EMC performance or safety.

## API and firmware behavior

`app/include/mdp/mdp_pinmux.h` defines pad capabilities, restrictions, claims and documented route descriptors. `mdp_pinmux_register_soc_pins()` selects a compile-time provider for the exact supported board target. `mdp_pinmux_register_route()` allows a provider to restrict a signal/function/controller tuple to documented pins. Dynamic PSEL-style profiles rely on the SoC capability provider and still require Zephyr pinctrl and resource-conflict checks.

The C pin manager reserves/validates claims; it does not call Zephyr pinctrl to change live hardware. Board-specific overlay generation remains a separate integration stage. Imported GUI manifests are currently planner metadata; they are not automatically compiled into firmware C providers.

## Next implementation work

1. Add additional verified pin manifests/providers beyond the five current references, prioritizing STM32 U5/H5/G4, Nordic nRF5340/nRF54, NXP RW612/RT families, TI, Silicon Labs, Infineon, Renesas, Arduino/Seeed and RISC-V.
2. Extend the C API to enumerate pin/route descriptors and export the selected controller route to the configuration service.
3. Add board-specific pinctrl/Devicetree generation from reviewed route groups, with peripheral-instance/DMA/clock constraints.
4. Add runtime pin reconfiguration only where Zephyr driver lifetime, safe states and hardware transitions can be controlled; apply/rollback must be transactional.
5. Implement multi-controller sensor discovery and protocol-specific diagnostics.
6. Reserve pin/timer/DMA resources for ECG/PPG acquisition and deterministic safety output.

## References

- Zephyr pinctrl overview: https://docs.zephyrproject.org/latest/hardware/pinctrl/index.html
- Zephyr NUCLEO-F446RE board documentation: https://docs.zephyrproject.org/latest/boards/st/nucleo_f446re/doc/index.html
- Zephyr nRF52840 DK board documentation: https://docs.zephyrproject.org/latest/boards/nordic/nrf52840dk/doc/index.html
- Zephyr Raspberry Pi Pico board documentation: https://docs.zephyrproject.org/latest/boards/raspberrypi/rpi_pico/doc/index.html
- STM32 NUCLEO-F446RE official board user manual: https://www.st.com/resource/en/user_manual/dm00105823.pdf
