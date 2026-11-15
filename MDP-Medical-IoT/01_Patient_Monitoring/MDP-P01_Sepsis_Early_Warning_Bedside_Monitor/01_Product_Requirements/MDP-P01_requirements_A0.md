# MDP-P01 preliminary requirements — 2026-11-08

Status: engineering assumptions for a bench prototype; no requirements approval.

R01 Intended prototype function: acquire research signals and develop a bedside trend display and physiological pattern-analysis pipeline. No sepsis diagnostic performance or alarm threshold is specified or established.
R02 Preserve the existing profile's ECG, PPG, temperature and respiratory-motion roles. Ambient pressure is optional. ADXL355 motion is an experimental respiration proxy, not a validated respiratory-rate measurement. MLX90614 measures infrared target temperature, not automatically core body temperature.
R03 A0 implementation: USB-powered Raspberry Pi Pico RP2040 carrier, external sensor modules, 3.3 V logic and common ground. No direct electrodes, cuff pump or therapy circuits. Simulator-only ECG interface. No patient connection to this assembly.
R04 External sensor boards must independently provide correct IC supplies, I2C level translation and configuration straps. Bare MAX30102 cannot connect to the carrier supply as its core requires 1.8 V. Select a documented module before assembly. All header pin orders are project-defined, not vendor breakout pinouts.
R05 Start I2C0 at 100 kHz, short bench cables (assumed <=150 mm), with one effective pullup pair. R1/R2 are provisional 4.7k; omit or adjust if modules include pullups. Rise-time and total capacitance require measurement. ADXL355 module must strap SPI/I2C mode and address appropriately.
R06 GPIO drive is limited to logic, a resistor-limited indicator and a MOSFET-gated external 3.3 V active piezo <=20 mA. Do not substitute an inductive sounder without a clamp and driver review. LED type and acoustic performance remain unselected.
R07 Provision SPI0 for display and microSD using separate chip selects; exact modules, card current pulses, initialization levels, bus release and startup pullups are unverified. Display backlight load may require a separate supply and driver revision.
R08 Preliminary aggregate external 3.3 V load allocation: 150 mA, an assumption rather than measured consumption. Calculate peak/worst-case supply and thermal margins before powering the populated system. No battery, charger, power-path circuit or brownout hold-up is implemented.
R09 External TPS3828-33 watchdog pulls Pico RUN low and receives GP14 heartbeat. WDI pulldown prevents floating-disable after boot. Timing margin, startup loops, USB boot interaction and reset recovery need bench tests. Reset is not an independent fallback alarm.
R10 Export local signal quality, calibration status, sensor-disconnection and storage faults through firmware before any model evaluation. Exact sample rates, filters, timestamp synchronization, dynamic range and accuracy targets remain undefined. R3/C1 provide only a preliminary 1.59 kHz one-pole input filter, not established anti-alias protection.
R11 PCB target: 100 x 85 mm, two copper layers, 1.6 mm thickness, 0.20 mm minimum clearance / 0.25 mm default track width. Dimensions and hole locations are provisional. Placement only: zero tracks and no planes in A0.
R12 MDP-OS integration requires an exact board overlay, ADC scaling, driver/module selection, storage configuration, alarm polarity, watchdog lifecycle and tested build. Existing capability declarations are not implemented hardware support.

## Missing decisions blocking a complete monitor design

- Intended operators, patient population, environment, intended medical claims and applicable market requirements.
- Exact sensor modules/probes, physical placements, performance targets, sampling rates and calibration methods.
- ECG patient front end, input protection, isolation boundary, leakage-current constraints and all external connection scenarios. Current carrier shares USB ground and provides none of these controls.
- Approved scoring/model inputs, training/validation package, quality gating, clinical evaluation, alert policy and alarm priorities.
- Exact display/touch assembly, enclosure, connector family/keying, cable lengths, cleaning needs and mounting.
- Battery/runtime requirement, backup behavior, power loss handling and worst-case power budget.
- Independent audible/visual fallback alarm, sound pressure, alarm feedback, acknowledgement behavior and fault monitoring.
- Storage capacity/endurance, connectivity/security provisioning, data retention and privacy requirements.

No design verification, clinical safety, standards compliance or fabrication readiness is claimed.
