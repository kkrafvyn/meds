# Platform traceability index (soft — QMS-009)

Generated for the **4.0.0-SW / 4.1.0** software track. This is an index into `docs/release/REQUIREMENTS_REGISTER.csv`, not an executed V&V campaign.

## How to use

1. Filter the register by `subsystem` / `requirement_id`.
2. Confirm `implementation_status` and `evidence_artifact`.
3. Hardware lab rows (`deferred_until_gate`) are out of the SW claim.

## Soft coverage snapshot

| Area | Prefix | SW-track posture |
|---|---|---|
| Architecture control | CTRL-400 / CTRL-410 | verified (document) |
| Release G10 | REL-400 / REL-410 | verified (SW-track approver records) |
| Core / services | CORE- | host_tested where implemented |
| Meddata | MEDDATA- | host_tested encode/outbox/privacy; DICOM deferred |
| Connectivity protocols | CONN-012…015 | host_tested stubs (no RF) |
| Device management | DEVMGMT-002 | host_tested UI work-role + product catalogue |
| Safety host | SAFE- | host_tested contracts; lab deferred |
| Security host | SEC- | host Phase1; lab deferred |
| Storage host | STOR- | host recovery/policy; flash power-cut deferred |
| APPFW | APPFW- | registration host_tested; clinical product_owned |
| QMS templates | QMS-/QUAL- | templates present; campaigns not executed |

## Non-claim

Filling this index does not constitute IEC 62304 / ISO 14971 completion for a marketable device.
