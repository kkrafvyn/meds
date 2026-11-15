# S07 — Display and HMI

**Subsystem ID:** S07  
**Requirement prefix:** HMI-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S07 (Display and HMI) as defined for MDP-OS 4.0.

## Capabilities

- Multiple independent display contexts
- LVGL integration
- Display driver abstraction
- Touch abstraction
- Touch calibration
- Orientation management
- Configurable UI layouts
- Independent rendering
- Display health monitoring
- Brightness management
- Accessible alarms
- Audio/visual alarm UI
- Physical control interfaces
- UI resource management
- UI responsiveness monitoring
- Display-failure fallback
- Localization

## Dependencies

S01, S03 for alarm presentation policy

## Existing interfaces (v3.14.0)

`mdp_display*.h, mdp_ui.h, mdp_waveform_view.h, boards/display_panels`

## Maturity (v3.14.0)

scaffolded

## Acceptance tests

Host: UI policy where applicable. Lab: panel/touch. Link QUAL-356.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `HMI-`.
