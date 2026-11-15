# ADR-0004 — Security boundaries across platform and product

## Status

Accepted

## Context

Security responsibilities span silicon, bootloader, MDP platform services, and product application logic. Ambiguous ownership creates false readiness claims.

## Decision

| Concern | Owner |
|---|---|
| Root of trust / secure boot enablement | Product + board/silicon manufacturing |
| Image signature verify / slot swap | Bootloader (MCUboot) |
| Update confirmation / rollback policy API | MDP platform |
| Device identity record schema | MDP platform; provisioning process is product/manufacturing |
| Credential seal/open APIs | MDP platform (PSA-backed when configured) |
| Key custody, injection, HSM/SE selection | Product / manufacturing |
| Debug lock / eFuse programming | Manufacturing procedure (never automated by matrix scripts) |
| Clinical data classification / PHI transport policy | Product, using platform hooks |
| Security audit event codes | MDP platform |

## Consequences

- Crypto/key APIs refuse silent success when backends are absent.
- Production scripts must not blow fuses or lock debug irreversibly by default.
- Product evidence packs must cover manufacturing key injection and debug policy.
