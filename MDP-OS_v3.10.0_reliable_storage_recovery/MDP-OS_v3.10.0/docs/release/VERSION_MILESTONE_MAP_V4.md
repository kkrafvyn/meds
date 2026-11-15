# Version milestone map (v4)

Baseline: **4.0.0-SW** (software platform) + **4.1.0** (software feature band). Hardware qualification remains deferred.

## Band map

| Band | Theme | Status |
|---|---|---|
| 3.11–3.16 | Security → connectivity → control set → host API closures | Done (historical) |
| **4.0.0-SW** | Software platform release; G3–G7 N/A deferred | Done |
| **4.1.0** | Software features: gateways, protocol stubs, HMI/fleet/storage soft, AI hooks, QMS index, UI work-role/catalogue | Done |
| 4.0.x / 4.1.x maint | Software maintenance on SW track | As needed |
| 4.2-HW+ | Physical G3–G7 when lab resumes | Deferred |

## 4.1.0 software streams

- MEDDATA-009/010 encode stubs (HL7, IEEE 11073); DICOM deferred
- CONN-012…015 MQTT/HTTPS/WS/CoAP interface stubs (no radio)
- HMI-015…017 policy helpers
- STOR-006/009 retention + wear counters (host); STOR-008 deferred
- DEVMGMT-002 UI work-role + product register catalogue; DEVMGMT-011/016, DIAG-005 usage/decommission/remote log
- AI-016/017 provenance + regression hook; AI-003/004 deferred
- QMS-009 soft traceability index

## Resume rule

Cite `requirement_id` on every firmware/docs change. Hardware lab PRs stay out of the 4.0-SW / 4.1 track unless explicitly reopening deferred gates.
