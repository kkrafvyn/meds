# ADR-0006 — Sixteen-subsystem MDP-OS 4.0 platform

## Status

Accepted

## Context

MDP-OS must support many medical product lines without becoming many unrelated operating systems. Capability work was accumulating faster than a stable subsystem map and requirements spine.

## Decision

Adopt sixteen platform subsystems as the normative architecture for MDP-OS 4.0:

| ID | Name |
|---|---|
| S01 | Core and HAL |
| S02 | Acquisition and signal processing |
| S03 | Safety and alarm management |
| S04 | Medical data services |
| S05 | Embedded AI runtime |
| S06 | Connectivity manager |
| S07 | Display and HMI |
| S08 | Device management |
| S09 | Storage and recovery |
| S10 | Security services |
| S11 | Power management |
| S12 | Calibration services |
| S13 | Diagnostics and logging |
| S14 | Medical device application framework |
| S15 | Engineering infrastructure (platform-wide) |
| S16 | Quality and production assurance (platform-wide) |

Normative control document: `docs/architecture/MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md`.

Hard dependency rules:

- S03 safety authority must not depend on S05 AI.
- S04 exposes gateway interfaces to external systems; it is not an embedded hospital database.
- S06 compile success is not transport qualification.
- Product applications sit on S14 and remain separately controlled (ADR-0001).

## Consequences

- Every new platform requirement maps to an S01–S16 ID and a register row.
- Release notes and Monday reviews cite requirement IDs.
- Maturity is tracked per subsystem, not by informal feature lists.
