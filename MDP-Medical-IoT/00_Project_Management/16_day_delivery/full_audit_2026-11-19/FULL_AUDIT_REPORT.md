# MDP full project audit — 19 November 2026

The reference firmware builds, but the one-OS/78-product behavior is not implemented or verified. The audit found 24 open findings, including reproduced functional defects and separate integration/assurance gaps. No firmware or board source fixes were applied.

## Actual verification

- Recursive content scan: 971 text files; 113 firmware C files, 17,181 C lines. Included source files ignored by Git. Manual review concentrated on startup, configuration, discovery/inventory, portal/Wi-Fi, safety, power, acquisition/data, transport, product selection and plan contracts. This is not a claim that every line was manually reviewed.
- Fresh Debug Visual Studio host build and 22/22 registered suites passed. Two omitted sensor suites passed when compiled separately. New fault probes reproduced bugs that the passing suites miss.
- Board-list validator passed for 74 selected targets across 13 families; this is catalogue validation, not 74 compilations.
- Fresh ESP32-S3 DevKitC procpu reference build succeeded with Zephyr 4.5.0. ELF and BIN were generated. Initial missing executable PATH and long Windows output-path failures were resolved for the build process without source edits; the final build used a short isolated output folder. No flashing occurred.
- Link allocation: 677,204-byte binary; DRAM 347,888/399,108 bytes (87.17%). These are build measurements, not actual runtime stack/heap or battery measurements.
- Both extracted browser scripts passed Node syntax checks. This does not establish HTTP input correctness or a browser integration test.
- All ten active schematic/PCB projects passed fresh KiCad 10.0.5 ERC, DRC, unconnected-net and schematic-parity checks under their saved project settings. Native source files were hash-unchanged. Manifest checks: 155 electrical parts, 510 assigned contacts, zero pin/net mismatches and zero non-SMD component contacts; MB01 ground thermal vias are PCB features.
- All 78 product IDs agree across the OS catalogue, engineering register and revision-2 compatibility plan. No per-product physical compatibility is established by that agreement.

## Findings

P1 means address before relying on the affected integration. P2 means resolve during engineering integration. Categories distinguish reproduced/source-confirmed defects from missing implementation and evidence. A defect in a currently unused helper is reported as such, without claiming it already controls a patient device.

### MDP-AUD19-01 · P1 · HTTP handler exceeds its thread stack

Category: confirmed defect.

The current Xtensa compiler reports a 5,312-byte handle_client frame before its caller/callee overhead; the HTTP thread is allocated 4,096 bytes. Requests can overrun the configured stack even though the image links.

Evidence: Cross-compiled the existing portal source with the successful target build flags plus -fstack-usage: handle_client=5312; http_thread_fn=64; send_response=240. No source change.

Source: [mdp_http_portal.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_http_portal.c:24).

Recommended fix: Reduce request/response stack allocations, bound reusable buffers and size the thread from measured worst-case call depth; add stack-usage checks and on-target high-water/fault testing.

### MDP-AUD19-02 · P1 · Inventory rescan deletes earlier I2C detections

Category: confirmed defect.

Both scan APIs reset the shared result_count. Inventory runs the I2C scan then the generic scan, so the second scan erases the first. With no generic probes, a detected I2C device disappears from the browser inventory.

Evidence: Reproduced: after_i2c=1; after_generic=1 instead of 2. I2C-only followed by generic scan yields 0 instead of 1.

Source: [mdp_sensor_discovery.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/sensors/mdp_sensor_discovery.c:138).

Recommended fix: Combine scan results in one transaction or maintain separate per-bus result sets; add mixed-bus and I2C-only inventory regression checks.

### MDP-AUD19-03 · P1 · Failed product save leaves runtime role inconsistent

Category: confirmed defect.

The work role changes before configuration persistence succeeds. An injected save error leaves runtime role emergency/respiratory while configuration remains P01/patient-monitor; the old app registration can also be cleared.

Evidence: Reproduced: rc=-5, runtime_role=5, config_role=1, saved_product=MDP-P01.

Source: [mdp_product_register.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/core/mdp_product_register.c:54).

Recommended fix: Validate and stage the candidate product, commit state coherently, and restore previous role/modules/UI on failure; block role changes during an active session.

### MDP-AUD19-04 · P1 · Latched severe fault can be overwritten by a lower fault

Category: confirmed defect.

