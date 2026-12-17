# MDP OS — corrected plan for all 78 devices

Revision 2 · 19 November 2026 · engineering plan; firmware unchanged.

## Agreed outcome

Develop one shared MDP OS for the entire 78-product programme. Each product uses a versioned configuration describing its hardware, required measurements, behavior, display and alarms. The device identifies supported installed modules, shows what is missing, and offers only roles its hardware is allowed to perform.

TFT operation and local browser setup are the default. Wi-Fi setup is available through a physically enabled, protected local access point. Joining an ordinary network, a hospital network or a remote service is optional. Local acquisition and protective functions must have defined offline behavior.

Reuse the Tasmota-style setup and inventory foundations already present. The first release scope is local setup, module inventory, product configuration, diagnostics, persistence and recovery. MQTT, centralized fleet management and additional automation follow working local integration. Generic automation must not bypass product limits or control therapy through unrestricted commands.

## Corrections to the earlier plan

- All 78 products are design targets. Catalogue coverage is complete; actual compatibility has not been established for any product by this review.
- The 17/34/23/4 groups are provisional work-planning buckets, not a completed processor assessment. Camera devices may fit an ESP at selected resolutions/rates; decide after specifying and measuring their workload. Ultrasound has a dedicated acquisition hardware requirement in the proposed architecture.
- One source platform does not guarantee one identical binary for every processor. Aim for one common image on compatible ESP32-S3 board revisions, with compiled driver sets selected at runtime. Different processors, resource limits or independent controllers may require coordinated image variants from the shared platform.
- Runtime configuration selects supported drivers and pipelines already present in the image. It does not install arbitrary code, invent an acquisition algorithm, or rewrite fixed PCB wiring.
- Discovery identifies modules and available capabilities. A technician confirms the allowed product role. Installed hardware alone cannot determine intended use, population or patient assignment.
- Compatibility and release are separate: identification, successful build and bench operation are distinct evidence stages. None establishes clinical safety or fabrication readiness.

## System flow

Known board revision -> safe module identification -> supported driver binding -> capability inventory -> evaluate product requirements -> explain available/blocked roles -> technician applies a role -> initialize and self-check -> persist approved engineering configuration -> local operation.

If a product cannot be supported, retain an explicit blocked state and actionable reason. Do not silently substitute another sensor, omit a required channel or report stale readings as current.

## Architecture to implement

1. **Board contract:** controller/PCB revision, legal pins and buses, connector levels, supply limits, interrupt/reset/enable semantics, reserved pins and resource budgets. Board configuration remains tied to real wiring.
2. **Module contract:** model/revision/instance, safe identity method, driver/protocol version, calibration reference, capabilities and power requirements. Prefer documented OEM identity queries; otherwise add board ID hardware or require a confirmed fixed manifest. An EEPROM ID is an identity hint, not an authentication or qualification guarantee. No arbitrary bus/pin probing.
3. **Product contract:** unique product ID/revision, required/optional channels, units, quality flags, rates, timing limits, population, algorithms, UI, alarms, calibration/consumables, allowed module revisions and power/runtime requirements. All 78 need individual contracts even when they share drivers.
4. **Resolver:** compare the product contract with the board, driver readiness, module revisions, calibration status, resources and product evidence. Return ready-for-engineering, incomplete, incompatible or fault plus reasons. Use versioned named capabilities and instances rather than the current broad bitmap alone.
5. **Runtime product manager:** one authoritative active product state supplies requirements to acquisition, UI, alarms, records and inventory. Replace the present mismatch between runtime role selection and the compiled family profile. Family layouts remain reusable defaults; product-specific behavior must be explicit.
6. **Configuration transaction:** enter service/setup with acquisition stopped and outputs in the product-defined state; validate the candidate configuration; initialize and self-check; commit a versioned record atomically. On failure, restore the last valid configuration when safe or remain in setup/fault. Reject role changes during an active patient session or therapy. Restoring stored therapy settings must never automatically resume delivery.
7. **Data contract:** instance/channel ID, value/waveform, unit, monotonic sample time, sequence, freshness, quality and calibration status. Reject unsupported units and mark disconnected or stale channels invalid. Network time is a separate wall-clock reference.
8. **Fault/recovery contract:** define power-loss restart, brownout, module timeout, missing module, malformed frame, bus failure, alarm failure, storage failure and configuration rollback per product. Replaced modules are rechecked. Replacement means powered-down service unless the exact hardware is designed and tested for hot plugging.
9. **Control boundary:** therapeutic and powered-motion products need explicit actuator limits and product-selected independent protection. Shared watchdog/guard APIs are integration hooks, not proof of an independent safety path. Vendor engines and safety controllers may retain their own firmware.
10. **Management boundary:** authorized local configuration, bounded setup sessions, protected credentials, configuration audit records and version compatibility. Authenticated networking and update/rollback are separate integration milestones. No irreversible security provisioning is included in this planning change.

## Work packages and completion checks

