# MDP-P01 A2 ESP32-S3 — routed engineering draft

2026-11-09. Hardware-only continuation. A0/Pico and A1/ESP revisions are preserved. Firmware work is paused.

The current represented netlist has been routed on two copper layers, with 428 track segments and 23 vias. KiCad10.0.5 DRC reports zero violations, zero unconnected items, and zero footprint errors under current project rules. Default ignored checks remain listed in the report, including missing courtyards. This is not a complete electronics or fabrication review.

Board reader checks all 111 assigned pad-net connections against the design manifest, with no mismatches. The schematic is unchanged from A1, whose KiCad10 ERC report shows zero findings. A2 keeps the KiCad9-era file header and project-local library geometry; KiCad9 itself has not been tested. Do not assume opening/saving in KiCad10 preserves KiCad9 compatibility.

Changes: routed the represented remaining nets using a local routing tool and manual cleanup; aligned the project-local footprint geometry with board geometry; moved the DevKit body outline to F.Fab; moved J8 reference text; added mounting-hole references. The last PPG interrupt route runs around the board perimeter and needs signal-integrity review if used for timing-sensitive operation.

## Engineering work still open

- Exact DevKit board/module and socket fit, antenna clearance and keepout, module-overhang/enclosure clearances. No antenna copper keepout is finalized.
- Grounding and return-path review: routed ground traces are present, but there is no ground plane. Power trace widths, RF/display/SD current pulses, regulator headroom and decoupling placement require review. Autorouting used general 0.25mm traces, not a completed power-distribution design.
- Sensor modules are external and unselected; named sensor ICs are not implemented as complete on-board circuits. Connector keying, cable lengths, protection, level translation and exact module supplies remain unresolved.
- ECG simulator input conditioning, ADC range/attenuation, anti-aliasing, patient front end and isolation remain unresolved. No patient connection.
- Independent alarm/fault behavior, watchdog startup/USB auto-reset interaction and physical testing remain open. Schematic uses functional box symbols and broad GPIO electrical types.
- PCB manufacturing stackup, tolerances, mounting clearance, thermal/EMC behavior, hardware measurements and full design review are not established.

No electrical operation, clinical safety, fabrication readiness or design verification is claimed. Zero DRC findings applies only to the geometry/netlist and rules represented in these files.
