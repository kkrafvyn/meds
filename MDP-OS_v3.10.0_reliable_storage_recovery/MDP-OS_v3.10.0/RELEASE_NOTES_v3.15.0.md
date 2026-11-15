# MDP-OS v3.15.0

Post-control-set execution band: security lab scaffolding, MEDDATA 3.20M interfaces, storage/safety lab procedures.

## Requirements cited

- SEC-001, SEC-004, SEC-018 — ESP32-S3 board security hooks + lab procedure
- MEDDATA-002, MEDDATA-003, MEDDATA-008, MEDDATA-013 — context/observation/export
- STOR-005 — power-cut lab procedure + host interrupt proxy
- SAFE-015, SAFE-016 — actuator guard; ADR-0007 checklist

## Changes

- `mdp_board_security_esp32s3_*` lab evidence hooks (ADR-0002 conservative defaults)
- `mdp_meddata.c` context, observation builder, audit CSV + minimal FHIR JSON export
- `mdp_actuator_guard` command validation / feedback verify
- Host test `meddata_actuator_security_lab`
- Lab procedures: ESP32-S3 Phase1, storage power-cut, safety lab, ADR-0007 checklist

## Non-claims

No physical ESP32-S3 lab run, fuse burn, transport RF qualification, or product clearance is claimed. G3–G10 remain open until lab evidence is attached.
