# Product register — UI configuration

**Source of truth:** `Medical_IoT_Master_Product_Register_v1.xlsx` (78 products, 8 divisions).

**Import:** `python scripts/import_product_register.py` regenerates:

- `docs/architecture/PRODUCT_REGISTER_V1.csv`
- `app/src/core/mdp_product_register.inc`

## Model

| Layer | Role |
|---|---|
| Excel Product Register | Catalogue of intended products (MDP-P01 … MDP-I13) |
| Division → `mdp_intended_use_class` | Maps register division to runtime work role |
| `mdp_ui_configure_product(product_id)` | UI selects a catalogue row |
| Persisted `selected_product_id` + `work_role` | Config schema v4+ |

## Division → use class

| Register division | `mdp_intended_use_class` |
|---|---|
| Patient Monitoring | `MDP_USE_CLASS_PATIENT_MONITOR` |
| Diagnostics & Laboratory | `MDP_USE_CLASS_DIAGNOSTIC_LAB` |
| Maternal & Neonatal | `MDP_USE_CLASS_MATERNAL_NEONATAL` |
| Home & Wearable | `MDP_USE_CLASS_HOME_WEARABLE` |
| Emergency & Respiratory | `MDP_USE_CLASS_EMERGENCY_RESPIRATORY` |
| Surgical & Infusion | `MDP_USE_CLASS_SURGICAL_INFUSION` |
| Rehabilitation & Assistive | `MDP_USE_CLASS_REHAB_ASSISTIVE` |
| Hospital Infrastructure | `MDP_USE_CLASS_HOSPITAL_INFRA` |

## API

- `mdp_product_register_count` / `mdp_product_register_at` / `mdp_product_register_find`
- `mdp_ui_configure_product(const char *product_id)` → sets work role + persists product id
- Class-only path remains: `mdp_ui_configure_work_role` (clears `selected_product_id`)

## Safety

Catalogue `requires_adr0007` flags high-risk products (AED, ventilator, infusion, anesthesia, dialysis, …). UI selection does **not** confer clinical clearance (ADR-0001).

## Requirement anchors

- DEVMGMT-002 configuration profiles (runtime product selection)
- APPFW-000 module registration from derived work role
- CORE-012 runtime feature/dependency management
