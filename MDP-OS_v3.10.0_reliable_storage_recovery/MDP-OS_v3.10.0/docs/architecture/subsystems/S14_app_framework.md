# S14 — Medical device application framework

**Subsystem ID:** S14  
**Requirement prefix:** APPFW-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S14 (Medical device application framework) as defined for MDP-OS 4.0.

## Capabilities

- Patient monitoring framework
- ECG interfaces
- PPG/SpO2 interfaces
- NIBP interfaces
- Respiratory interfaces
- Temperature interfaces
- Glucose interfaces
- Infusion control framework
- Ventilation control framework
- AED control framework
- Laboratory analyzer framework
- Maternal/fetal framework
- Neonatal framework
- Rehab framework
- Hospital infrastructure framework
- Device-specific alarm/control policies

## Dependencies

S02-S13 as selected by product

## Existing interfaces (v3.14.0)

`mdp_profile.h, profile_*.c, docs/profiles/*`

## Maturity (v3.14.0)

documented templates / profile scaffolds

## Acceptance tests

Host: profile gate. Product pack: filled evidence. High-risk: ADR-0007.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `APPFW-`.
