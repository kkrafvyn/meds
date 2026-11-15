# P01 / P02 modular integration - engineering draft

2026-11-09. Adults in a hospital ward is the agreed P01 target. P02 adult-ward use is a working assumption, requiring its own intended-use specification. Firmware work is paused. This is an editable engineering package; no fabricated boards or patient-use qualification are reported.

## Signal and power blocks

```mermaid
flowchart LR
 Supply[External nominal 12V bench supply] --> PWR[PWR01 replaceable power card]
 PWR -->|3V3 and 5V / IF-PWR v0.2| MB[MB01 ESP32-S3 main and status LEDs]
 PWR -->|VIN_PROT and GND / separate branch| MEA[MEA01 host-side RS232 adapter]
 MB -->|IF-MEAS v0.1| MEA
 MEA -->|Custom X2 and X3 harnesses| OEM[Medlab MP01000 / respiration option]
 OEM --> Probes[OEM ECG, SpO2, temperature, cuff and respiration connections]
 MB -->|IF-DISP v0.1| UI[UI01 TFT/touch adapter]
 UI -->|18-contact FFC / orientation pending| TFT[DFR0669 evaluation display]
 MB -->|IF-ALARM v0.1| Alarm[ALM01 sounder driver / LED]
 Alarm --> Sounder[External active 5V sounder / model pending]
```

P01 and P02 currently share a controller and host interface, not a completed clinical product. P01 sepsis early-warning behavior, input definitions, reference methods, risk controls, clinical endpoints and alarm rules remain unspecified/unvalidated. MP01000 is a measurement-module candidate, not a sepsis diagnostic instrument by itself. P02 needs its own required parameters, trends, display and alarm requirements.

## Package and interface revisions

Use MB01 A0, PWR01 A1, MEA01 A0, UI01 A0 and ALM01 A0 together. PWR01 A0 and earlier ESP DevKit carriers are superseded for this architecture. Never connect the old six-contact power contract to the current eight-contact interface. IF-MEAS is3V3 UART; MEA01 J2 is RS232 and must not connect directly to ESP GPIO or patient probes. The independent P05 NIB01 adapter is CMOS and replaces MEA01 only in a P05-specific configuration.

P01/P02 OEM candidate: Medlab MP01000, respiration option; board05000-00-00-00, development kit05000-00-00-99. Exact option/probe/accessory ordering and current interface documentation need manufacturer confirmation. Main board exposes status LEDs, reset/boot and an unpowered debug interface. It has no patient electrodes. The screen is a separate commercial evaluation assembly; FFC contact side, pin1 and actual current require confirmation on physical parts.

## Electrical and mechanical assumptions

Two-layer1.6mm PCB drafts, SMD electrical components, GH board connectors, nominal12V bench input and power-off service replacement. Mounting holes and WROOM thermal vias are PCB features. Third-party OEM/display assemblies are independently constructed. Board envelopes are provisional, not an agreed product enclosure. Connectors need exact housings/crimps, keyed cable definitions, strain relief, mechanical support and a continuity check; pin-name agreement does not establish physical mating.

Provisional power budget in PWR01 documents is3V3/5V/VIN each300mA; it is not enforced. ESP radio/display transients may exceed it. P05 OEM manual permits400mA, which exceeds this raw-branch planning budget. Complete a common load/startup/fault budget and revise power distribution/protection before integration. Input PTC and diode do not provide independent output overvoltage isolation, receiving-card protection or proven fault containment.

## Remaining release work

Power/ground planes and return paths, regulator hot loops, ESP decoupling placement, track-current and thermal review, receive-side overvoltage/current/reverse-feed protection, cable ESD/transients, EMC, signal integrity and all power-sequence states remain open. Independent alarm/fallback behavior, acoustic verification, battery/backup strategy, system electrical isolation/leakage, cleaning/enclosure, calibration and complete risk/test evidence also remain open. Do not manufacture or connect to a patient on the strength of zero ERC/DRC findings.

Service with every power/debug source disconnected and rails discharged and measured. No live hot-swap. No purchases, firmware builds, bench measurements, clinical tests or fabrication release are included in this work.
