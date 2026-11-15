# S16 — Quality and production assurance

**Subsystem ID:** S16  
**Requirement prefix:** QMS-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S16 (Quality and production assurance) as defined for MDP-OS 4.0.

## Capabilities

- ISO 13485 alignment hooks
- ISO 14971 risk process
- IEC 62304 lifecycle evidence
- IEC 60601-1 considerations
- IEC 60601-1-2 EMC
- IEC 62366-1 usability
- IEC 81001-5-1 cybersecurity
- Particular standards matrix
- Requirements traceability
- Hazard analysis
- Software safety classification
- V&V records
- Configuration management
- Design change control
- CAPA
- Release approval
- Factory flash/provision/test
- Calibration certificates
- Serial/PCB traceability
- Yield/EOL/rework

## Dependencies

all subsystems for evidence inputs

## Existing interfaces (v3.14.0)

`docs/qualification/*, docs/release/*, profile evidence packs`

## Maturity (v3.14.0)

templates only

## Acceptance tests

Procedure: filled QUAL packs for claimed platform scope; product packs product-owned.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `QMS-`.
