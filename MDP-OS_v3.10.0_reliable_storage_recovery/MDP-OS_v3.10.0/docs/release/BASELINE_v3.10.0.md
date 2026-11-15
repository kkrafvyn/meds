# MDP-OS v3.10.0 frozen baseline

## Package identity

| Field | Value |
|---|---|
| Product | MDP-OS (Medical Device Platform Operating System) |
| Baseline version | 3.10.0 |
| Version file | `app/VERSION` (`VERSION_MAJOR=3`, `VERSION_MINOR=10`, `PATCHLEVEL=0`) |
| Package tree | Extracted source package `MDP-OS_v3.10.0` |
| Provenance | Extracted archive / source tree (no git remote present at freeze) |
| Freeze purpose | Control baseline before production-readiness releases 3.11.0+ |

## Build environment (required)

| Component | Baseline expectation | Freeze status |
|---|---|---|
| Zephyr RTOS | 4.5.0 | Documented / required |
| West | Compatible with Zephyr 4.5.0 workspace | Required |
| Primary board target | `esp32s3_devkitc/esp32s3/procpu` | Selected reference |
| Board matrix | 74 Zephyr targets in `boards/board_matrix.json` | Listed, not all verified |
| Zephyr SDK / toolchains | Architecture toolchains for Xtensa / Arm / RISC-V as needed | Required for target builds |
| Host tests | `tests/host/` via CMake/CTest | Source verification path |

Board/SDK builds are not claimed complete by this freeze. Record exact SDK, west, and toolchain versions in evidence artifacts when a target build is performed.

## Zephyr 4.5.0 compatibility changes already in tree

See prior release notes under the repository root (`RELEASE_NOTES_v2.*.md` through `RELEASE_NOTES_v3.10.0.md`) for incremental adaptations. Notable foundations retained in the baseline:

- Reliable NVS storage recovery (`docs/STORAGE_RECOVERY_V3_10.md`)
- Configuration migration/recovery (v3.9.0)
- Safety runtime / alarm supervisor integration (v3.7.0)
- PSA credential helpers and MCUboot transition wrappers (v2.6.0 / v2.4.0)
- Cross-vendor board matrix and pin capability manifests

## Verification at freeze

- Host regression suite under `tests/host/` is the controlled software evidence path for the baseline.
- ZIP/package integrity and host tests were recorded in `RELEASE_NOTES_v3.10.0.md`.
- No medical-device readiness, secure-boot hardware proof, RF qualification, or clinical accuracy is claimed by freezing this baseline.

## Release control rule

Every subsequent release (3.11.0+) must:

1. Reference this baseline or a later approved release as its parent.
2. Tie changes to requirement IDs in `docs/release/REQUIREMENTS_REGISTER.csv`.
3. Produce release notes and evidence artifacts.
4. Pass applicable gates in `docs/release/RELEASE_GATE_CHECKLIST.md`.

A successful compile alone does not complete a release.
