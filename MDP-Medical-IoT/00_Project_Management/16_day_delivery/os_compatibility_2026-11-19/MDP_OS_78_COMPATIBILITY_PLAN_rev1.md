# MDP OS: compatibility plan for all 78 devices

2026-11-19. Planning and source inspection only. Firmware remains unchanged.
All 78 IDs match the OS catalogue and existing engineering delivery register.
No product has been established as build-tested, bench-compatible, clinically safe or fabrication-ready by this review.
The adjacent CSV/JSON contains one entry per product, proposed interfaces, current binding, blockers and acceptance gates.
Older delivery-register hardware statuses and sensor choices are historical; this plan overrides P01/P02/P05/P09 with current OEM adapter assumptions without changing that register.

## One platform, local first

The shared MDP OS owns local configuration, inventory, UI, records, diagnostics, alarm services and optional networking.
TFT and a physically enabled local Wi-Fi setup portal are the proposed configuration paths; no hospital network or Internet is required for local operation.
Network MQTT/HTTPS backends remain optional integration work. Existing transport contracts are not proof of working telemetry.
Use common source and versioned module contracts. A shared image is a goal for compatible ESP32-S3 board revisions; processor/board variants may require separately built images from the same OS source.
External OEM engines and independent controllers may have their own vendor/control firmware and protocols.
An imaging engine or therapeutic power/control circuit is not supplied by selecting a product in the OS.

## Source findings that must be resolved

1. app/CMakeLists.txt selects one family profile at build time. mdp_profile.c returns that compiled active profile; changing selected_product_id/work_role does not replace all measurement requirements.
2. mdp_work_role.c maps eight divisions to broad module/layout selections. Its primary_init returns success without product implementation. Emergency products map to a ventilation family and surgical products to infusion; these are not valid final per-device behavior mappings.
3. mdp_appfw.h labels registration a docs-first stub. Registration and catalogue presence do not establish a functioning product.
4. The existing capability bitmap describes broad types such as ECG/imaging, not exact analyte, lead count, rate, range, actuator constraints or calibration requirements. Use named, versioned capability descriptors with instances and units rather than stretching the bitmap alone.
5. Sensor discovery has registered identity-probe callbacks and useful inventory states. Safe board-specific callbacks are still needed for the actual OEM modules, battery boards and other interfaces. Passive connectors do not identify a replacement board; add module identity hardware where needed or require an approved manual binding.
6. Generic profile and historical configurator documents differ in maturity. Actual target build/boot evidence, not documentation versions, must decide readiness.

## Proposed runtime contracts (not yet implemented)

- Board manifest: exact PCB ID/revision, CPU, legal pin map, bus instances, electrical levels, connector function, supply constraints and resource budgets. Lock reserved pins. Do not offer unrestricted GPIO reassignment to enable medical functions.
- Module descriptor: stable module instance, model/revision/serial, compatible driver/protocol, capability versions, supply/reset semantics, calibration identity and optional signed identity. Identity is not clinical qualification.
- Product manifest: product ID/revision, required and optional capabilities, channel/rate/unit/latency constraints, acquisition pipeline, UI, alarm policy, calibration/consumables, power limits, permitted module revisions and evidence references.
- Compatibility resolver: evaluate product requirements against recognized hardware, ready drivers, calibration, available resources and product evidence. Return supported-for-engineering, incomplete, incompatible or fault, with reasons. Never infer all clinical functions from one I2C address or a division name.
- Transactional configuration: technician chooses a compatible role, reviews requirements, applies a versioned configuration, and persists only after successful validation; retain/recover the previous configuration on failure. Patient assignment remains a separate workflow.
- Lifecycle: inventory -> identify -> bind driver -> evaluate capabilities -> technician confirms role -> initialize product -> self-check -> engineering operation. Unknown modules remain disabled. Replacement is not permission for hot plugging; only electrically designed and tested slots may allow it.
- Runtime removal/failure: invalidate affected readings, retain timestamps and quality flags, alarm as specified, stop affected control through independent protection where required. Network loss must not disable local monitoring or protective behavior.
- Management: protected setup session, local authorization, configuration audit trail, authenticated remote transport if enabled, secure update/recovery plan and protected credentials. Do not expose a permanent unrestricted setup AP or accept remote therapy commands through generic automation rules.
- Therapy boundary: product-specific independent protection and fault testing are mandatory design work for the control lane. MDP OS APIs and an ESP watchdog do not create an independent safety path.

