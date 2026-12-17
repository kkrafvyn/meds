# MB01 revA1 engineering port

Use the upstream `esp32s3_devkitc/esp32s3/procpu` target with both the reference
overlay and `app/boards/mdp_mb01_reva1.overlay`, plus the MB01 configuration
fragment. This binds the documented main-board pins and proposed N8R8 memory.
It is not a new upstream board or hardware-tested port.

The exact board build must pass before flashing is considered. No automatic
flashing, key creation, debug locking or eFuse programming is part of this work.
The primary alarm uses fault LED GPIO5 and ALM01 drive GPIO16. The watchdog
alias comes from the upstream target. No independent alarm path is asserted.

GPIO42 remains undriven: its semantics differ between measurement adapters.
UART1 is routed TX17/RX18; its speed/protocol belongs to the selected OEM driver.
The 9600 value is an inert bus default, not an assertion about every OEM module.
UI01 routes are reserved, but an exact screen/touch model is not silently enabled.
BMON01 has a separate opt-in INA219 overlay with nominal shunt parameters;
raw input-bus voltage/current does not establish pack presence, SoC or runtime.

All 78 draft product contracts remain operation-blocked until their numeric
requirements, exact drivers, resource budgets and pipeline evidence are supplied.
