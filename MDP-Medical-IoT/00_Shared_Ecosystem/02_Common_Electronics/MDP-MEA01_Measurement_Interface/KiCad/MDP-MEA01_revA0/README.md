# MDP-MEA01 replaceable SMD measurement interface - A0

All14 electrical components use SMD footprints. Host-side3V3 UART from main IF-MEAS v0.1 is converted to RS232 with MAX3232EIDR. J1:1GND,2+3V3,3MEAS_TX,4MEAS_RX,5MODULE_OFF. Pin directions refer to main host, not OEM module.

J2 custom three-wire harness:1GND->MP01000 X2pin1,2OEM_TX_RS232->X2pin4,3OEM_RX_RS232->X2pin6. J3 custom module power harness:1GND->X3pin3,2VIN_PROT->X3pin1,3MP_POWERDOWN->X3pin2,4GND->X3pin3. These GH headers are NOT OEM physical mating connectors. Verify orientation, connector families, current revisions and complete harness continuity before connection. CMOS5V, ISP, trigger and patient-side pins remain unused. Raw module-power branch enters J4:1VIN_PROT,2GND.

This is an routed engineering draft with charge-pump capacitors and a module power-down NMOS command. No patient-safety barrier, sensor AFE, independent fallback alarm or galvanic isolation is implemented by this adapter. Patient probes remain connected to the selected Medlab OEM module; its conditions of use and assembled system need review. Power-card branch protection and receiving-card protection are not complete.

Service only with all rails and debug paths disconnected. Distinct pin counts and labels do not replace a reviewed keying and harness-error prevention system. No hot-swap support. No driver or firmware work included.

Sources: https://www.medlab-gmbh.de/english/downloads/mp01000_099.pdf and https://www.ti.com/lit/ds/symlink/max3232e.pdf . Public manual revision must be confirmed with current OEM hardware. No circuit verification, patient readiness or fabrication readiness claimed; KiCad9 runtime untested.


Current review (2026-11-09): routed candidate; KiCad10.0.5 DRC, disconnected-net and schematic-parity findings all zero. See review/drc.json and board_integrity.json. These automated reports do not verify circuit behavior. No ground planes are included yet; supply/return geometry, trace current/temperature margins, regulator hot loops, controller decoupling placement, EMC and fault protection still need manual redesign/review and bench evidence. This package is not released for fabrication or patient use.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