Entering storage-degraded after security-blocked replaces current_state while the latched security flag remains. Consumers can receive contradictory current/latched state. This is an API defect; no active therapy path is claimed.

Evidence: Reproduced: SECURITY_BLOCKED -> STORAGE_DEGRADED returns current=3 with latched=1; expected security state=4.

Source: [mdp_safe_state.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_safe_state.c:31).

Recommended fix: Preserve the dominant latched state until an authorized reset, retain concurrent fault causes, and define fault precedence and thread-safety.

### MDP-AUD19-05 · P1 · Actuator feedback arithmetic can accept an extreme mismatch

Category: confirmed defect.

Signed int32 subtraction/negation can overflow, including INT_MIN magnitude handling in command validation. In the audit compiler, opposite extreme values returned success instead of a mismatch. Signed overflow is undefined behavior, so the exact outcome is compiler-dependent.

Evidence: Reproduced with unmodified source at -O0: commanded INT_MAX vs measured INT_MIN returned rc=0. Source also negates commanded INT_MIN.

Source: [mdp_actuator_guard.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_actuator_guard.c:56).

Recommended fix: Use widened checked arithmetic, product-owned units/limits, reject undefined enum values and require explicit nonzero bounds for controlled outputs.

### MDP-AUD19-06 · P1 · Plausibility check accepts NaN and contaminates history

Category: confirmed defect.

NaN bypasses comparison-based range/rate checks and is stored as the last valid sample. Limits themselves are not checked for finite, ordered values. The core measurement validator has a finite check, but this separate API does not.

Evidence: Reproduced: NaN sample returns rc=0/result OK and last_value becomes NaN.

Source: [mdp_sensor_plausibility.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_sensor_plausibility.c:15).

Recommended fix: Reject nonfinite input and invalid limits before updating history; define time-normalized rate checks and recovery after invalid data.

### MDP-AUD19-07 · P1 · Fusion mixes units and removes simulated-data provenance

Category: confirmed defect.

Same-parameter values are averaged without matching units or sample age. MDP_QUALITY_SIMULATED sorts above acceptable, is included, and is relabeled acceptable in the fused output.

Evidence: Reproduced: 37 Cel and 98.6 degF became 67.80 Cel valid=1. A simulated-only input became quality=ACCEPTABLE valid=1.

Source: [mdp_sensor_fusion.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/acquisition/mdp_sensor_fusion.c:38).

Recommended fix: Require compatible canonical units, timestamps, channel semantics and explicit eligible quality classes. Keep simulated data segregated and preserve provenance.

### MDP-AUD19-08 · P1 · Live reading remains fresh indefinitely after publishing stops

Category: confirmed defect.

live_get always returns the live snapshot once valid; status uses live.valid without aging and reports age zero. The cached/expired path cannot be reached through normal publication stopping.

Evidence: Host-clock reproduction: captured_s=0, now_s=90, reported_age=0, cached=false, rc=0. This establishes the missing age check, not a clinical timeout requirement.

Source: [mdp_offline.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_offline.c:70).

Recommended fix: Compute freshness from monotonic capture time and per-channel/product expiry; invalidate readings when acquisition stops and display the real age/quality.

### MDP-AUD19-09 · P1 · Offline sync discards observations without transport acknowledgement

Category: confirmed defect.

Setting ward_reachable true permits dequeuing queued observations without encoding, transmission or authenticated acknowledgement. This helper is currently not wired into the main loop; using it as the planned sync backend would lose records.

Evidence: Reproduced using real meddata queue: before=1, drained=1, after=0 with no transport backend.

Source: [mdp_offline.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_offline.c:182).

Recommended fix: Use peek/send/ack/commit with authenticated acknowledgements and persistent retry state; do not remove records until delivery acceptance is established.

### MDP-AUD19-10 · P1 · Open setup portal can change Wi-Fi and reboot without authorization

Category: confirmed defect.

Startup requests the open AP on every boot. The HTTP listener binds INADDR_ANY, has no request authentication, and accepts configuration changes that reboot on success. Associated station networks can also reach the listener when routing permits.

Evidence: Source inspection of AP configuration, startup, HTTP bind, route dispatch and post-config reboot.

Source: [mdp_wifi_ap.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_wifi_ap.c:95).

