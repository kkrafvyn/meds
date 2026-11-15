# MDP-OS Board Porting Rules

- Prefer maintained Zephyr upstream board targets; do not copy vendor board DTS files into MDP-OS unless there is a documented upstream gap.
- Keep the MDP OS adapter portable. Keep pinctrl, buses, sensor nodes, regulators, interrupts and external storage in Device Tree overlays.
- Do not assign pins from generic online pinout images. Use the exact hardware revision schematic and check conflicts with UART console, flash, PSRAM, USB, radio, LEDs and boot straps.
- Compile one firmware image per Zephyr board target and per core when the SoC is multicore.
- Keep `reference` profile buildable without product sensors. Product-specific overlays activate the sensor nodes actually fitted to that board/PCB.
- Keep AI model selection independent from board identification. Model manifests must declare supported architecture, RAM/flash requirements, operators, quantization, input schema and required accelerators.
- Treat boards with constrained RAM/flash (for example RP2040 and UNO R4) as configuration targets, not as guaranteed full-feature medical-device targets.
- A QEMU build is not a hardware test. A host test is not a Zephyr target build. A Zephyr target build is not a physical boot.
- Never flash, recover, provision irreversible eFuses, lock debug, or perform lifecycle transitions automatically from the board matrix build script.
