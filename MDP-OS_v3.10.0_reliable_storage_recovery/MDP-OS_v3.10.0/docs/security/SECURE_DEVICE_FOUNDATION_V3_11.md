# MDP-OS v3.11.0 — Secure device foundation

## Scope

Implements the platform contracts for:

- Secure boot / signed update **evidence** collection (verification remains in the bootloader)
- Protected credential readiness wiring (PSA seal/open already present)
- Device identity and provisioning model
- Manufacturing / debug policy modes
- Security event logging baseline

## APIs

- `mdp_device_identity_*` — CRC-protected identity record with lifecycle states
- `mdp_security_register_evidence_provider` / `mdp_security_collect_evidence`
- `mdp_security_apply_policy` — DEVELOPMENT / FACTORY_TEST / PRODUCTION
- `mdp_security_log_*` — bounded audit ring (no secrets/PHI)

## Non-claims

This release does not burn eFuses, enable SoC secure boot, prove hardware RNG, or qualify a production signing chain. Evidence must come from board/boot providers (ADR-0002).

## Negative-test intent

- Missing evidence under production policy → BLOCKED
- Corrupt identity CRC → reject
- Overwrite of FIELD identity without decommission → reject
- Security log never stores key material
