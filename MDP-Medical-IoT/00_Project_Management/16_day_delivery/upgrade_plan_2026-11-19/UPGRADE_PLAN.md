# MDP OS upgrade plan

19 November 2026 · revision 1 · proposed work only. Firmware and board sources remain unchanged.

## Outcome and scope

Upgrade the existing codebase into one shared OS that identifies supported modules, selects permitted product behavior and provides local TFT/browser setup. No hospital network or Internet is required. Existing Tasmota-style setup/inventory features are the foundation.

Keep one shared codebase, common services and versioned product/module contracts. Aim for one image on compatible ESP32-S3 revisions; use explicitly identified build variants when board, processor or measured memory/timing constraints require them. Drivers are compiled into the supported image; configuration does not dynamically download code or alter fixed PCB wiring. OEM acquisition engines and independent controllers may retain their own firmware.

All 78 products remain in scope. Each gets its own requirements, capability mapping, permitted module revisions, UI/alarm rules and evidence record. Catalogue presence, a family profile, or a renamed binary cannot advance a device to compatibility-demonstrated.

## Starting evidence

The audit recorded 24 findings: 14 defects, five integration gaps and five assurance gaps. The 22 registered host suites and two omitted sensor suites pass; a DevKitC ESP32-S3 reference image builds; all ten active CAD drafts pass their configured rule checks. None of those results establishes exact MB01 integration or compatibility for the 78 individual devices.

The portal has a compiler-measured 5,312-byte frame in a 4,096-byte thread. Discovery loses I2C results; product save failure can change the active role; fault precedence, arithmetic, invalid-number handling, unit/simulation provenance, data freshness and unsent record handling have reproduced failures. Resolve these before expanding device roles.

## Upgrade sequence

### U0 — Make the baseline reproducible

Preserve existing local changes and record a baseline. Correct the ignore rule so the non-secret credential C/header files are included while real secrets stay excluded. Register the two omitted sensor tests, preserve assertions and support the selected Windows toolchains. Generate banners/version records from one source. Use the working short build path and record all tool/dependency versions.

Exit gate: a fresh isolated checkout runs all 24 existing suites and builds the reference ESP image. This gate proves build/test reproducibility, not hardware behavior. Covers audit findings 13, 21 and 24.

### U1 — Repair correctness and recovery

Reduce and bound portal buffers, then size its stack against the compiler call graph and measured target high-water; review memory before increasing allocations. Make discovery retain I2C and generic results together. Make configuration changes transactional across saved settings, active role, registered modules, UI and acquisition.

Preserve dominant latched faults, use checked widened actuator arithmetic, reject invalid numbers/limits, require compatible units/time/quality for fusion and preserve simulated-data provenance. Implement monotonic freshness/expiry. Never remove queued records before authenticated delivery acknowledgement. Until a real backend exists, protocol and modem helpers report unsupported/unavailable; crypto helpers fail closed outside explicit test builds.

Exit gate: every audit reproduction becomes a passing regression in the regular runner; boundary, missing-module, mixed-bus, failed-write, stale-data and fault-precedence cases pass. Compile-time stack analysis must fit the configured budget; target high-water remains an additional bench gate. Covers findings 1–9, 17 and 20.

### U2 — Finish protected local setup

Retain TFT operation and local browser configuration. Enter writable setup through a local physical action and a bounded authorized session; select the exact physical control during MB01 integration. Replace the always-open writable portal behavior with explicit setup/recovery policy. Restrict interfaces, configuration and reboot permissions; connect request identity to authorization.

Use bounded HTTP/JSON parsing with string escaping, body-size checks, socket deadlines and cancellable jobs. Connect the active Wi-Fi flow to protected credential storage. A durable save must survive reboot and interrupted commits; lack of persistence must produce an explicit result rather than a success/reboot loop. Define migration or confirmed re-enrollment for historical plaintext records.

Exit gate: unauthorized, malformed, slow-client, missing-storage, full-storage and interrupted-save checks pass. Local operation and configuration recovery work with no external network. Covers findings 10–12, 18 and 19.

### U3 — Implement the shared runtime product system

Implement three versioned contracts and one authoritative product manager:

