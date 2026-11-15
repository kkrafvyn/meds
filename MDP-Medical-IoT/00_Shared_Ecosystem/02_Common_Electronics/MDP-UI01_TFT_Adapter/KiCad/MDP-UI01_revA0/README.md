# MDP-UI01 replaceable TFT/touch adapter - A0

SMD-only ten-component adapter for evaluation with the separate DFRobot DFR0669 3.5inch480x320 ILI9488/GT911 display assembly. This is a UI evaluation choice, not a qualified adult-ward screen/readability decision. The purchased display assembly is not manufactured or certified by us.

Main IF-DISP v0.1 connects through GH14; the main5V contact is unused here. The screen VCC is supplied at3V3 to keep host-side touch/BL signal levels referenced to3V3 rather than introducing5V pullups into ESP GPIO. Confirm the actual assembly revision and startup/voltage margin on hardware. Actual peak current, acceptable brightness/viewing, front glass, cleaning, EMC and UI usability remain unverified.

FPC18 pin mapping follows the manufacturer's DFR0669 schematic M1 GDI connector:1VCC,2BL,3GND,4SCK,5MOSI,6MISO,7DC,8RESET,9LCDCS,10SDCS,11/12NC,13SCL,14SDA,15INT,16..18NC. ScreenSD is held deselected. FFC bottom/top contacts, pin1 mirroring and cable geometry MUST be confirmed against the physical module before assembly; this draft is not a plug-in compatibility guarantee. Read the exported pin manifest and verify continuity using an unpowered assembly.

Backlight control is a logic input to the screen module's existing driver; it is not direct LED current from GPIO.1k pulldown requests backlight off against the documented internal10k pullup; confirm boot behavior and GPIO drive on hardware.22ohm SPI series resistors are starting values; cable length, clocks, signal integrity and MISO behavior need testing. No medical-alarm behavior is assigned to this power LED or screen.

Source: https://wiki.dfrobot.com/dfr0669/ and https://dfimg.dfrobot.com/wiki/21129/DFR0669_tft-touchscreen-display-module_schematics_v1.pdf . No firmware work included. Routed engineering draft; no circuit verification, patient readiness or fabrication readiness. KiCad9 runtime untested.


Current review (2026-11-09): routed candidate; KiCad10.0.5 DRC, disconnected-net and schematic-parity findings all zero. See review/drc.json and board_integrity.json. These automated reports do not verify circuit behavior. No ground planes are included yet; supply/return geometry, trace current/temperature margins, regulator hot loops, controller decoupling placement, EMC and fault protection still need manual redesign/review and bench evidence. This package is not released for fabrication or patient use.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
