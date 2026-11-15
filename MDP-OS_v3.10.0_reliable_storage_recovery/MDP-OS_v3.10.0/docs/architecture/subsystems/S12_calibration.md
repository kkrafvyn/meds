# S12 — Calibration services

**Subsystem ID:** S12  
**Requirement prefix:** CAL-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S12 (Calibration services) as defined for MDP-OS 4.0.

## Capabilities

- Calibration records
- Recalibration schedules
- Station workflows
- Certificate generation hooks
- Instance-bound validity
- Production calibration traceability

## Dependencies

S02, S08, S09

## Existing interfaces (v3.14.0)

`mdp_calibration.h, docs/PERSISTENT_CALIBRATION_V3_8.md, mdp_production_trace.h`

## Maturity (v3.14.0)

scaffolded / partial

## Acceptance tests

Host: calibration CRC/slots. Lab: station procedure.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `CAL-`.
