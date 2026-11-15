# Storage recovery and integrity — v3.10.0

## Commit ordering

The NVS record is written first. Only after the record write succeeds is the next-sequence checkpoint updated. If power is lost between those writes, startup checks forward from the checkpoint and adopts consecutive, CRC-valid records. If the checkpoint is absent or unreadable, the backend scans the bounded logical record ring and reconstructs the next sequence from the highest valid record.

NVS itself provides its own metadata commit behavior. MDP-OS adds application-level sequence reconciliation; it does not claim a physical flash transaction spanning multiple NVS IDs.

## Corruption isolation

`mdp_storage_read()` returns `-EBADMSG` for a record whose schema, sequence, payload length or CRC is invalid. That read increments `corrupt_records` and records the last error, but does not globally mark storage degraded. A separate write/flush failure still degrades the service because the ability to persist new data is uncertain.

## Diagnostics API

Use `mdp_storage_get_diagnostics()` to retrieve:

- `next_sequence`
- `appended_records`
- `read_errors`
- `corrupt_records`
- `write_errors`
- `last_error`

Counters are in-memory counters for the current boot/session. They are not persistent wear statistics.

## Capacity and endurance

The current NVS event-record ring exposes 4095 logical sequence slots and reuses slots modulo that count. This is not the same as physical flash capacity: NVS metadata, sector rotation, calibration/configuration records and outbox records share the partition. Select the partition using the actual flash page geometry and expected write workload. Measure free space, erase cycles, retention and write amplification on each target; this release does not estimate those from logical record count.

## Failure boundaries

- Missing/corrupt checkpoint: bounded scan reconstructs the sequence from valid records.
- Corrupt historical record: ignored during reconstruction and reported if explicitly read.
- Record committed but checkpoint stale: forward reconciliation adopts the record.
- Flash write failure: append returns the backend error and storage enters `DEGRADED`.
- Sequence exhaustion: returns `-EOVERFLOW`; no wraparound is attempted.

## Required target validation

Perform power interruption at both sides of the record/checkpoint boundary, corrupt individual record bytes, fill the partition, verify NVS sector rotation, and measure erase-cycle behavior on each actual board/flash part. No physical test is implied by host tests.
