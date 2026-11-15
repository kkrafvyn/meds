# P01 patient-readiness assessment — 2026-11-09

Patient use remains blocked. A3 is a routed bench carrier, not a patient-ready monitor. ERC/DRC findings are limited to the represented circuit/netlist and configured geometric rules. They do not establish safety or essential performance. None of the fourteen release-evidence areas below is closed by the current files.

## Redesign direction

Separate the non-patient controller/display/connectivity domain from the patient measurement architecture. First select the exact physiological modules/probes, patient population, measurement targets, intended use and alarm strategy. Determine which modules establish patient protection internally and which require system-level barriers, power isolation or a different front end. Include USB, charging, debug, display, wired networking, enclosure/contact and simultaneous connection scenarios in the insulation and leakage analysis. No isolation component or voltage rating is approved until those requirements are resolved.

Retain the existing A3 board only as a simulator/controller bench development platform. Do not attach electrodes or treat an isolated serial adapter as a complete patient-protection design. The clinical ECG, SpO2, temperature and respiration acquisition architecture must be selected and reviewed before a patient-interface PCB is generated. A validated module does not automatically validate the combined system.

The next P01 hardware revision needs a reviewed power/ground architecture, module-specific input and power protection, RF/layout constraints, independent alarm/fault controls and enclosure/connector decisions. A hardware redesign cannot close the clinical sepsis-model, software or system-test requirements while firmware is paused.

## Evidence to close

### PR01 — Intended use (OPEN)

Population, operators, environment, claimed clinical function and target market are not defined.

Required: Approved intended-use and user-needs specification.

### PR02 — Electrical architecture (OPEN)

Current board connects patient-signal module ground directly to USB/computer ground.

Required: Reviewed applied-part architecture, complete power/data isolation boundaries and all external connection scenarios; laboratory evidence against the selected requirements.

### PR03 — ECG front end (OPEN)

Only a simulator input/filter exists; electrode protection and patient interface are absent.

Required: Exact ECG module/probe, input protection and isolation design with input overload, lead-off, leakage and signal-performance evidence.

### PR04 — Optical measurements (OPEN)

PPG header and a candidate optical IC do not implement a calibrated SpO2 system.

Required: Exact sensor/optics/probe, calibration method and performance evidence across the intended population and conditions.

### PR05 — Temperature (OPEN)

IR target temperature has not been related to the intended clinical measurement.

Required: Selected clinical temperature method, site, sensor/probe and traceable accuracy/response evidence.

### PR06 — Respiration (OPEN)

Respiratory motion proxy is unvalidated.

Required: Selected respiratory measurement method and validated detection/quality/failure performance.

### PR07 — Sepsis function (OPEN)

No approved scoring specification, validated model or clinical-performance package exists.

Required: Defined use claim, input/quality requirements, clinical evaluation and independent review of performance and failure cases.

### PR08 — Alarm architecture (OPEN)

MCU-dependent buzzer/LED and reset watchdog are incomplete alarm controls.

Required: Documented alarm priorities, latching/acknowledgement, feedback, fallback, sensor-loss behavior and independent fault tests.

### PR09 — Power and battery (OPEN)

USB supply only; no verified budget, backup or power-failure behavior.

Required: Worst-case transient/thermal budget, selected supply/backup architecture and tested fault/recovery performance.

### PR10 — Layout (OPEN)

No finalized RF keepout, ground plane, isolation layout or manufacturing review.

Required: Reviewed stackup, antenna/return-path design, isolation geometry where applicable, mechanical fit and manufacturing constraints.

### PR11 — Enclosure and probes (OPEN)

No enclosure, patient probe material selection, cleaning or mounting evidence.

Required: Mechanical/environmental/cleanability/usability evidence and biological evaluation where contact requires it.

### PR12 — Firmware and data (OPEN)

Existing source is separate; firmware work is currently paused and board integration is unverified.

Required: Board-specific implemented software, traceability, fault tests, secure data handling and software validation evidence.

### PR13 — System testing (OPEN)

No assembled-unit electrical, EMC, environmental or functional testing has been performed.

Required: Qualified test plans, representative assembled hardware, measured reports and resolution of failures.

### PR14 — Release review (OPEN)

No independent clinical, safety, quality or market-access review has authorized patient use.

Required: Responsible qualified reviewers approve the complete evidence package and applicable authorization path.

## References for applicability review

ISO catalogue: IEC80601-2-49:2018 covers safety and essential performance of multifunction patient monitoring equipment; a 2024 amendment is listed separately. Applicability, edition and the complete set of product, alarm, EMC, software and risk-management requirements must be established by the responsible team. These catalogue summaries are not a full standards review: https://www.iso.org/standard/67720.html and https://www.iso.org/standard/82716.html .

FDA design-control guidance explains the distinction between verification and validation against user needs and intended use: https://www.fda.gov/media/116573/download . This historical guidance is used for engineering concepts, not as a current jurisdiction-specific legal compliance determination.

No independent laboratory tests, clinical evaluations or qualified reviewer approvals have been performed in this work. No patient-ready label may be inferred from the generated project files.
