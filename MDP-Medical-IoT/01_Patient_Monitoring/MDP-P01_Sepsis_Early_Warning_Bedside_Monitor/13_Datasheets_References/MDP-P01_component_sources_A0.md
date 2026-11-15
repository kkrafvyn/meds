# Preliminary components and source references

Accessed 2026-11-08. Selection is provisional; no stock, pricing or lifecycle review. External modules are not included as PCB-mounted ICs in the BOM.

- U1 Raspberry Pi Pico RP2040, socketed: https://datasheets.raspberrypi.com/pico/pico-datasheet.pdf . USB power, onboard 3V3 output; custom carrier hole pattern uses two 20-pin rows at 2.54 mm pitch and 17.78 mm spacing. Verify module drawing and socket heights before release. Candidate reason: existing local rpi_pico_rp2040.json and rpi_pico/rp2040 firmware target.
- U2 TPS3828-33DBVR: https://www.ti.com/lit/ds/symlink/tps3828.pdf . Candidate external supply supervisor/watchdog, nominal 1.6s watchdog timeout. Pin map 1 RESET, 2 GND, 3 MR, 4 WDI, 5 VDD. Open-drain RESET to RUN with 10k pullup; MR 10k pullup; WDI 100k pulldown; 100n bypass. Confirm exact timing tolerances and reset strategy.
- Q1 2N7002, SOT-23 candidate, pin 1 gate / 2 source / 3 drain: select an exact manufacturer variant with adequate 3.3 V gate-drive performance before procurement. No exact MPN approved. J9 active piezo <=20mA; sounder remains unselected. Not for inductive loads.
- MAX30102 PPG candidate: https://www.analog.com/en/products/max30102.html and https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf . External module must supply 1.8V core, LED supply and appropriate digital-level interface. A generic 3.3V header does not implement this sensor.
- AD8232 ECG candidate: https://www.analog.com/media/en/technical-documentation/data-sheets/ad8232.pdf . External simulator/module signal header only in A0; no analog patient front-end design is complete.
- MLX90614 candidate: https://www.melexis.com/-/media/files/documents/datasheets/mlx90614-datasheet-melexis.pdf . Select appropriate 3V Bxx variant, field of view and calibration; exact module pending.
- ADXL355 candidate: https://www.analog.com/en/products/adxl355.html . External 3.3V-compatible I2C module, mode/address straps and respiratory placement unselected.
- BMP390 optional candidate: https://www.bosch-sensortec.com/products/environmental-sensors/pressure-sensors/bmp390/ . External module and address straps pending.
- R1/R2 4.7k, R3 1k, R4/R5 10k, R6/R8 100k, R7 100 ohm, R9 1k; provisional 0805, 1%, >=0.1W. C1/C3/C4 100n X7R >=10V; C2 10u X5R >=10V, review DC-bias derating. Exact vendor MPNs unselected.
- D1 red LED 0805: exact part and current/brightness unselected. R9 gives approximately 1.3mA assuming 2.0V forward voltage.
- J1..J11: project-local generic 2.54mm headers, candidate tooling only; exact connector series, keying, cable assemblies and vendor MPNs pending.
- R/C/LED/SOT-23/SOT-23-5 footprint geometry is vendored from KiCad official 9.0.0 library: https://gitlab.com/kicad/libraries/kicad-footprints/-/tree/9.0.0 . Library license is CC-BY-SA-4.0 with KiCad library exception: https://www.kicad.org/libraries/license/ . Preserve attribution on redistribution. Pico socket/header geometry is generated for this draft and needs mechanical review.
