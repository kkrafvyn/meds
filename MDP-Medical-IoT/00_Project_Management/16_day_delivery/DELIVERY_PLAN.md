# 16-day engineering delivery plan

User-confirmed objective: design packages and buildable firmware for all 78 catalogue products, using ESP controllers for now. Working deadline: November 24, 2026 (16 elapsed days after November 8); no hardware assembly or clinical qualification is included in this delivery target. Completion is not promised by the calendar alone.

## Schedule and checkpoints

- Nov 8–9: establish exact scope for all 78, baseline source/toolchain tests, ESP reference build, shared pin/power/interface rules; migrate P01 from Pico to ESP. Freeze module choices for the first device group.
- Nov 10–12: patient-monitoring and simple infrastructure sensing packages; product-specific requirements, circuits, firmware acquisition and faults. First complete end-to-end P01 engineering review.
- Nov 13–15: diagnostics and home/wearable groups; resolve specialist analog, electrochemical, optical and camera dependencies. Do not replace missing front ends with generic controller copies.
- Nov 16–18: maternal/neonatal, respiratory/emergency, infusion/therapy and rehabilitation groups. Identify dedicated hardware dependencies and implement simulator paths separately from real acquisition/control.
- Nov 19–21: finish reviewed circuit/layout drafts and driver/application integration, automated ESP build matrix and fault tests. Reassess each product's remaining work against evidence, not folder counts.
- Nov 22–23: review consistency between pin maps, schematics, build configuration, BOMs and source; close build/rule failures; package logs and unresolved limitations.
- Nov 24: deliver the actual completed packages and an explicit incomplete/deferred list. A buildable common baseline is tracked separately from functional firmware for each product.

## Working rules

The product_delivery_register contains one row per actual product, with independent design, build and bench-test states. All 78 currently have engineering briefs; most have no circuit design. Broad family profiles are reusable starting points, not complete device implementations. Shared boards may be referenced by multiple products only when each product's specific circuitry and interfaces are documented.

Do not generate 78 renamed copies and count them as completed devices. Product firmware completion requires product behavior and actual target-build evidence; catalogue selection alone does not satisfy it. Specialist devices may need dedicated AFEs, FPGAs, imaging processors, energy-delivery hardware or independent controllers beyond ESP. Clinical validation and fabrication readiness remain separate.

## Immediate work

Fix the existing ESP build blockers; confirm all host tests; finish the ESP P01 pin contract and carrier; add reproducible product-aware build selection; compile and retain evidence. Existing firmware tree contains later v4.1 source despite its v3.10 folder name. Preserve those changes.
