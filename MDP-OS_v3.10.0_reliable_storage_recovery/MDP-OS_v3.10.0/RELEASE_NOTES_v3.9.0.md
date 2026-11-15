# MDP-OS v3.9.0 — Configuration migration and recovery diagnostics

## Implemented
- Bumped runtime configuration schema to v2.
- Added a v1-to-v2 migration path for the existing bounded timing fields.
- Migration is committed atomically through the registered backend before the migrated configuration is exposed.
- Added a configuration status API reporting defaults, loaded, migrated, and defaults-restored states, the recovery error, and active revision.
- Invalid/corrupt persisted configuration restores validated defaults and attempts to persist the recovery record.
- Unsupported future schemas fail closed with `-EPROTONOSUPPORT`; backend I/O errors remain fatal rather than being mistaken for corruption.
- Startup logs configuration migration and recovery outcomes.

## Verification boundary
Host tests cover v1 migration, persisted revision advancement, validation and update behavior. This release has not been cross-compiled against Zephyr board targets or tested against physical flash, power interruption, flash wear, or clinical device configurations. Atomicity still depends on the selected backend honoring `save_atomic`; the current NVS provider uses alternating NVS IDs.
