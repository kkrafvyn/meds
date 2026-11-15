# ESP32-S3 Phase 1 security lab procedure (SEC-001 / SEC-004 / SEC-018)

**Class:** L (lab/board)  
**Board:** `esp32s3_devkitc/esp32s3/procpu`  
**Requirements:** SEC-001, SEC-004, SEC-008, SEC-009, SEC-018, SEC-312-04  
**Related:** `PHASE1_NEGATIVE_TEST_MATRIX.md`, ADR-0002

## Preconditions

- MCUboot-enabled image with signing keys under manufacturing control
- Serial console capture enabled
- eFuse / debug lock tooling available (do not burn irreversible fuses on engineering units without approval)

## Cases

| # | Case | Steps | Pass | Evidence |
|---|---|---|---|---|
| 1 | Invalid signature reject | Flash image signed with wrong key | Bootloader refuses app; console shows signature fail | Boot log + photo |
| 2 | Anti-rollback | Attempt lower security counter image | Rejected / -EACCES path | Boot + MDP log |
| 3 | Interrupted OTA | Cut power mid-slot swap | Reconcile to RECOVERY/safe slot | Power-cut log |
| 4 | Debug lock | Confirm JTAG/USB-debug policy on production image | Debug unavailable or attested locked | Lab checklist |
| 5 | Evidence hooks | After 1–4 pass, call `mdp_board_security_esp32s3_set_lab_evidence(...)` only for flags proven true | `mdp_board_security_collect` matches lab | Security report dump |

## ADR-0002 rule

Do **not** set lab evidence true from Kconfig alone. Only after the corresponding physical case passes.

## Host proxy

`tests/host` target `meddata_actuator_security_lab` proves hooks stay false until lab fill and become true when set — it does **not** replace this procedure.
