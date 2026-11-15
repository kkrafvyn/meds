# MDP-OS v3.10.0 — Reliable storage and recovery foundations

## Implemented

- NVS storage commits now write the complete record before updating the next-sequence checkpoint.
- Startup reconciles valid records committed immediately before a power interruption but not reflected in the checkpoint.
- If the checkpoint is missing or unreadable, startup reconstructs the next sequence from valid records in the bounded NVS record ring.
- Invalid historical records are skipped during reconstruction rather than poisoning the entire storage service.
- A corrupt record read is isolated to that record; healthy records can still be read and new records appended.
- Added storage diagnostics for the next sequence, session append count, read errors, corrupt records, write errors and last error.
- Added host regression coverage for corruption isolation and continued appends.

## Verification

- Host CMake suite: 14/14 tests passed with strict warnings enabled for host targets.
- ZIP integrity checked after packaging.

## Limitations

- No Zephyr SDK/board build or flash-device power-cut test was performed for this release.
- The NVS recovery scan is bounded to the configured 4095 logical record IDs. Sequence wraparound is not supported; the service fails on exhaustion.
- Diagnostic counters are runtime/session counters, not persistent wear telemetry.
- Physical flash free-space, erase-cycle endurance and retention must be measured for each selected flash device and partition geometry.
- This release does not establish medical data integrity, clinical accuracy, regulatory compliance or safety certification.
