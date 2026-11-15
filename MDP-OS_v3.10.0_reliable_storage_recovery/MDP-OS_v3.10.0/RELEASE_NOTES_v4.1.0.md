# MDP-OS v4.1.0 (software feature band — hardware still deferred)

Follows **4.0.0-SW**. Hardware G3–G7 remain `deferred_until_gate`.

## Requirements cited

- MEDDATA-009/010 — HL7 / IEEE 11073 encode stubs
- CONN-012…015 — MQTT/HTTPS/WebSocket/CoAP client stubs
- HMI-015…017 — responsiveness, display-failure fallback, locale
- STOR-006/009 — wear telemetry + retention policy
- DEVMGMT-002 — UI work-role / catalogue product configuration (`mdp_ui_configure_work_role`, `mdp_ui_configure_product`)
- DEVMGMT-011/016, DIAG-005 — usage, decommission, remote log queue
- AI-016/017 — provenance + regression check
- QMS-009 — `docs/qualification/PLATFORM_TRACEABILITY_INDEX_V4.md`
- CTRL-410-01 / REL-410-01 — SW-track release notes + approver record

## Runtime configuration

- Config schema **v4** persists `work_role` and `selected_product_id`
- Medical IoT Master Product Register (78 products) imported to `mdp_product_register` catalogue

## Non-claims

No RF qualification, board lab, clinical clearance, full hospital protocol stacks, or 78 product market dossiers. UI/catalogue selection does not confer ADR-0001 clinical clearance.
