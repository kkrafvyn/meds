# MDP-ALM01 replaceable SMD alarm driver - A0

Unrouted SMD driver-card draft. Main J5 and ALM J1 share IF-ALARM v0.1:1GND,2+5V,3ALARM_ON,4ALARM_FEEDBACK. AO3400A low-side NMOS, gate resistor/pulldown, SS14 inductive clamp, local red indicator and decoupling are included. J2 supports evaluation with a separately replaceable5V active sounder <=40mA; select and confirm its supply/current/drive requirements before assembly. No fabricated sounder footprint or part qualification is implied.

The100k/150k divider monitors BUZZ_LOW, producing about3V for5V drain-high; feedback is LOW during a functioning asserted low-side switch. It is only electrical driver-state feedback: an unplugged or acoustically failed buzzer can remain undetected. Check actual thresholds, component tolerance,5V upper limit, main power-off input injection and connector faults. Do not connect a raw5V feedback signal to the ESP pin.

This card is MCU-commanded and default off. There is no independent alarm controller, heartbeat timeout, backup energy, speaker self-test, medical alarm priority/tone/sound-pressure qualification or power-loss warning. These remain required design work; a local red LED is not a qualified visual alarm. Main LEDs retain local status roles. No firmware work included.

All electrical parts we place are SMD; external sounder assembly and clinical OEM modules are separately supplied assemblies whose construction is not controlled by this layout. Service only with power removed. No hot-swap or patient-ready/fabrication-ready claim. KiCad9 runtime untested; rule checks use KiCad10.

MOSFET source: https://www.aosmd.com/products/mosfets/low-voltage-mosfets-12v-30v/ao3400a . Exact parts, switch losses, acoustic assembly and clinical alarm design require review.


Current review (2026-11-09): routed candidate; KiCad10.0.5 DRC, disconnected-net and schematic-parity findings all zero. See review/drc.json and board_integrity.json. These automated reports do not verify circuit behavior. No ground planes are included yet; supply/return geometry, trace current/temperature margins, regulator hot loops, controller decoupling placement, EMC and fault protection still need manual redesign/review and bench evidence. This package is not released for fabrication or patient use.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
