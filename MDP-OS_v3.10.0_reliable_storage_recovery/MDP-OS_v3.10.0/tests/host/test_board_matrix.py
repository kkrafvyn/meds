#!/usr/bin/env python3
"""Static integrity checks for the MDP-OS upstream board support matrix."""
from __future__ import annotations
import csv
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
MATRIX = ROOT / "boards" / "board_matrix.json"
CSV = ROOT / "boards" / "board_matrix.csv"
EXPECTED_FAMILIES = {
    "ESP32", "ESP32-C/RISC-V", "STM32", "Nordic nRF", "RP2040",
    "RP2350", "Arduino", "RISC-V", "NXP", "TI SimpleLink",
    "Silicon Labs", "Infineon PSoC Edge", "Renesas RA",
}


def main() -> int:
    data = json.loads(MATRIX.read_text(encoding="utf-8"))
    assert data["schema_version"] == 2
    assert data["version"] == "1.2.0"
    assert data["zephyr_baseline"] == "v4.5.0"
    boards = data["boards"]
    assert len(boards) == 74, f"Expected 74 selected target configurations, got {len(boards)} entries"
    ids = [b["id"] for b in boards]
    targets = [b["build_target"] for b in boards]
    assert len(ids) == len(set(ids)), "Duplicate board IDs"
    assert len(targets) == len(set(targets)), "Duplicate Zephyr build targets"
    families = {b["family"] for b in boards}
    assert EXPECTED_FAMILIES.issubset(families), f"Missing families: {EXPECTED_FAMILIES - families}"
    for board in boards:
        for field in ("id", "family", "vendor", "board_name", "build_target", "architecture", "soc", "role", "build_tier", "build_mode", "upstream_maintenance", "docs", "capabilities", "mdp_port_status"):
            assert board.get(field), f"{board.get('id', '<unknown>')}: missing {field}"
        assert board["docs"].startswith("https://docs.zephyrproject.org/"), board["docs"]
        assert board["role"] in {"hardware_reference", "companion_core", "virtual_test"}
        assert board["build_tier"] in {"primary", "optional", "virtual"}
        assert board["build_mode"] in {"standard", "sysbuild"}
        assert board["upstream_maintenance"] in {"maintained", "no_active_maintainer", "not_rechecked_in_v1_2"}
        assert isinstance(board["capabilities"], list) and board["capabilities"], f"{board['id']}: capabilities must be a non-empty list"
        assert board["mdp_port_status"] in {"selected_not_cross_built", "cross_built_not_hardware_tested", "hardware_smoke_tested", "qualified_for_profile"}
    tier_counts = {tier: sum(1 for b in boards if b["build_tier"] == tier) for tier in ("primary", "optional", "virtual")}
    assert tier_counts == {"primary": 49, "optional": 23, "virtual": 2}, f"Unexpected target tier breakdown: {tier_counts}"
    role_counts = {role: sum(1 for b in boards if b["role"] == role) for role in ("hardware_reference", "companion_core", "virtual_test")}
    assert role_counts == {"hardware_reference": 58, "companion_core": 14, "virtual_test": 2}, f"Unexpected target role breakdown: {role_counts}"
    required_targets = {
        "esp32s3_devkitc/esp32s3/procpu",
        "esp32c5_devkitc/esp32c5/hpcore",
        "esp32h2_devkitm/esp32h2",
        "esp32c61_devkitc/esp32c61",
        "esp32s3_box3/esp32s3/appcpu",
        "esp32p4x_function_ev_board/esp32p4/hpcore",
        "esp32p4x_function_ev_board/esp32p4/lpcore",
        "nucleo_h563zi",
        "nucleo_g474re",
        "nucleo_g491re",
        "nucleo_u545re_q/stm32u545xx",
        "nucleo_wl33cc1/stm32wl33xx",
        "b_u585i_iot02a/stm32u585xx",
        "nucleo_n657x0_q/stm32n657xx/sb",
        "nrf52840dk/nrf52840",
        "nrf5340_audio_dk/nrf5340/cpuapp",
        "nrf54l15dk/nrf54l15/cpuapp",
        "nrf54lv10dk/nrf54lv10a/cpuapp",
        "nrf54lv10dk/nrf54lv10a/cpuflpr",
        "xiao_nrf54lm20a/nrf54lm20a/cpuapp",
        "xiao_nrf54lm20a/nrf54lm20a/cpuflpr",
        "nrf9151dk/nrf9151",
        "nrf7002dk/nrf5340/cpuapp",
        "frdm_mcxn947/mcxn947/cpu0",
        "frdm_rw612",
        "frdm_imxrt1152/mimxrt1152",
        "frdm_imxrt700/mimxrt798s/cm33_cpu0",
        "frdm_imxrt700/mimxrt798s/cm33_cpu1",
        "arduino_nicla_sense_me",
        "arduino_nicla_vision/stm32h747xx/m7",
        "rpi_pico2/rp2350a/m33_0",
        "xiao_rp2350/rp2350a/hazard3_0",
        "cc1352p7_lp",
        "lp_em_cc2340r5/cc2340r5",
        "xg24_dk2601b",
        "kit_pse84_ai/pse846gps2dbzc4a/m55",
        "aik_ra8d1",
        "maix_m0s_dock/bl616c50q2i",
        "qemu_riscv32",
        "qemu_riscv64",
    }
    assert required_targets.issubset(set(targets)), f"Missing required targets: {required_targets - set(targets)}"
    sysbuild_targets = {b["build_target"] for b in boards if b["build_mode"] == "sysbuild"}
    assert sysbuild_targets == {
        "nrf54l15dk/nrf54l15/cpuflpr",
        "kit_pse84_ai/pse846gps2dbzc4a/m55",
        "esp32p4x_function_ev_board/esp32p4/lpcore",
        "nrf54lv10dk/nrf54lv10a/cpuflpr",
    }, f"Unexpected sysbuild target set: {sysbuild_targets}"
    p01 = [b for b in boards if b["build_target"] == "esp32s3_devkitc/esp32s3/procpu"]
    assert len(p01) == 1 and p01[0]["build_mode"] == "standard"
    assert all(b["role"] != "virtual_test" or b["build_tier"] == "virtual" for b in boards)
    assert all(b["role"] != "companion_core" or b["build_tier"] == "optional" for b in boards)
    with CSV.open(encoding="utf-8", newline="") as f:
        csv_rows = list(csv.DictReader(f))
    assert len(csv_rows) == len(boards), "CSV and JSON row counts differ"
    assert {r["id"] for r in csv_rows} == set(ids), "CSV IDs differ from JSON"
    assert (ROOT / "app" / "src" / "boards" / "mdp_board_zephyr.c").exists()
    assert (ROOT / "app" / "src" / "boards" / "mdp_board_sensors_zephyr.c").exists()
    print(f"Board matrix checks passed: {len(boards)} target configurations across {len(families)} families; tiers={tier_counts}; roles={role_counts}; sysbuild={len(sysbuild_targets)}")
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (AssertionError, KeyError, json.JSONDecodeError) as exc:
        print(f"Board matrix validation failed: {exc}", file=sys.stderr)
        raise SystemExit(1)