**WP1 — Freeze the contracts and per-product gaps.**
Deliver versioned schemas, the 78-product requirements register and exact board/module naming. Record unknown numeric requirements rather than inventing defaults. Pass when all IDs are unique, each required capability has a proposed implementation, unsupported combinations have explicit reasons, and every unknown has a next action.

**WP2 — Implement the shared resolver and product manager. Depends on WP1.**
Deliver runtime product selection tied to acquisition requirements, inventory, UI and alarm policy. Tests must cover missing and duplicate modules, unsupported revisions/protocols, wrong units/channel counts, insufficient resources and failed initialization. Pass when one image can select at least two distinct engineering product configurations on compatible hardware, and all invalid combinations are rejected with reasons. This is evidence for the framework, not for all 78 products.

**WP3 — Complete the reference hardware path. Depends on WP1; uses WP2.**
Integrate MB01, one MP01000/MEA01 path, TFT/touch, status LEDs, alarm interface and modular power/battery telemetry. Confirm exact OEM module options and protocol first. Demonstrate cold boot, real readings with timestamps/quality, local configuration, reboot persistence, network-free operation and fault reporting. Eight-hour backup remains a measurement target; missing PMM20 interface information remains a blocker for complete battery integration.

**WP4 — Prove reuse across existing adapters. Depends on WP2 and verified interface contracts.**
Add P05 NIBScan and P09 EG01200 protocol adapters. Demonstrate distinct module identities/capabilities and product policies without changing the OS source for each role. Keep exact electrical bindings: P01/P02 connector pin 5 requests powerdown; P09 pin 5 asserts reset. Perform timeout, malformed-frame, reset, warmup/purge and calibration-status checks appropriate to each module. Do not assume pin-compatible control semantics.

**WP5 — Expand in reusable capability batches. Depends on the working reference path.**
First finish the remaining P01-P14 contracts and corresponding hardware/drivers. Then group other products by reusable acquisition, audio, optical assay, environmental/equipment interfaces, imaging and controlled-output subsystems. Keep all 78 individually tracked; shared work closes only the requirements it actually demonstrates. Wearable variants need their own power/mechanical assessment, and neonatal products need their own population-specific requirements.

**WP6 — Complete dedicated engines and protection paths. Depends on exact product requirements.**
Specify and integrate ultrasound/imaging hardware where measured workload requires it, assay/fluidics hardware, and therapy/motion controllers with independent protection. Treat these as substantial product projects. No promise of completion follows from the existence of an ESP board or product profile.

**WP7 — Record compatibility evidence per product. Runs after each product integration.**
Require exact BOM/board revision and protocol, target build, hardware boot, real acquisition/control evidence, calibration/quality behavior, timing/resource/power measurements, fault recovery and approved configuration behavior. Record security and independent protection evidence where applicable. A product moves stages only when its own evidence exists. Clinical and manufacturing release require separate work outside this engineering compatibility plan.

## Per-device progress states

Use: specified-only -> resolver-checked -> target-built -> hardware-integrated -> bench-compatibility-demonstrated. Record blocked/fault reasons alongside the stage. Never collapse these into a single catalogue-supported flag. Clinical/manufacturing release is outside this sequence.

The JSON and CSV have all 78 IDs, proposed roles/interfaces, current hardware bindings, individual open work, product-manifest IDs, quantitative specification gaps and pending evidence stages. They are planning inputs; the OS does not consume these files yet. Existing prototype adapter drafts are acknowledged separately from verified driver integration.

## Scope and missing decisions

P01 remains adult hospital-ward monitoring; no adult assumption is transferred to other products. For most products, population, measurement modality/range/accuracy, rates, maximum latency, memory/record duration, battery/runtime, consumables, calibration, OEM protocol/licensing and actuator limits remain open. The proposed architecture is conditional on resolving these requirements.

The immediate next implementation is WP1 followed by WP2, with WP3 providing hardware evidence. Firmware remains unchanged by this plan revision. This document does not promise that all 78 products can be completed or clinically deployed within the remaining programme deadline.

## Source evidence

The inspected OS has catalogue entries for all 78 devices, local HTTP setup/configuration routes, discovery callbacks and inventory states. app/CMakeLists.txt and mdp_profile.c still select one compiled family profile; mdp_work_role.c uses broad family mappings and a no-op primary initializer. mdp_appfw.h explicitly describes the registration contract as a stub. Exact inspected source hashes are retained in the JSON; they are evidence of source inspection, not runtime verification.

The existing delivery register provides preliminary engineering roles/interfaces. P01/P02 now use the MP01000/MEA01 proposal, P05 NIBScan/NIB01 and P09 EG01200/CAP01; those four entries override historical draft sensor choices in this plan only. Other rows remain unconfirmed engineering proposals.

Hardware configuration reference: [Zephyr devicetree](https://docs.zephyrproject.org/latest/build/dts/intro.html). ESP security integration references: [secure boot](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/security/secure-boot-v2.html), [flash encryption](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/security/flash-encryption.html). These platform features are not established as enabled or verified in this project.