- Board: PCB/controller revision, fixed pins/buses, supply and signal levels, reserved pins, memory/partitions and connector reset/enable semantics.
- Module: model/revision/instance, safe identity operation, driver/protocol version, required supply, calibration and capabilities. Use documented identity queries, or module ID hardware/manual approved binding. An ID EEPROM is not authentication or clinical qualification.
- Product: unique ID/revision, required/optional capabilities, channels, rates, units, freshness/latency, population, algorithms, UI/alarm/calibration/consumable rules, allowed module revisions and resource budgets.

Generate bounded runtime structures from validated manifests rather than building an unrestricted dynamic loader. Replace compiled-family requirements as the runtime source of truth. All acquisition, UI, inventory, alarm and record consumers use the same active product revision.

Flow: known board -> safe discovery -> driver binding -> capability comparison -> compatible/blocked roles with reasons -> technician confirms -> prepare and self-check -> atomic activation and persistence -> engineering operation.

Switch products only in service/setup after quiescing acquisition and outputs. On any failed preparation/apply/commit, retain a coherent previous configuration when safe or remain blocked. Reject changes during an active patient session or therapy. Restored therapy settings never automatically resume delivery.

Draft all 78 product records, including unresolved numeric specifications. Unknown mandatory requirements block the corresponding function; no invented defaults or silent substitutions.

Exit gate: the same compatible engineering image selects at least two distinct test configurations with different requirements; role switches update every consumer consistently. Missing/duplicate modules, unsupported protocols/revisions, wrong units, stale calibration and insufficient resources are rejected. Resolver checks do not equal physical integration. Covers finding 14.

### U4 — Bring up exact MB01 and existing adapter designs

Create an MB01 revA1 board port tied to the actual WROOM-1 N8R8, flash/PSRAM, partitions and pin map. Reconcile the current DevKit 16 MB header versus 8 MB hardware/link assumptions. Verify protected station Wi-Fi when enabled. Freeze per-feature RAM, queue, CPU, latency and power budgets; the reference link already allocates 87.17% of its DRAM region.

Integrate in this order:

1. Fixed board identification, LEDs, real storage, reset/fault recovery and low-level buses.
2. UI01 TFT/touch/backlight and explicit display failure behavior.
3. ALM01 outputs and available feedback, watchdog and missing-hardware operation gates. Electrical feedback is not proof of audible output or an independent safety path.
4. MP01000 via MEA01 for P01/P02: exact protocol/options, waveform framing, units, timestamps, quality, warmup and fault states. P01 risk output stays unavailable until its separate model/input/validation work exists.
5. BAT01/EN01/BMON01/PWR01: exact INA219/PCA9540/pack/PMM20 interfaces, rail/source status and charge/discharge faults. Missing PMM20 documentation blocks affected battery functions. Eight-hour backup is a measurement target; bench measure the agreed representative load and interruption behavior.
6. P05 NIBScan/NIB01 and P09 EG01200/CAP01. P01/P02 connector pin 5 requests powerdown; P09 pin 5 asserts reset. Bind the exact adapter revision before driving that contact.

Hardware revisions need identity/presence support where OEM identification is insufficient. Confirm power/ground/connector levels before discovery; replaceable does not mean hot-pluggable. Wearables require separate physical/power variants. Preserve existing circuit drafts until required interface changes are reviewed.

Exit gate: physical boot, identified real modules, valid channels, persistent setup, offline operation, realistic faults, alarm behavior and measured resource/power evidence for the exact assembled revision. Target builds and simulated frames can support development while hardware is missing; they cannot close this gate. Covers findings 15, 16, 22 and 23.

### U5 — Extend the capability library to all 78 devices

Roll out product-specific implementations through these batches: patient monitoring 14; infrastructure 13; home/wearable four; diagnostics/laboratory 20; maternal/neonatal ten; rehabilitation five; emergency/respiratory five; surgical/infusion seven. The patient-monitoring folder stays first. Shared drivers are reused only where interfaces and behavior match.

For each product: freeze intended use and numeric requirements; select frontends/OEM modules and needed control/protection hardware; complete its manifest and unique behavior; build the exact board variant; demonstrate actual acquisition/control and faults; record resource, calibration, timing and power evidence. All entries and next actions are in PRODUCT_ROLLOUT_78.csv.

