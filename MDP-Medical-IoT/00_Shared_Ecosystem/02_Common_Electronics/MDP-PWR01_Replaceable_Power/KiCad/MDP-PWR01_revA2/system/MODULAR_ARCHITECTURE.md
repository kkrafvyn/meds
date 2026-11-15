# Replaceable SMD platform - architecture and service interfaces

2026-11-09. ESP32-S3 is soldered as an SMD WROOM module on MB01, not on the power or sensor board. Main board includes reset/boot support, decoupling and green/red local status LEDs. It exposes independently cabled power, measurement, TFT/touch, debug and alarm interfaces. These are bench engineering drafts with incomplete protection, routing review and test evidence.

## Board roles

- MB01: ESP32-S3 main controller, status LEDs, service reset/boot and keyed surface-mount connectors. No direct patient electrodes/probes.
- PWR01 A1: replaceable nominal12V input card,3V3/5V buck rails and protected-input passthrough. A0 six-pin single-rail card is obsolete and not compatible with the eight-pin contract.
- MEA01: replaceable host-side3V3 UART-to-RS232 adapter and module power-down driver for the selected Medlab MP01000. Sensor/patient front-end remains on the separately supplied OEM assembly.
- UI01: replaceable SMD host-to-FFC adapter for evaluation with DFRobot DFR0669 TFT/touch assembly. Screen assembly is separately replaceable. Not a clinical display selection or medical enclosure/readability approval.
- ALM01: replaceable MCU-commanded sounder-driver/indicator card with drain-state feedback. No independent fallback alarm or acoustic self-test is implemented. Exact active sounder assembly remains to be selected.

All electrical components on our five boards use SMD mounting. The WROOM footprint includes PCB thermal ground vias, and all boards include mechanical mounting holes; these are not through-hole component assembly. Purchased OEM measurement modules and screen assemblies have their own construction, so a blanket claim that every supplied assembly is entirely SMD would be inaccurate.

## Interface contract versions

IF-PWR v0.2, eight contacts:1/2GND,3/4+3V3,5/6+5V,7/8VIN_PROT. Main intentionally leaves7/8 unused. MEA module-power branch needs a separately documented harness from power VIN_PROT and GND to MEA J4; it is not tied to main3V3.

IF-MEAS v0.1, five contacts:1GND,2+3V3,3MEAS_TX,4MEAS_RX,5MODULE_OFF. Directions are relative to main. Do not plug a patient probe or OEM5V-CMOS/RS232 cable into this logic connector.

IF-DISP v0.1, fourteen contacts:1GND,2+3V3,3+5V,4SPI_SCK,5SPI_MOSI,6SPI_MISO,7LCD_CS_N,8LCD_DC,9LCD_RESET_N,10BACKLIGHT_PWM,11TOUCH_IRQ,12GND,13I2C_SDA,14I2C_SCL. UI01 leaves3 unused and uses3V3 for the evaluated screen's VCC. Confirm current screen hardware and logic levels; FFC pin1/contact-side is unverified on physical parts. SPI cable length and clock rates must be selected from measurements.

IF-ALARM v0.1, four contacts:1GND,2+5V,3ALARM_ON,4ALARM_FEEDBACK. Feedback is inverse driver-drain voltage only, not proof of sound or a working medical alarm.

The machine-readable CSV and check JSON compare all31 inter-board contacts. Matching net names do not prove correct cable geometry, mating direction, voltage tolerance, EMI, current ratings or keying. Confirm the exact connector suffixes, housings, crimps and colour/key coding; prevent cross-plugging of same-size connectors. Use retention and strain relief, with screws/standoffs preventing SMD connector pads carrying service loads.

## Protection and replacement requirements still open

A power regulator can fail short and put input voltage onto a low-voltage rail. A removable power card alone does not prevent that from destroying the main or screen. Independent receiving-board overvoltage disconnect, branch current limiting and reverse/back-power protection still need to be designed. Do not claim single-card fault containment until representative fault injection and electrical measurements establish it.

No live hot-swap is allowed. Service procedure requires mains/external supply, battery and debug paths disconnected; rails discharged and measured; patient operation disabled; correct board and harness revision checked; post-replacement self-test and required electrical checks completed before release. No safety or clinical release is inferred from any clean ERC/DRC report.

## Development sequence

Complete checked geometry/routing drafts for the common five-board set, then proceed through the patient-monitoring product variants using documented module-specific adapters. Do not count a copied host board as a completed Holter, glucose monitor, transcutaneousCO2 monitor or cerebral oximeter. Those still require their actual measurement architecture, probes and product evidence.
