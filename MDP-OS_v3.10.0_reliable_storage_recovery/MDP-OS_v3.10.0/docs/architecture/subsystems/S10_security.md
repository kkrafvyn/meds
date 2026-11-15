# S10 — Security services

**Subsystem ID:** S10  
**Requirement prefix:** SEC-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S10 (Security services) as defined for MDP-OS 4.0.

## Capabilities

- Secure boot
- Signed firmware
- Secure key storage
- Hardware root of trust
- Device identity certificates
- Mutual authentication
- Secure provisioning
- Anti-rollback
- Secure OTA
- A/B recovery
- Encrypted persistent storage
- Credential rotation
- RBAC
- Security audit logs
- Vulnerability management
- SBOM
- Key lifecycle
- Debug-port protection
- Secure manufacturing provisioning

## Dependencies

S01, bootloader, manufacturing

## Existing interfaces (v3.14.0)

`mdp_security*.h, mdp_device_identity.h, mdp_ota_*.h, mdp_crypto.h, mdp_key_lifecycle.h, mdp_board_security.h, mdp_credential_psa.h`

## Maturity (v3.14.0)

host_tested Phase1 policy; lab_required HW

## Acceptance tests

Host: phase1 gate. Lab: invalid signature, rollback, debug lock.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `SEC-`.
