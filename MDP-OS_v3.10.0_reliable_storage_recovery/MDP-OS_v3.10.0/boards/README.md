# MDP-OS Board Matrix (v1.2.0)

- `board_matrix.json` is the canonical board-target source of truth.
- `board_matrix.csv` is the spreadsheet-friendly export.
- `../docs/boards/BOARD_SUPPORT_MATRIX.md` describes targets, caveats, build commands and qualification gates.

The matrix contains **74 Zephyr target configurations across 13 normalized families**: 49 primary, 23 optional and 2 virtual. The 74 entries are not 74 distinct physical boards; they include core variants, companion images, secure/non-secure profiles and alternate boot configurations.

Inclusion means the upstream Zephyr target is documented and selected for MDP-OS porting. It does not mean MDP-OS has been cross-compiled or physically validated. `mdp_port_status` remains `selected_not_cross_built` until evidence is recorded.

`build_mode` is `standard` or `sysbuild`. The matrix scripts honor that field. Optional and virtual targets are excluded from default builds. The `p01_sepsis` profile remains restricted to the ESP32-S3 DevKitC target with its P01-specific overlay.
