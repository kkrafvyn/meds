# MDP-P01 architecture and integration notes

The existing P01 profile in MDP-OS v3.10.0 lists MAX30102, AD8232, MLX90614, ADXL355 and optional BMP390. It explicitly says physical pins, drivers, calibrated algorithms and a sepsis model are absent. Existing Pico RP2040 manifest makes a socketed Pico a provisional reusable controller choice; this does not establish its memory or compute suitability for a final model/display.

```mermaid
flowchart LR
 USB[USB bench supply / debug] --> P[Pico RP2040 and onboard 3V3 regulator]
 P --> V[Common 3V3 rail: provisional 150mA external budget]
 S[PPG / IR temperature / respiratory motion / ambient modules] <-->|I2C0 GP4/GP5 + interrupts| P
 E[ECG simulator or external module: NO PATIENT] -->|1k / 100n filter to ADC GP26| P
 P <-->|SPI0 GP16/18/19| SD[microSD breakout]
 P -->|SPI0 plus GP20/21/22 controls| LCD[Low-power TFT module]
 P <-->|UART0 GP2/3| C[Expansion / future connectivity]
 P -->|GP7 indicator / GP15 buzzer gate| A[LED / external active piezo]
 P -->|GP14 heartbeat| W[TPS3828-33 external watchdog]
 W -->|open-drain reset| P
```

The carrier has no radio, no sensor ICs, no electrode connectors, no isolation barrier and no battery system. UART is an expansion interface, not implemented networking. Sensor names beside headers denote candidates only. Sensor module pinouts must be adapted to the documented connector order. ADC pins accept only 0..3.3 V; do not attach an unconstrained signal source. No module input protection or long-cable ESD network is finalized.

The watchdog resets U1 RUN; it does not provide the firmware profile's complete independent fallback alarm/feedback behavior. Alarm output depends on MCU operation and is not a qualified medical alarm. SPI display and microSD share a bus; selection, pullups and driver behavior remain subject to review. Pico is a non-radio RP2040 model, with no claim that the existing AI runtime fits.

Schematic symbols are project-local functional pin symbols, including box-style passives. All pins are editable and net-connected; graphical symbols and module pin electrical types need detailed engineering review. GPIO pins use broad bidirectional types, so ERC cannot detect every pin-mux or direction error. U1 has explicit NC markers on unused contacts, including VBUS and VSYS because power enters its onboard USB connector. USB ground-source flag is an ERC declaration, not an isolation device.

Source of truth for proposed connector order and controller mapping: pin_net_manifest.csv. No source code has been changed or cross-built.