## Hardware implications

MB01 is the common reference controller, not a proven universal controller for all 78 devices.
Add identity/presence support to replaceable boards as appropriate. Freeze power, ground, signal levels and connector-specific reset/enable behavior before enabling discovery.
The current P09 connector pin 5 asserts reset; P01/P02 pin 5 requests module powerdown. The OS must bind this by exact adapter revision, not a universal GPIO label.
P01/P02 use proposed MP01000/MEA01, P05 uses NIBScan/NIB01 and P09 uses EG01200/CAP01; their protocols/drivers are pending.
BAT01/EN01/BMON01/PWR01 need exact battery/power drivers and the missing PMM20 vendor interface details. Eight-hour runtime remains an unmeasured target.
Compact wearables need their own physical/power variants. Ultrasound needs a dedicated acquisition engine; camera devices need a measured camera/processing budget. Therapy and powered motion need dedicated drivers and independent limits.

## Implementation order after this plan

1. Define versioned board/module/product schemas and a resolver; make P01/P02 runtime requirements consistent with role selection. Keep existing engineering mode available.
2. Deliver one vertical slice on MB01: identified OEM module, display, alarm outputs/feedback, battery status, local configuration, persistent role and offline operation. Build and boot on actual hardware.
3. Integrate P05 and P09 through exact protocol adapters; run missing module, bad identity, unsupported protocol, malformed frame, calibration expiry, sensor fault, reset and power-loss checks.
4. Expand remaining P01-P14 measurement modules; record sample rates, latency, memory, power, electrical and quality evidence per device. Do not carry adult P01 assumptions into neonatal devices.
5. Extend measurement and infrastructure families; define unique drivers, calibration and UI for each analyte, imaging or external equipment protocol.
6. Integrate dedicated control/imaging engines only after their interfaces, independent limits and resource needs are specified. Qualify each product individually; no bulk release from a catalogue test.

## Acceptance and current limitations

Each product needs positive and negative compatibility checks, cold boot, reboot persistence, board-revision mismatch, module removal/replacement policy, data units and quality, calibration status, timing/load, power interruption, offline behavior, alarm fault injection and rollback. Controlled outputs additionally need independent protection evidence.
Clinical populations, exact methods, ranges/accuracy, sample rates, record duration, battery budgets, OEM licensing/protocols, actuators, consumables and jurisdictional requirements are incomplete for most catalogue rows. The matrix preserves these as open engineering requirements.
The audit validator checks ID coverage, unique rows, source/OS catalogue agreement, required fields and conservative evidence flags. It does not compile firmware or test hardware.

## Source references

- OS: docs/architecture/PRODUCT_REGISTER_V1.csv; app/src/core/mdp_product_register.inc; app/CMakeLists.txt; mdp_profile.c; mdp_work_role.c; mdp_inventory.c; mdp_http_portal.c; mdp_appfw.h; mdp_profile.h; mdp_sensor_discovery.h; ADR-0007. Exact file hashes are in the JSON.
- Existing draft engineering requirements: 16_day_delivery/product_delivery_register.csv. Roles and interfaces outside the four current OEM bindings are preliminary inputs, not established designs.
- Zephyr hardware description: https://docs.zephyrproject.org/latest/build/dts/intro.html . Runtime discovery must respect the configured board hardware and available drivers.
- ESP32-S3 security design references (not enabled or verified here): https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/security/secure-boot-v2.html and https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/security/flash-encryption.html . Zephyr build-specific integration still needs verification.