Recommended fix: Require physically initiated, time-bounded protected setup and authorized sessions; restrict listener interfaces and configuration/reboot operations. Connect existing RBAC policy to request identity.

### MDP-AUD19-11 · P1 · Active Wi-Fi storage bypasses the sealed-credential helpers

Category: confirmed defect.

The active configuration path caches a plaintext password and writes the containing structure directly to NVS when enabled. The separate AES-GCM sealing helper is not used by this path. At-rest protection is not established by the current build.

Evidence: Source flow: persist_save -> mdp_zephyr_nvs_wifi_config_save -> nvs_write_safe, with the plaintext structure.

Source: [mdp_device_wifi_config.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_device_wifi_config.c:27).

Recommended fix: Bind active provisioning to protected credential storage, keep only non-secret references in configuration, and verify memory clearing and target protection.

### MDP-AUD19-12 · P1 · Setup reports success and reboots when persistence is disabled

Category: confirmed defect.

Without CONFIG_MDP_NVS_BACKEND, persist_save returns 0 without storage. A successful Wi-Fi trial is then reported as saved and the portal reboots, losing the new credentials. NVS is disabled in the successfully built default reference configuration.

Evidence: Source branch plus generated target .config: CONFIG_MDP_NVS_BACKEND not set. No radio test performed.

Source: [mdp_device_wifi_config.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_device_wifi_config.c:47).

Recommended fix: Return an explicit volatile-only/persistence-unavailable result; enable and verify the target persistence backend before permitting save-and-reboot.

### MDP-AUD19-13 · P1 · Version-control ignore rule omits required credential source files

Category: assurance gap.

Both mdp_wifi_credentials_store.c and its header exist locally but are absent from git ls-files and are ignored by the broad credentials filename rule. A checkout made from tracked files alone will lack build-required code.

Evidence: git ls-files/check-ignore evidence recorded in the scan summary.

Source: [.gitignore](C:/Users/ponk3/Desktop/meds/.gitignore:27).

Recommended fix: Narrow secret-file ignore patterns and explicitly track non-secret source/header files; prove a clean-checkout build before release.

### MDP-AUD19-14 · P1 · Runtime role selection still does not replace compiled requirements

Category: integration gap.

CMake selects a single family profile. Runtime work-role/catalogue selection does not replace its sensor requirements/capabilities. Broad family mappings use a no-op initializer and cannot implement all 78 products.

Evidence: Reviewed CMake, mdp_profile.c, product register, work-role mappings, family requirements and appfw registration.

Source: [mdp_profile.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/core/mdp_profile.c:8).

Recommended fix: Implement the planned authoritative runtime product manager and versioned per-product manifests/resolver, with consistent acquisition/UI/alarm requirements.

### MDP-AUD19-15 · P1 · Required alarm hardware and product gate are not connected at startup

Category: integration gap.

Main initializes alarms with no output operations. GPIO driver code exists but startup does not bind it. Missing required alarms and sensor requirements are logged; the profile production-gate function has no app call site. The fallback supervisor is conditional and is not an independent safety controller.

Evidence: Source call-site scan; reference board overlay does not provide the new MB01 hardware bindings.

Source: [main.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/main.c:247).

Recommended fix: Bind exact board alarm outputs/feedback, define per-product alarm policies, and make an explicit engineering-operation gate consume hardware/driver/calibration/safety status. Keep clinical release separate.

### MDP-AUD19-16 · P1 · Current OEM, TFT/touch and battery boards lack matching integration

Category: integration gap.

Power is a RAM status API, not a pack monitor. No actual MP01000/NIBScan/EG01200 or INA219/PCA9540/PMM20 integration was found in the app. Current custom MB01, TFT/touch and adapter reset/enable contracts have no complete tested BSP. The 8-hour target remains unmeasured.

Evidence: Full app content scan and comparison with active ten-board revision set and the compatibility plan. ILI9488 catalogue entries are not a bound panel driver.

Source: [mdp_power.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_power.c:39).

Recommended fix: Implement exact revision-bound drivers, OEM protocol handling, board IDs and power contracts; obtain missing PMM20 interface details and measure power/runtime.

### MDP-AUD19-17 · P1 · Portable SHA-256 API returns a successful noncryptographic digest

Category: assurance gap.

With PSA credentials disabled, the SHA-256 API returns success after a 32-bit FNV-like placeholder. It feeds digest verification/model staging. A model can be marked verified using this placeholder; it is not SHA-256 or source authentication.

