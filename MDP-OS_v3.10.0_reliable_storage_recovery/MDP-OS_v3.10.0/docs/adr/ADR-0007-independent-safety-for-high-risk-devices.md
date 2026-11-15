# ADR-0007 — Independent safety for high-risk therapy devices

## Status

Accepted

## Context

For devices such as AEDs, ventilators, and infusion pumps, patient harm can result if protective control depends solely on a general-purpose application processor running the full product application and connectivity stacks.

## Decision

- High-risk therapy product families (AED, ventilation, infusion, and others designated in the product catalogue) must implement an **independent safety path** that can achieve a defined safe state without relying solely on the main application processor’s non-safety workload.
- Acceptable patterns include an external safety supervisor MCU, certified safety island, hardware interlocks, and/or independent alarm annunciation with verified feedback—product-selected and evidenced.
- MDP-OS provides contracts for safe-state, watchdog, alarm supervisor, actuator command validation, and output feedback verification (S03). It does **not** claim that enabling those APIs equals an independent safety controller.
- AI outputs (S05) remain advisory and must never be the sole path for alarms, protective stop, or therapy actuation (ADR-0005).

## Consequences

- Product evidence packs for high-risk families must document the safety-island architecture and verification.
- Platform release 4.0.0 may claim S03 contracts; product clearance still requires product-owned safety evidence.
- Board ports that cannot host an independent path must not claim high-risk therapy APPFW modules as production-ready.
