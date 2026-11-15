#!/usr/bin/env python3
"""Import Medical_IoT_Master_Product_Register_v1.xlsx into MDP-OS docs + C table."""

from __future__ import annotations

import csv
from collections import Counter
from pathlib import Path

import openpyxl

XLSX = Path(r"c:\Users\ponk3\Desktop\meds\MDP-Medical-IoT\Medical_IoT_Master_Product_Register_v1.xlsx")
ROOT = Path(__file__).resolve().parents[1]
CSV_OUT = ROOT / "docs" / "architecture" / "PRODUCT_REGISTER_V1.csv"
INC_OUT = ROOT / "app" / "src" / "core" / "mdp_product_register.inc"

DIV_MAP = {
    "Patient Monitoring": "MDP_USE_CLASS_PATIENT_MONITOR",
    "Diagnostics & Laboratory": "MDP_USE_CLASS_DIAGNOSTIC_LAB",
    "Maternal & Neonatal": "MDP_USE_CLASS_MATERNAL_NEONATAL",
    "Home & Wearable": "MDP_USE_CLASS_HOME_WEARABLE",
    "Emergency & Respiratory": "MDP_USE_CLASS_EMERGENCY_RESPIRATORY",
    "Surgical & Infusion": "MDP_USE_CLASS_SURGICAL_INFUSION",
    "Rehabilitation & Assistive": "MDP_USE_CLASS_REHAB_ASSISTIVE",
    "Hospital Infrastructure": "MDP_USE_CLASS_HOSPITAL_INFRA",
}

# Therapy / life-support product names — not passive "… Monitor" of such equipment.
ADR_NAME_MARKERS = (
    "aed",
    "defibrill",
    "ventilat",
    "infusion pump",
    "analgesia pump",
    "insulin pump",
    "anesthesia",
    "syringe infusion",
    "volumetric infusion",
)


def product_requires_adr(division: str, product_name: str) -> bool:
    if division in ("Emergency & Respiratory", "Surgical & Infusion"):
        return True
    name_l = product_name.lower()
    # Hospital infrastructure monitors observe equipment; they are not therapy outputs.
    if division == "Hospital Infrastructure" and "monitor" in name_l:
        return False
    return any(marker in name_l for marker in ADR_NAME_MARKERS)


def main() -> None:
    wb = openpyxl.load_workbook(XLSX, read_only=True, data_only=True)
    rows = list(wb["Product Register"].iter_rows(values_only=True))
    products = []
    for r in rows[4:]:
        if not r or not r[0]:
            continue
        products.append(
            {
                "product_id": str(r[0]).strip(),
                "division": str(r[1] or "").strip(),
                "product_name": str(r[2] or "").strip(),
                "draft_intended_use": str(r[3] or "").strip(),
                "device_system_type": str(r[6] or "").strip(),
                "engineering_complexity": str(r[7] or "").strip(),
                "safety_criticality": str(r[8] or "").strip(),
                "priority": str(r[9] or "").strip(),
                "wave": str(r[10] or "").strip(),
                "status": str(r[11] or "").strip(),
            }
        )

    CSV_OUT.parent.mkdir(parents=True, exist_ok=True)
    with CSV_OUT.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(products[0].keys()))
        w.writeheader()
        w.writerows(products)

    INC_OUT.parent.mkdir(parents=True, exist_ok=True)
    with INC_OUT.open("w", encoding="utf-8", newline="\n") as f:
        f.write("/* Auto-generated from Medical_IoT_Master_Product_Register_v1.xlsx — do not edit by hand. */\n")
        for p in products:
            use = DIV_MAP.get(p["division"], "MDP_USE_CLASS_ENGINEERING")
            adr = product_requires_adr(p["division"], p["product_name"])
            pname = p["product_name"].replace("\\", "\\\\").replace('"', '\\"')
            adr_lit = "true" if adr else "false"
            f.write(
                '    {{"{pid}", "{pname}", {use}, {adr}}},\n'.format(
                    pid=p["product_id"], pname=pname, use=use, adr=adr_lit
                )
            )

    print(f"products={len(products)} divisions={dict(Counter(p['division'] for p in products))}")
    print(f"wrote {CSV_OUT}")
    print(f"wrote {INC_OUT}")


if __name__ == "__main__":
    main()