Evidence: Source review. Target .config has CONFIG_MDP_PSA_CREDENTIALS not set. No cryptographic readiness claimed.

Source: [mdp_crypto.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_crypto.c:60).

Recommended fix: Confine mock crypto to explicitly test-only builds; otherwise fail closed without a real provider. Verify signed model manifests against a provisioned trust anchor.

### MDP-AUD19-18 · P2 · HTTP framing/parser does not reliably handle valid TCP/JSON input

Category: confirmed defect.

One recv is treated as the entire HTTP request; Content-Length and segmented bodies are not assembled. The substring parser does not fully decode JSON escapes or detect truncation/unterminated strings. Responses insert SSIDs and other strings without JSON escaping, so legal names with quotes/backslashes can break the API.

Evidence: Source review of handle_client, json_get_string, handle_get_config and handle_wifi_scan.

Source: [mdp_http_portal.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_http_portal.c:520).

Recommended fix: Use a bounded HTTP/JSON parser, assemble the declared body with size/time limits, reject malformed input, and escape all JSON string fields.

### MDP-AUD19-19 · P2 · Single blocking HTTP client can stall local configuration

Category: confirmed defect.

The listener serves one client synchronously, with blocking recv/send and no socket timeout. Wi-Fi scan and association can block the handler for seconds. portal_stop only clears a flag and does not wake blocked accept/recv.

Evidence: Source review of thread loop, socket operations, scan and config-apply waits.

Source: [mdp_http_portal.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_http_portal.c:628).

Recommended fix: Add bounded I/O deadlines, cancellable listener shutdown and asynchronous jobs for scanning/joining; test slow/abandoned clients.

### MDP-AUD19-20 · P2 · Protocol and cellular success states are simulated

Category: integration gap.

Protocol connect/publish return success without sending data. The cellular attach helper transitions directly to attached without modem operations. Passing the helper tests is not evidence of MQTT/HTTPS/CoAP or cellular connectivity.

Evidence: Source review plus existing helper test scope.

Source: [mdp_proto_client.c](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/src/services/mdp_proto_client.c:28).

Recommended fix: Return unsupported without a real backend; implement transport-specific connection, TLS, delivery/ACK and timeout behavior before exposing connected status.

### MDP-AUD19-21 · P2 · Registered host tests omit sensor tests and many target paths

Category: assurance gap.

The 22 registered suites pass, but test_sensor_instances.c and test_sensor_discovery_adapter.c are not in CMake. They pass when compiled separately. Only 60 of 113 app C files are explicitly referenced by the host test CMake file; this is file inclusion, not line/function coverage. MinGW/Clang fails because the errno shim is injected only for MSVC.

Evidence: Fresh Debug MSVC 22/22; two orphan suites separately pass; MinGW fails EHOSTDOWN.

Source: [CMakeLists.txt](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/tests/host/CMakeLists.txt:99).

Recommended fix: Register the orphan suites, add the reproduced failure cases, fix host-toolchain portability and add target-path tests. Preserve assertions in test configurations.

### MDP-AUD19-22 · P2 · DevKit flash/header and Wi-Fi security configuration need MB01 reconciliation

Category: integration gap.

The reference board fragment deliberately disables WPA crypto and requests a 16 MB flash image header, while generated linker configuration reports 8 MB flash and the planned MB01 uses WROOM-1 N8R8. This default DevKit configuration is not a verified custom-board port or proof of WPA2 station capability.

Evidence: Source configuration and generated .config; no network association or physical flash test.

Source: [esp32s3_devkitc_esp32s3_procpu.conf](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/boards/esp32s3_devkitc_esp32s3_procpu.conf:7).

Recommended fix: Create an exact MB01 BSP, reconcile physical flash/PSRAM, linker/header/partitions and radio crypto; verify protected station association and memory margins on hardware.

### MDP-AUD19-23 · P2 · Default reference image has limited DRAM margin for planned additions

Category: assurance gap.

The successful link allocates 347,888 of 399,108 DRAM bytes (87.17%) before the new OEM, TFT/touch, battery and complete runtime-product integrations. This includes static reservations and is not measured runtime heap/stack usage.

Evidence: Fresh reference link memory report.

Source: [esp32s3_devkitc_esp32s3_procpu.conf](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/app/boards/esp32s3_devkitc_esp32s3_procpu.conf:26).

