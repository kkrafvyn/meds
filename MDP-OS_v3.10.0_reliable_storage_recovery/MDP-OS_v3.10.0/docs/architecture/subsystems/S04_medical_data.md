# S04 — Medical data services

**Subsystem ID:** S04  
**Requirement prefix:** MEDDATA-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S04 (Medical data services) as defined for MDP-OS 4.0.

## Capabilities

- Standardized measurement representation
- Patient/encounter context interfaces
- Device observation records
- Units and metadata
- Device identity/provenance
- Timestamp/timezone handling
- Integrity and sequence tracking
- FHIR gateway interface
- HL7 interface
- IEEE 11073 interface
- DICOM gateway interface
- Offline synchronization
- Export/auditability
- Patient-data privacy controls

## Dependencies

S01, S09, S10, S06 for transport

## Existing interfaces (v3.14.0)

`mdp_measurement.h, mdp_device_identity.h, storage sequencing`

## Maturity (v3.14.0)

documented gap (measurement only)

## Acceptance tests

Host: observation schema tests. Harness: gateway interface conformance. Non-goal: embedded hospital DB.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `MEDDATA-`.
