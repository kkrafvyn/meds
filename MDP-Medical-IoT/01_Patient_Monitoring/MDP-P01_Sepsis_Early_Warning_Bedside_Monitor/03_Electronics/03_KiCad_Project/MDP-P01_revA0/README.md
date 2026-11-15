# MDP-P01 A0 — bench research carrier

Open MDP-P01.kicad_pro. Project-local symbol/footprint tables make libraries relocatable. Keep all files and MDP_P01.pretty together. Target is KiCad 9; tool checks used installed KiCad 10.0.5. KiCad 9 opening remains untested.

28 components plus four mechanical holes; 29 nets; 100 x 85 mm provisional outline. Editable, net-connected schematic and PCB placement draft. Zero tracks, zero copper zones. No fabrication outputs generated. Functional box-style symbols are used, including passives; this is an initial circuit draft, not a complete detailed monitor design.

USB power via socketed Pico only. All external signals 3.3V logic/common ground. External sensor modules, display, SD card and sounder are unselected. Do not infer that bare named sensor ICs are mounted or directly compatible. NO PATIENT CONNECTION. Review connector order and module supplies before connecting any external board.

See docs/ for requirements, architecture/block diagram, component sources and workspace inspection. See review/ for actual tool reports, schematic PDF, placement SVG and connectivity checks. ERC/DRC are file/rule checks, not electrical verification or clinical validation. Schematic GPIO pin types are broad and no firmware overlay has been implemented.
