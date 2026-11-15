# Work role — UI configuration

**Policy:** The kind of work the device performs is chosen **when configuring in the UI**, not solely by compile-time `MDP_PROFILE`.

## Model

| Layer | Role |
|---|---|
| Build / `MDP_PROFILE` | Capability ceiling, linked sensors/drivers, evidence pack templates |
| UI configure (`mdp_ui_configure_work_role`) | Selects runtime intended-use / work role |
| UI configure (`mdp_ui_configure_product`) | Selects a catalogue Product ID → derives work role |
| Persisted `work_role` + `selected_product_id` | Survives reboot (config schema v4+) |
| Apply | Sets UI layout + registers primary APPFW module |

See also [PRODUCT_REGISTER_UI_CONFIGURATION.md](PRODUCT_REGISTER_UI_CONFIGURATION.md).

## API

- `mdp_ui_configure_work_role(enum mdp_intended_use_class)`
- `mdp_ui_configure_product(const char *product_id)`
- `mdp_work_role_get` / `mdp_work_role_apply` / `mdp_work_role_is_configured`

## Safety

High-risk roles (infusion, emergency/respiratory) set `requires_adr0007` in the selection table. UI selection does **not** confer clinical clearance (ADR-0001).

## Requirement anchors

- DEVMGMT-002 configuration profiles (runtime)
- APPFW-000 module registration from selected role
- CORE-012 runtime feature/dependency management
