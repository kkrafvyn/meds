# MDP-OS board-porting rules

## Board bring-up checklist

1. Record exact board vendor, model, PCB revision and SoC/module variant.
2. Record flash, PSRAM and RAM sizes from the actual board variant.
3. Capture the approved schematic and connector pinout.
4. Map power rails, reset lines, interrupt lines and bus addresses.
5. Confirm voltage levels and whether any patient-applied circuit requires isolation.
6. Add a board-specific Device Tree overlay for the actual wiring.
7. Enable only the required driver Kconfig options.
8. Register sensor descriptors in `mdp_board_sensors_register()`.
9. Verify bus readiness and sensor identity before setting a provider READY.
10. Run disconnect/reconnect, timing, power and fault tests.

## Do not guess pins

The DevKitC is a development board, not the final medical-device PCB. GPIO assignments depend on the exact module and the selected wiring. Do not copy pin numbers from an example design without comparing them with the exact board schematic and peripheral conflicts.

## Device Tree and product profiles

- Device Tree: physical hardware, buses, addresses, interrupts, regulators and pinctrl.
- Kconfig: included drivers and compiled capabilities.
- MDP product profile: product identity and expected device functions/sensors.

A sensor requirement in a profile is not evidence of physical presence. The platform must detect the actual device during initialization.
