# MDP-P01 A3 schematic detailing

2026-11-09. Resistors, capacitors, LED and NMOS now use conventional KiCad9 library graphics and electrical pin definitions. Module/controller headers remain functional symbols. Pin numbers, assigned nets and PCB routing are intended to remain unchanged; compare the exported netlist and reports in review/.

Symbol source: official KiCad libraries, tag9.0.0, Device and Transistor_FET. https://gitlab.com/kicad/libraries/kicad-symbols/-/tree/9.0.0 . CC-BY-SA4.0 with KiCad library exception: https://www.kicad.org/libraries/license/ . These are vendored project-local symbols, not new component selections.

PCB routing is inherited from A2. This revision does not resolve power-distribution/ground-plane design, antenna clearance, exact modules, ECG input/ADC protection, isolation or clinical requirements. See A2_design_limitations.md for the retained limitations. No fabrication readiness or electrical verification is claimed. KiCad9 runtime remains untested; checks use installed KiCad10.
