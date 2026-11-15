# ADR-0003 — Firmware update lifecycle ownership

## Status

Accepted

## Context

MCUboot (or an equivalent immutable first-stage bootloader) performs image signature verification and slot swap. The application must not pretend to replace that trust root.

## Decision

- Bootloader owns: signature verification, slot layout, swap/revert mechanics, monotonic anti-rollback counter backend where supported.
- MDP-OS owns: update lifecycle state machine, health-gated confirmation, signed manifest structure/compatibility checks, interrupted-update checkpoint recovery policy, security event logging, and application-visible anti-rollback policy checks against a provider-backed counter.
- Application confirmation must not occur merely because `main()` started; a health gate callback is required.

## Consequences

- `mdp_ota_mcuboot` remains a thin transition adapter.
- `mdp_ota_lifecycle` / `mdp_ota_manifest` implement platform policy on top.
- Invalid-signature proof remains a bootloader/lab test; MDP records failure/recovery paths.
