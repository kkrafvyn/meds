# Product application catalogue v4

Maps `mdp_profile.h` intended-use classes and capability flags to APPFW modules.  
**Catalogue entry ≠ market clearance.** Platform module status ≠ product programme status.

## Intended-use class → APPFW modules

| `mdp_intended_use_class` | Primary APPFW modules | Evidence pack template | ADR-0007 required |
|---|---|---|---|
| `MDP_USE_CLASS_ENGINEERING` | (none clinical) | n/a | No |
| `MDP_USE_CLASS_PATIENT_MONITOR` | APPFW-001, 002, 003, 005, 006, 016 | `docs/profiles/patient_monitor/` | No (unless therapy) |
| `MDP_USE_CLASS_DIAGNOSTIC_LAB` | APPFW-011, 016 | `docs/profiles/portable_diagnostics/` | No |
| `MDP_USE_CLASS_MATERNAL_NEONATAL` | APPFW-012, 013, 016 | `docs/profiles/maternal_neonatal/` | Case-by-case |
| `MDP_USE_CLASS_HOME_WEARABLE` | APPFW-001, 003, 016 | `docs/profiles/wearable_monitor/` | No |
| `MDP_USE_CLASS_EMERGENCY_RESPIRATORY` | APPFW-009, 010, 016 | `docs/profiles/home_emergency/` | **Yes** (vent/AED) |
| `MDP_USE_CLASS_SURGICAL_INFUSION` | APPFW-008, 016 | `docs/profiles/infusion_surgical/` | **Yes** |
| `MDP_USE_CLASS_REHAB_ASSISTIVE` | APPFW-014, 016 | `docs/profiles/rehab_assistive/` | Case-by-case |
| `MDP_USE_CLASS_HOSPITAL_INFRA` | APPFW-015, 016 | `docs/profiles/hospital_infra/` | No |

## Capability flags → modules

| Capability flag | Typical modules |
|---|---|
| `MDP_CAP_ECG` | APPFW-002 |
| `MDP_CAP_PPG` | APPFW-003 |
| `MDP_CAP_TEMPERATURE` | APPFW-006 |
| `MDP_CAP_RESPIRATION` | APPFW-005 |
| `MDP_CAP_BLOOD_PRESSURE` | APPFW-004 |
| `MDP_CAP_AI` | S05 advisory only (ADR-0005) |
| `MDP_CAP_LOCAL_STORAGE` | S09 |
| `MDP_CAP_CONNECTIVITY` | S06 |
| `MDP_CAP_IMAGING` | MEDDATA-011 (DICOM) if claimed — often post-4.0.0 |

## Platform vs product status columns

| Family | Platform module status (v3.14) | Product programme status |
|---|---|---|
| Patient monitoring | documented / partial scaffolds | product_owned — pack template only |
| ECG / PPG | scaffolded drivers/streams | product_owned clinical V&V |
| NIBP / glucose | documented gap | product_owned |
| Infusion / ventilation / AED | documented framework IDs only | product_owned + **ADR-0007** safety island |
| Lab / maternal / neonatal / rehab / infra | documented templates | product_owned |

## High-risk families (ADR-0007)

- AED control (`APPFW-010`)
- Ventilation control (`APPFW-009`)
- Infusion control (`APPFW-008`)

These require an independent safety path that does not depend on S05 AI or S06 connectivity for protective authority.

## 4.0.0 claim discipline

Platform 4.0.0 may claim a subset of families (e.g. monitoring frameworks) while leaving therapy-class APPFW as post-4.0.0 or product-gated — only if stated in `MDP_OS_4_0_0_RELEASE_CONDITIONS.md` and the register.
