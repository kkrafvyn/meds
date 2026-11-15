# S13 — Diagnostics and logging

**Subsystem ID:** S13  
**Requirement prefix:** DIAG-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S13 (Diagnostics and logging) as defined for MDP-OS 4.0.

## Capabilities

- Diagnostic taxonomy
- Bounded logs
- Security/safety audit trails
- Fault history
- Remote log collection hooks
- Health snapshots
- POST/BIT

## Dependencies

S01, S09, S10 audit

## Existing interfaces (v3.14.0)

`mdp_health.h, mdp_security_log.h, mdp_event.h, storage diagnostics`

## Maturity (v3.14.0)

scaffolded / partial

## Acceptance tests

Host: health/POST/security log. Procedure: remote collection.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `DIAG-`.
