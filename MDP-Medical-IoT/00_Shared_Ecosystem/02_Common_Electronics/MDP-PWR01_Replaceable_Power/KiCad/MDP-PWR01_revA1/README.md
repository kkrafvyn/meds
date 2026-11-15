# MDP-PWR01 A1 replaceable dual-rail SMD power card

73x50mm routed engineering draft with separate AP63205 5V and AP63203 3V3 buck circuits, protected nominal12V pass-through, input PTC/diode and power LED. All19 electrical components use SMD footprints; mounting holes are mechanical. Two regulator loops need independent placement/return/thermal review and real startup/load/fault testing. Exact inductor/fuse/capacitor MPNs remain preliminary.

IF-PWR v0.2 J2 is BM08B-GHS-TBT candidate:1/2GND,3/4+3V3,5/6+5V,7/8VIN_PROT. Main board leaves pins7/8 unused. Main and power cards share this numbering; verify cable mating orientation before assembly. Header model and connector-current rating must be confirmed. Do not assume equal sharing of duplicated contacts.

Provisional combined budget:3V3 300mA,5V300mA,VIN_PROT300mA. ESP/display peak demand may exceed this and must be measured before release. This budget is not electronically enforced by the draft. Independent receiving-card overvoltage/current/reverse-feed protection remains required; power-card replacement alone cannot guarantee that a destructive regulator failure spares the other cards. No isolated medical supply, battery charger or hot-swap is implemented.

Power off and disconnect every supply/debug path before removal. Confirm residual rails discharged and patient use disabled. This is a repair/service architecture only, not a live hot-swap design. A0 six-pin single-rail card is superseded and is not cable-compatible with IF-PWR v0.2.

Source: https://www.diodes.com/datasheet/download/AP63200-AP63201-AP63203-AP63205.pdf . Fixed-rail starting values do not establish actual circuit performance. No circuit verification, fault containment, clinical safety or fabrication readiness claimed. KiCad9 runtime untested; checks use KiCad10.


Current review (2026-11-09): routed candidate; KiCad10.0.5 DRC, disconnected-net and schematic-parity findings all zero. See review/drc.json and board_integrity.json. These automated reports do not verify circuit behavior. No ground planes are included yet; supply/return geometry, trace current/temperature margins, regulator hot loops, controller decoupling placement, EMC and fault protection still need manual redesign/review and bench evidence. This package is not released for fabrication or patient use.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