Recommended fix: Set explicit per-feature memory/timing budgets, measure stack/heap high-water and choose bounded image feature sets. Do not assume all 78 drivers fit one ESP image.

### MDP-AUD19-24 · P2 · Release labels and broad completion claims are inconsistent

Category: assurance gap.

Folder name is 3.10, README/main log 3.14, app VERSION 4.1.0. Release documents call software features done while documenting stubs/helpers and deferred hardware gates. Without an explicit claim boundary these labels can be mistaken for completed product compatibility.

Evidence: Compared VERSION, README, main boot log and GAP_TO_4_0_0 release report.

Source: [README.md](C:/Users/ponk3/Desktop/meds/MDP-OS_v3.10.0_reliable_storage_recovery/MDP-OS_v3.10.0/README.md:3).

Recommended fix: Generate version banners from one build source and publish a scope-specific readiness record tied to source hashes, actual build/test evidence and per-product stage.

## Plan review and recommended sequence

Revision 2 correctly makes hospital networking optional, preserves one shared source platform, uses runtime product contracts, and treats the 17/34/23/4 hardware groups as provisional. Camera processing needs measured requirements; a blanket external-processor requirement is not established. The plan itself is a proposal; its JSON/CSV is not consumed by firmware.

1. Establish a reproducible source baseline: include the ignored non-secret source/header, register the missing tests, keep assertions enabled, record toolchain/versions and use a short Windows build folder.
2. Fix the stack overrun, discovery result loss, configuration atomicity, fault precedence, checked arithmetic, finite-value rejection, fusion units/simulation provenance, freshness and no-ACK queue drain. Add the audit fault cases to the registered suite before extending device roles.
3. Complete local setup: bounded protected access, authorization, real persistence, safe request parsing, socket deadlines and recovery. Preserve local/offline operation and optional external networking.
4. Implement one authoritative product manager/resolver and versioned board/module/product schemas. Pin maps and electrical semantics remain fixed by exact hardware revision. Enable only compiled supported drivers; reject unsupported roles with reasons.
5. Build and bench one exact MB01 path with MP01000/MEA01, TFT/touch, alarm and battery telemetry. Reconcile 8 MB hardware versus header/partition settings and memory budgets. Obtain missing PMM20 details before claiming battery integration or eight-hour runtime.
6. Extend P05/P09 using their exact protocols. P09 connector pin 5 asserts reset; P01/P02 pin 5 requests module powerdown. Then expand remaining products by reusable capability batches, with separate evidence for each of the 78 products.
7. Treat specialized imaging, assay/fluidic and therapy/motion control/protection as their own hardware integrations. Do not infer these capabilities from catalogue or broad family registration.

## Hardware and specification limits

Fresh CAD rule checks establish saved connectivity/layout-rule consistency only. This audit did not redo every datasheet calculation or inspect every PCB visually. Analog accuracy, patient isolation/protection, harness keying and current rating, receiving-rail fault containment, charging behavior, thermals, EMC, probe/gas-path/assay calibration and mechanical design remain engineering review and physical-test work. KiCad 9 runtime compatibility remains untested; checks used the installed KiCad 10.0.5.

The MP01000, NIBScan, EG01200, TFT/touch and battery drivers are still missing integrations; the battery runtime model is an estimate. The first product folder still has product-specific work outstanding beyond P01/P02/P05/P09 drafts. There are ten active modular boards, not 78 completed devices.

Most product-specific ranges, accuracies, sample rates, latency, memory/storage duration, power/runtime, population, OEM protocol/licensing, calibration/consumables and actuator limits are not frozen. All 78 need their own manifest and acceptance evidence. Clinical and manufacturing release remain outside this audit.

## Evidence and change control

AUDIT_SUMMARY.json records scope/results; FINDINGS.json/CSV provides the ordered issue register. The evidence directory includes the source inventory with hashes, compiler stack-usage report, host test results, fault reproductions, target build log and ten fresh CAD reports. Source links use absolute local paths.

230 app text/config/source files were hash-compared against the scan baseline and remained unchanged. Pre-existing modified files were preserved. The new reference ELF/BIN exists in C:/Users/ponk3/Desktop/meds/builds/audit19/zephyr, with hashes in AUDIT_SUMMARY.json. No device was flashed and no clinical safety, fabrication readiness or full verification is claimed.
