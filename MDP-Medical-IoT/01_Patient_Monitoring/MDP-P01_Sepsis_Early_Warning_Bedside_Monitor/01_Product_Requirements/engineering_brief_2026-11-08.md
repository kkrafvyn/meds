# MDP-P01 — Sepsis Early Warning Bedside Monitor: engineering brief

Date: 2026-11-08. Delivery objective: editable engineering design package plus buildable research firmware by 2026-11-24. This is a planning target, not a feasibility or completion claim.

Provisional controller: ESP32-S3-DevKitC-1, exact module/board revision pending confirmation. Existing family firmware profile: `p01_sepsis`. Selecting a catalogue ID is not an implementation of this product.

## Product-specific scope to resolve

Proposed measurement/state roles: ecg, ppg, temperature, respiratory_motion, ambient_pressure.

Proposed interfaces to assess: ADC1, I2C, SPI. These do not allocate pins or choose qualified devices.

Primary unresolved work: Signal quality and model inputs; patient interface; optical and temperature calibration.

```mermaid
flowchart LR
 IN[Product transducers / external equipment] --> FE[Product-specific front end / isolation / protection]
 FE --> MCU[ESP32-S3 research controller]
 MCU --> UI[Product display and local status]
 MCU <--> DATA[Storage / authenticated connectivity]
 W[Watchdog and independent product fault controls] --> MCU
```

Product inputs requiring decisions: exact sensor and actuator/module SKUs, ranges/accuracy/sample rates, calibration, enclosure, connectors, power, alarm behavior, firmware behavior and fault-response tests. Assess whether dedicated acquisition/processing/control hardware is required in addition to ESP. Reuse of firmware or a carrier does not establish suitability for this device.

## Completion evidence required

- Requirements and assumptions recorded with product-specific targets and unresolved items.
- Editable schematic/PCB, BOM, pin map, mechanical assumptions and actual ERC/DRC reports; unresolved findings identified.
- Exact ESP target build with source revision, toolchain/dependency versions, logs and binary hashes.
- Implemented sensor/data/control modules identified separately from simulation or stub providers.
- Automated tests for product behavior and faults; explicit list of hardware tests not performed.

Initial status: Pico A0 superseded; ESP revision in progress; no per-product ESP build evidence yet. No patient use, clinical safety, design verification, fabrication readiness or clinical-performance claim.
