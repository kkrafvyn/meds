# Phase 1 negative test matrix
| Case | Owner | Expected | Evidence |
|---|---|---|---|
| Invalid signature | Bootloader/lab | Image rejected | Lab boot log; `ESP32S3_PHASE1_LAB_PROCEDURE.md` |
| Rollback attempt | MDP anti-rollback | -EACCES | tests/host/test_phase1_security_gate.c |
| Interrupted update | MDP lifecycle reconcile | RECOVERY | tests/host/test_phase1_security_gate.c |
| Tampered identity/config | MDP CRC | -EBADMSG | tests/host/test_phase1_security_gate.c |
| Failed key validation | MDP key lifecycle / digest | refuse usable/revoked | tests/host/test_phase1_security_gate.c |
| Debug lock / RoT evidence | Board lab | Evidence flags only after lab fill | `ESP32S3_PHASE1_LAB_PROCEDURE.md`; hooks API |
