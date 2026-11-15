# MDP-MB01 modular SMD controller - A0

ESP32-S3-WROOM-1-N8R8 SMD module plus reset/boot support, decoupling, two status LEDs, SMD service buttons and SMD cable connectors. All electrical footprints are SMD. Mounting holes are mechanical. This is an unrouted controller placement draft, not a clinical or fabrication release.

Main board has no raw patient front end, module power converter or buzzer driver. Separate power card supplies3V3/5V through IF-PWR v0.2. Main leaves protected-input passthrough contacts7/8 unconnected. No USB connector or USB supply input is fitted. Debug is through a separate3V3 logic adapter only.

Display card interface exposes SPI, backlight command and I2C/touch interrupt. No particular LCD/touch/backlight electrical assembly is approved. Backlight current must be switched on the display card, not from an ESP GPIO. Status LEDs indicate local board states only; the independent medical alarm path remains separate and unimplemented.

Measurement port is a project-specific host-side3V3 UART interface. It is NOT a patient connector and does not connect directly to MP01000 CMOS/RS232 contacts. Separate MEAS adapter handles documented levels, module power and required fault/protection architecture. No patient-safety isolation claim is made for this board.

Open design work: receiving-board independent overvoltage/current and reverse-feed protection; brownout/fault feedback; ESP peak current/decoupling and rail sequencing; antenna keepout/mechanical placement; boot strap validation; keyed connector variants; exact screen/card choices. Pin allocation and component values require review and physical testing. Firmware remains paused.

Source for module/package and integration review: https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf . GPIO35/36/37 are not used; respect selected module memory reservations. Original DevKit pin numbers are not used here: pin_net_manifest.csv lists actual WROOM module contacts.

KiCad9-era syntax checked with installed KiCad10; no KiCad9 runtime test. No patient readiness, fault-containment guarantee, fabrication readiness or electrical verification.


Current review (2026-11-09): routed candidate; KiCad10.0.5 DRC, disconnected-net and schematic-parity findings all zero. See review/drc.json and board_integrity.json. These automated reports do not verify circuit behavior. No ground planes are included yet; supply/return geometry, trace current/temperature margins, regulator hot loops, controller decoupling placement, EMC and fault protection still need manual redesign/review and bench evidence. This package is not released for fabrication or patient use.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
