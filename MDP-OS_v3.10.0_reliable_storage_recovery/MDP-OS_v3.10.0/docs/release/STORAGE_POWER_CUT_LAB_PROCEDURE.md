# Storage power-cut lab procedure (STOR-005)

**Class:** L  
**Requirements:** STOR-004, STOR-005, STOR-014, G6  
**Baseline host evidence:** `tests/host` core_services corruption isolation + `meddata_actuator_security_lab` interrupt-append proxy

## Goal

Prove transactional append / recovery on real flash for each **claimed** board (start: ESP32-S3 with NVS `storage_partition`).

## Procedure

1. Build/flash image with NVS storage backend enabled and known partition.
2. Boot; append ≥100 records with known CRC payloads; note last sequence.
3. During a continuous append loop, cut Vbus/battery for ≥2 s (instrument brownout if available).
4. Restore power; capture boot + storage diagnostics (`corrupt_records`, `write_errors`, `next_sequence`).
5. Pass if: device boots; storage reaches READY or DEGRADED without hang; new appends succeed; corrupt/interrupted records are isolated (no silent accept of bad CRC).
6. Fail if: brick, infinite recovery loop, or corrupt payload accepted as valid.

## Evidence pack

- Board id + firmware version
- Console log (boot + diagnostics before/after)
- Power-cut method notes
- Pass/fail + operator + date

## Host proxy (not sufficient for verified)

Interrupted append returns `-EIO`, increments `write_errors`, and subsequent appends succeed — see `test_meddata_actuator_security_lab.c`.