The earlier 17/34/23/4 architecture groups remain provisional. Camera processing decisions depend on selected resolution/rate and measurement. Ultrasound needs dedicated acquisition hardware in the proposed design. Assays need real chemistry/consumables/fluidics; therapy and powered motion need defined actuator limits and independent protection. An ESP host and a catalogue profile do not provide those subsystems.

Track independent stages: draft -> requirements reviewed -> resolver checked -> target built -> hardware integrated -> bench compatibility demonstrated. Keep blocked reasons, source/build hashes and evidence references. These stages do not confer clinical or manufacturing release.

Exit gate: evidence for each individual product, with incomplete products explicitly listed. One successful family test cannot close an entire batch.

### U6 — Optional networking and update management

Local measurement, UI and alarms continue independently. Add one real authenticated transport first, with a bounded persistent queue, device identity, peer verification, explicit delivery ACK and retries across reboot. Dashboard/gateway use and hospital integration are optional configurations. Never enable arbitrary remote therapy commands through generic automation.

Integrate signed image delivery, board/product compatibility checks, rollback and health confirmation on the exact target. Model delivery needs authenticated manifests and appropriate trust anchors; a digest alone does not establish source authenticity. Do not perform irreversible key/eFuse provisioning as part of routine development.

Exit gate: wrong-peer rejection, loss/retry/duplicate ACK, credential renewal and interrupted update/rollback tests pass on the selected platform. Re-enabling a stub is not transport completion. Finding 20 is mitigated in U1 by explicit unsupported status; real backend functionality is delivered here.

## Dependencies and parallel preparation

Implementation order: U0 -> U1; U2 and U3 can proceed independently once their U1 prerequisites pass; U4 requires both; U5 product hardware integration follows U3/U4. U6 is optional and follows U1/U2/U3. During early repairs, independently collect vendor protocols and freeze requirements/hardware IDs for all 78; do not wait for every driver before writing its requirements.

Independent preparation is a sequencing opportunity, not an assumption that additional engineers or equipment are available. No people, hours or completion dates are assigned without evidence of capacity.

## November 24 delivery checkpoint

Five action days remain after this plan date. Use these as review targets, not guaranteed phase completion:

- November 20: reproducible baseline and priority regression fixes; collect missing vendor documents and hardware availability.
- November 21: continue correctness/recovery repairs and protected local setup, driven by the failing tests.
- November 22: implement shared schemas/resolver/product state once core gates pass; produce all 78 honest draft records with blockers.
- November 23: exact MB01 build/driver integration and bench checks where real modules/protocols are available. Otherwise retain a clearly marked development-only implementation and the open hardware gate.
- November 24: package the actual tested code/design outputs, build logs, per-product stage list and unresolved work. Re-estimate unfinished integration from measured throughput and external dependencies.

If a prerequisite gate is still open, carry the work forward rather than pretending the date closes it. Full functional completion of all 78 by November 24 is not established by the current evidence. The defensible near-term target is a repaired shared engineering platform, honest 78-product coverage and demonstrated progress on the available reference hardware.

## Change and release controls

Work in small reversible changes with a baseline preserved. Validate each meaningful fix using its fault regression and appropriate target build. Protect pending local work. Avoid broad circuit regeneration or changing PCB pin contracts merely to match older source defaults.

Proposed labels: a 4.1.1 engineering recovery candidate after the baseline/correctness/local-setup gates; a 4.2.0 engineering runtime candidate after the shared manager and recorded board evidence. These labels are proposals; version files/tags are unchanged. Expose exact supported board/module revisions and unfinished capabilities in each package.

The 24 audit findings are each mapped exactly once to an implementation task and acceptance criterion in AUDIT_UPGRADE_BACKLOG.csv. Shared rollout and optional networking add work beyond closing those findings. No status changes to implemented, fixed or verified occur merely because this plan was written.

## Files and validation

UPGRADE_PLAN.json contains phase dependencies, audit mapping, blockers and the 78-product rollout. AUDIT_UPGRADE_BACKLOG.csv contains the 24 findings and their testable closure criteria. PRODUCT_ROLLOUT_78.csv contains every product ID and next action. Validation checks unique/full coverage and an acyclic phase graph; firmware remains unchanged. Hardware verification, clinical safety and fabrication readiness are not claimed.
