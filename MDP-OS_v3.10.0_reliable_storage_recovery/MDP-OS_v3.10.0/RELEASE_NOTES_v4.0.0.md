# MDP-OS v4.0.0 (software platform track — 4.0.0-SW)

## Identity

Software platform release. **Not** hardware-qualified. **Not** clinical or market clearance.

G3–G7 physical gates are `deferred_until_gate`. See `docs/release/MDP_OS_4_0_0_RELEASE_CONDITIONS.md`.

## In this release

- Architecture control set (master spec, S01–S16, ADRs 0006/0007, register, Monday review)
- Host-tested platform APIs through the v3.16 closure band (service, power, RBAC, APPFW, fusion, schedule, meddata, AI monitor, security/storage host proxies)
- Gate evaluation: G1/G2 PASS; G3–G7 deferred; G8/G9 soft PASS; G10 SW-track PASS

## Evidence

- Host CTest suite under `tests/host/`
- Requirements register + release conditions

## Non-claims

No board boot verification, fuse/RoT lab, RF qualification, flash power-cut lab, product dossiers, or certification.

## Next

4.1.0 software feature band (hardware still out).
