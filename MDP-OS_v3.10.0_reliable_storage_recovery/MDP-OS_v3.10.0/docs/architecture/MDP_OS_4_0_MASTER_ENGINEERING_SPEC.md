# MDP-OS 4.0 — Master Engineering Specification

**Document status:** Normative platform control document  
**Baseline maturity rating:** MDP-OS v3.14.0 source tree  
**Related:** ADR-0001 … ADR-0007, `docs/release/REQUIREMENTS_REGISTER.csv`, `docs/release/GAP_TO_4_0_0.md`

## 1. Purpose and scope

This specification defines the MDP-OS 4.0 platform architecture so that every subsequent firmware, tooling, and qualification increment contributes to a traced requirement rather than disconnected features.

**In scope:** platform subsystems S01–S16, interfaces, dependencies, acceptance classes, release gates, and maturity tracking.

**Out of scope of this document alone:** completing all lab evidence, certifying products, or declaring any of 78 product lines market-ready.

### 1.1 Platform vs product

| Layer | Owner | Examples |
|---|---|---|
| MDP-OS platform | Platform engineering | S01–S16 contracts, host tests, BSP rules |
| Board support | Board/BSP owner | Devicetree, drivers, evidence hooks |
| Product application | Product programme | Intended use, algorithms, IFU, clinical V&V |
| Manufacturing | Ops/manufacturing | Fuse burn, key injection, factory tests |
| Quality/regulatory | QARA + product | 14971 risk file, particular standards, submissions |

See ADR-0001. Profile or APPFW templates are not completed products.

### 1.2 Non-claims

Implementing interfaces, compiling firmware, or writing this specification does **not** confer ISO/IEC certification, clinical validation, RF qualification, electrical safety approval, or regulatory clearance. Applicable standard editions are product- and market-specific.

### 1.3 Audience

Platform engineers, board bring-up owners, product application teams, manufacturing engineering, and quality/regulatory reviewers.

---

## 2. Layer model

1. **Hardware** — qualified MCU families, sensors, displays, actuators, secure elements  
2. **Zephyr RTOS / BSP** — kernel, drivers, scheduling, memory, IPC  
3. **S01 Core / HAL** — MDP stable abstractions and service lifecycle  
4. **Domain subsystems S02–S14** — acquisition, safety, data, AI, connectivity, HMI, etc.  
5. **Product applications** — separately controlled device software on S14  
6. **S15 / S16 cross-cuts** — engineering infrastructure; quality and production assurance  

```mermaid
flowchart TB
  apps[ProductApplications]
  subgraph domain [Domain_S02_to_S14]
    acq[S02]
    safe[S03]
    med[S04]
    ai[S05]
    conn[S06]
    hmi[S07]
    dm[S08]
    stor[S09]
    sec[S10]
    pwr[S11]
    cal[S12]
    diag[S13]
    appfw[S14]
  end
  core[S01_Core_HAL]
  zephyr[Zephyr_BSP]
  hw[Hardware]
  eng[S15_EngInfra]
  qms[S16_QualityProduction]
  apps --> appfw
  domain --> core --> zephyr --> hw
  ai -.->|advisory_only| safe
  eng -.-> domain
  qms -.-> domain
```

### 2.1 Hard dependency rules

- Safety authority (S03) must not depend on AI (S05).
- Medical data (S04) provides external system **interfaces**, not an in-device hospital database.
- Connectivity (S06): compile ≠ qualified transport.
- High-risk therapy products require an independent safety path (ADR-0007).

---

## 3. Ownership RACI

| Concern | Platform | Board BSP | Product app | Manufacturing | Quality/Regulatory |
|---|---|---|---|---|---|
| Stable APIs S01–S14 | R/A | C | C | I | C |
| Zephyr/board drivers | C | R/A | C | C | I |
| Clinical algorithms / IFU | I | I | R/A | I | C |
| Secure boot fuses / key injection | C | C | C | R/A | C |
| Risk file / 62304 class / particular standards | I | I | R/A | I | R/A |
| Transport RF qualification | C | R | R/A | I | C |
| APPFW templates | R | I | R/A fill evidence | I | C |

R=Responsible, A=Accountable, C=Consulted, I=Informed.

---

## 4. Maturity model

Statuses: `planned` → `documented` → `scaffolded` → `implemented_source` → `host_tested` → `lab_required` → `verified` (also `product_owned`, `deferred_until_gate`).

| Status | Meaning |
|---|---|
| documented | Spec + register row exist |
| scaffolded | Header/stub/template exists |
| implemented_source | Compilable platform path exists |
| host_tested | Automated host/CTest evidence |
| lab_required | Needs physical/HIL/signing evidence |
| verified | Evidence accepted in Monday review |
| product_owned | Product programme must complete |

Never mark clinical APPFW capability `verified` from platform code alone.

---

## 5. Subsystem index (S01–S16)

| ID | Subsystem | One-pager | Prefix |
|---|---|---|---|
| S01 | Core and HAL | [S01_core_hal.md](subsystems/S01_core_hal.md) | CORE- |
| S02 | Acquisition and signal processing | [S02_acquisition.md](subsystems/S02_acquisition.md) | ACQ- |
| S03 | Safety and alarm management | [S03_safety.md](subsystems/S03_safety.md) | SAFE- |
| S04 | Medical data services | [S04_medical_data.md](subsystems/S04_medical_data.md) | MEDDATA- |
| S05 | Embedded AI runtime | [S05_ai.md](subsystems/S05_ai.md) | AI- |
| S06 | Connectivity manager | [S06_connectivity.md](subsystems/S06_connectivity.md) | CONN- |
| S07 | Display and HMI | [S07_hmi.md](subsystems/S07_hmi.md) | HMI- |
| S08 | Device management | [S08_device_management.md](subsystems/S08_device_management.md) | DEVMGMT- |
| S09 | Storage and recovery | [S09_storage.md](subsystems/S09_storage.md) | STOR- |
| S10 | Security services | [S10_security.md](subsystems/S10_security.md) | SEC- |
| S11 | Power management | [S11_power.md](subsystems/S11_power.md) | PWR- |
| S12 | Calibration services | [S12_calibration.md](subsystems/S12_calibration.md) | CAL- |
| S13 | Diagnostics and logging | [S13_diagnostics.md](subsystems/S13_diagnostics.md) | DIAG- |
| S14 | Medical device application framework | [S14_app_framework.md](subsystems/S14_app_framework.md) | APPFW- |
| S15 | Engineering infrastructure | [S15_engineering_infra.md](subsystems/S15_engineering_infra.md) | TOOLS-/ENG- |
| S16 | Quality and production assurance | [S16_quality_production.md](subsystems/S16_quality_production.md) | QMS-/MFG-/DOCS- |

Detailed capability lists, interfaces, dependencies, maturity, and acceptance tests live in each one-pager and in the requirements register.

### 5.1 v3.14.0 maturity snapshot (platform)

| ID | Approx maturity |
|---|---|
| S01 | scaffolded / partial host_tested |
| S02 | scaffolded / partial host_tested |
| S03 | scaffolded / partial host_tested |
| S04 | documented gap (measurement type only) |
| S05 | scaffolded / host_tested contracts |
| S06 | scaffolded / partial host_tested |
| S07 | scaffolded |
| S08 | scaffolded |
| S09 | host_tested recovery foundations; lab_required on target |
| S10 | host_tested Phase 1 policy; lab_required for HW RoT |
| S11 | scaffolded (power recovery only) |
| S12 | scaffolded / partial |
| S13 | scaffolded / partial |
| S14 | documented templates / profile scaffolds |
| S15 | partial scripts + host CTest |
| S16 | qualification templates only |

---

## 6. G1–G10 release gates

| Gate | Primary subsystems | Evidence classes |
|---|---|---|
| G1 Architecture | S01, ADRs, this spec | Approved revision |
| G2 Functionality | S02–S14 claimed services | Host/integration tests |
| G3 Hardware | S01, HW-* | Build + boot logs per claimed board |
| G4 Security | S10 | Negative tests + lab signing |
| G5 Safety | S03, S11 | Fault injection, watchdog, safe-state |
| G6 Reliability | S09, S11, S02 | Power-cut, endurance |
| G7 Interoperability | S06, S04 | Transport checklist + meddata harness |
| G8 Manufacturing | S08, S12, S16/MFG | Factory procedures/records |
| G9 Quality | S16/QMS | Traceability, risk, V&V index |
| G10 Release | REL-400 | Signed RC + approval record |

Compile success is not a gate. See `docs/release/RELEASE_GATE_CHECKLIST.md`.

---

## 7. Version milestones

Preserve 3.11–3.59 bands; insert medical-data (3.20M), APPFW expansion (3.33–3.40), HMI parallel track, manufacturing/SDK/SBOM (3.41–3.48), qualification (3.49–3.59), then 4.0.0.

Authoritative map: `docs/release/VERSION_MILESTONE_MAP_V4.md`.  
Gap report: `docs/release/GAP_TO_4_0_0.md`.

**Resume rule:** board/feature work after this control set must cite a `requirement_id`.

---

## 8. Monday architecture review

Process: `docs/release/MONDAY_ARCHITECTURE_REVIEW.md`  
Logs: `docs/release/reviews/`.

No release-note capability claim without requirement ID + evidence artifact.

---

## 9. Related inventories

- Interface inventory: `docs/architecture/INTERFACE_INVENTORY_V4.md`
- Product application catalogue: `docs/architecture/PRODUCT_APPLICATION_CATALOGUE_V4.md`
- Acceptance templates: `docs/release/ACCEPTANCE_TEST_TEMPLATES.md`
- Requirements register README: `docs/release/REQUIREMENTS_REGISTER_README.md`

---

## 10. 4.0.0 claimed-scope discipline

MDP-OS 4.0.0 may claim a **documented subset** of boards, transports, and APPFW families if the register and release conditions state that subset. Unclaimed capabilities remain `deferred_until_gate` or post-4.0.0. Product dossiers remain product-owned after platform 4.0.0.

---

## 11. Subsystem chapters (capability IDs)

Acceptance classes used below: **H** host/unit, **L** lab/board, **P** procedure, **E** product evidence pack (see `ACCEPTANCE_TEST_TEMPLATES.md`).

### 11.1 S01 Core and HAL (`CORE-`)

| ID | Capability | Interface | Deps | Maturity v3.14 | Acceptance |
|---|---|---|---|---|---|
| CORE-001 | HAL contract | `mdp_board.h` | Zephyr/BSP | scaffolded | H/L |
| CORE-002 | Unified driver framework | board/driver adapters | S01 | scaffolded | H |
| CORE-003 | Device discovery/registration | `mdp_sensor_discovery.h` | S01 | scaffolded | H/L |
| CORE-004 | Peripheral resource manager | pinmux/board matrix | S01 | scaffolded | H |
| CORE-005 | Thread/scheduling policy | Zephyr + MDP policy docs | S01 | documented | H |
| CORE-006 | Memory ownership controls | coding std / alloc policy | S01 | documented | H |
| CORE-007 | Interrupt management policy | BSP + docs | S01 | documented | L |
| CORE-008 | IPC / messaging | `mdp_event.h` | S01 | scaffolded | H |
| CORE-009 | Service lifecycle | planned `mdp_service.h` | S01 | planned | H |
| CORE-010 | Hardware capability detection | `mdp_board.h` status | S01 | scaffolded | H/L |
| CORE-011 | Board configuration profiles | `boards/board_matrix.json` | S01 | scaffolded | H |
| CORE-012 | Runtime feature/dependency mgmt | Kconfig + profile | S01 | scaffolded | H |
| CORE-013 | Standardized error/diagnostics | `mdp_event.h`, health | S01/S13 | scaffolded | H |
| CORE-014 | Platform API versioning | `PLATFORM_API_FREEZE_V3_48.md` | S01 | documented | P |

One-pager: [S01_core_hal.md](subsystems/S01_core_hal.md)

### 11.2 S02 Acquisition (`ACQ-`)

| ID | Capability | Interface | Deps | Maturity | Acceptance |
|---|---|---|---|---|---|
| ACQ-001 | Multi-channel sync acquisition | `mdp_acquisition*.h` | S01 | scaffolded | H/L |
| ACQ-002 | Hardware-triggered sampling | DMA/timer adapters | S01 | scaffolded | L |
| ACQ-003 | DMA pipelines | `mdp_zephyr_dma_stream.h` | S01 | scaffolded | L |
| ACQ-004 | Timestamp synchronization | `mdp_time.h` | S01 | scaffolded | H/L |
| ACQ-005 | Calibration hooks | `mdp_calibration.h` | S12 | scaffolded | H |
| ACQ-006 | Sensor fusion interface | planned fusion API | S02 | planned | H |
| ACQ-007 | Signal-quality assessment | `mdp_sensor_health.h` | S02 | scaffolded | H |
| ACQ-008 | Motion-artifact detection | DSP/health | S02 | scaffolded | H |
| ACQ-009 | Missing-sample detection | stream integrity | S02 | scaffolded | H |
| ACQ-010 | Filtering/conditioning | `mdp_dsp.h` | S02 | scaffolded | H |
| ACQ-011 | Measurement validity | `mdp_measurement.h` quality | S02/S04 | scaffolded | H |
| ACQ-012 | Configurable sampling rates | acquisition config | S02 | scaffolded | H/L |
| ACQ-013 | Waveform buffering/streaming | `mdp_stream.h` | S02 | scaffolded | H |
| ACQ-014 | Acquisition integrity monitoring | health/diag | S02/S13 | scaffolded | H/L |
| ACQ-015 | Sensor disconnection detection | sensor health | S02 | scaffolded | H/L |

One-pager: [S02_acquisition.md](subsystems/S02_acquisition.md)

### 11.3 S03 Safety (`SAFE-`)

| ID | Capability | Interface | Deps | Maturity | Acceptance |
|---|---|---|---|---|---|
| SAFE-001 | Independent safety supervisor | `mdp_safety*.h` | S01 | scaffolded | H/L |
| SAFE-002 | Independent alarm HW path | `mdp_alarm_gpio.h` | S01 | scaffolded | L |
| SAFE-003 | HW watchdog + external supervisor | `mdp_watchdog_zephyr.h` | S01 | scaffolded | L |
| SAFE-004 | Safe-state management | `mdp_safe_state.h` | S01 | scaffolded | H |
| SAFE-005 | Fault detection/isolation | FAULT_CONTAINMENT docs | S03 | scaffolded | H/P |
| SAFE-006 | Fault-tolerant services | safety runtime | S03 | scaffolded | H |
| SAFE-007 | Redundant sensor inputs | plausibility | S02 | scaffolded | H/L |
| SAFE-008 | Alarm prioritization/escalation | `mdp_alarm*.h` | S03 | scaffolded | H |
| SAFE-009 | Alarm ack + event history | alarm + event | S03/S13 | scaffolded | H |
| SAFE-010 | Power-failure safety | `mdp_power_recovery.h` | S11 | scaffolded | H/L |
| SAFE-011 | Brownout/controlled shutdown | S11 policy | S11 | planned | L |
| SAFE-012 | Startup self-tests | `mdp_health.h` POST | S13 | scaffolded | H/L |
| SAFE-013 | Continuous diagnostics | health | S13 | scaffolded | H |
| SAFE-014 | Safety interlocks | safety runtime | S03 | scaffolded | H/L |
| SAFE-015 | Actuator command validation | planned | S03 | planned | H/L |
| SAFE-016 | Output feedback verification | planned | S03 | planned | L |
| SAFE-017 | Fault injection framework | QUAL-352 | S15 | documented | P |

ADR-0007 for AED/ventilator/infusion-class. One-pager: [S03_safety.md](subsystems/S03_safety.md)

### 11.4 S04 Medical data (`MEDDATA-`)

| ID | Capability | Interface | Deps | Maturity | Acceptance |
|---|---|---|---|---|---|
| MEDDATA-001 | Standardized measurement representation | `mdp_measurement.h` | S01 | scaffolded | H |
| MEDDATA-002 | Patient/encounter context | `mdp_meddata_context.h` | S01 | documented | H |
| MEDDATA-003 | Device observation records | `mdp_meddata_observation.h` | S04 | documented | H |
| MEDDATA-004 | Units and metadata | measurement + observation | S04 | scaffolded | H |
| MEDDATA-005 | Device identity/provenance | `mdp_device_identity.h` | S10 | host_tested | H |
| MEDDATA-006 | Timestamp/timezone handling | `mdp_time.h` | S01 | scaffolded | H |
| MEDDATA-007 | Integrity and sequence tracking | measurement sequence | S09 | scaffolded | H |
| MEDDATA-008 | FHIR gateway interface | planned export | S06 | documented | H/P |
| MEDDATA-009 | HL7 interface | planned | S06 | documented | H/P |
| MEDDATA-010 | IEEE 11073 interface | planned | S06 | documented | H/P |
| MEDDATA-011 | DICOM gateway interface | planned (imaging) | S06 | deferred_until_gate | P |
| MEDDATA-012 | Offline synchronization | storage outbox | S09/S06 | planned | H/L |
| MEDDATA-013 | Export/auditability | `mdp_meddata_export.h` | S09/S10 | documented | H |
| MEDDATA-014 | Patient-data privacy controls | privacy policy + SEC | S10 | documented | H/P |

Non-goal: embedded hospital DB. One-pager: [S04_medical_data.md](subsystems/S04_medical_data.md)

### 11.5 S05 AI (`AI-`)

| ID | Capability | Interface | Deps | Maturity | Acceptance |
|---|---|---|---|---|---|
| AI-001 | Common inference API | `mdp_ai.h` | S01 | scaffolded | H |
| AI-002 | TFLite Micro binding | `mdp_ai_micro.h` | S05 | scaffolded | H/L |
| AI-003 | CMSIS-NN path | backend adapter | S05 | planned | L |
| AI-004 | ESP-NN path | backend adapter | S05 | planned | L |
| AI-005 | Quantized models | model store | S05 | scaffolded | H |
| AI-006 | Model signature verification | deploy + SEC | S10 | scaffolded | H/L |
| AI-007 | Model deploy/rollback | `mdp_ai_model_deploy.h` | S05 | scaffolded | H |
| AI-008 | Version/compatibility | model store | S05 | scaffolded | H |
| AI-009 | Preprocessing pipelines | `mdp_ai_preprocess.h` | S02 | host_tested | H |
| AI-010 | Edge scheduling | AI runtime | S05 | scaffolded | H |
| AI-011 | Memory/CPU budgeting | AI docs | S05 | documented | H/L |
| AI-012 | Latency monitoring | runtime metrics | S05 | planned | H/L |
| AI-013 | Confidence/uncertainty | AI output schema | S05 | documented | H |
| AI-014 | OOD detection | planned | S05 | planned | H |
| AI-015 | Output validation/safety boundaries | AI_SAFETY_CONTROLS | S03 advisory | scaffolded | H |
| AI-016 | Dataset/model provenance | model metadata | S05 | documented | H |
| AI-017 | AI regression testing | host suite | S15 | planned | H |
| AI-018 | Non-authority (ADR-0005) | ADR-0005 | S03 | host_tested | H |

One-pager: [S05_ai.md](subsystems/S05_ai.md)

### 11.6 S06 Connectivity (`CONN-`)

Transports: Wi-Fi, BLE, Ethernet, cellular, USB, CAN, RS-485, LoRaWAN, Zigbee, Thread, Matter. Protocols: MQTT, HTTPS, WebSockets, CoAP. System: offline queues, recovery, diagnostics, discovery/pairing, gateway, hospital interoperability. Rule: compile ≠ qualified.

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| CONN-001 | Wi-Fi | `mdp_wifi*.h` | scaffolded | H/L |
| CONN-002 | BLE | `mdp_ble*.h` | scaffolded | H/L |
| CONN-003 | Ethernet | `mdp_ethernet_link.h` | scaffolded | L |
| CONN-004 | Cellular | `mdp_cellular_modem.h` | scaffolded | L |
| CONN-005 | USB | planned / Zephyr USB | planned | L |
| CONN-006 | CAN | `mdp_zephyr_can.h` | scaffolded | L |
| CONN-007 | RS-485 | `mdp_zephyr_rs485.h` | scaffolded | L |
| CONN-008 | LoRaWAN | planned | deferred_until_gate | L |
| CONN-009 | Zigbee | `mdp_zigbee.h` | scaffolded | L |
| CONN-010 | Thread | planned | deferred_until_gate | L |
| CONN-011 | Matter | `mdp_matter.h` | scaffolded | L |
| CONN-012 | MQTT | connectivity manager | planned | H/L |
| CONN-013 | HTTPS | connectivity manager | planned | H/L |
| CONN-014 | WebSockets | planned | planned | H/L |
| CONN-015 | CoAP | planned | planned | H/L |
| CONN-016 | Secure offline queues | storage + conn | scaffolded | H |
| CONN-017 | Connection recovery | `mdp_wifi_reconnect.h` | scaffolded | H/L |
| CONN-018 | Network diagnostics | connectivity manager | scaffolded | H |
| CONN-019 | Discovery/pairing | BLE/Matter | scaffolded | L |
| CONN-020 | Gateway integration | meddata + conn | documented | H/P |
| CONN-021 | Hospital interoperability interfaces | S04 gateways | documented | P |

One-pager: [S06_connectivity.md](subsystems/S06_connectivity.md)

### 11.7 S07 HMI (`HMI-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| HMI-001 | Multiple display contexts | `mdp_display*.h` | scaffolded | H/L |
| HMI-002 | LVGL integration | display backends | scaffolded | L |
| HMI-003 | Display driver abstraction | `mdp_display.h` | scaffolded | H |
| HMI-004 | Touch abstraction | display/touch | scaffolded | H/L |
| HMI-005 | Touch calibration | calibration + display | scaffolded | H/L |
| HMI-006 | Orientation management | display | scaffolded | H |
| HMI-007 | Configurable UI layouts | `mdp_ui.h` | scaffolded | H |
| HMI-008 | Independent rendering | display contexts | scaffolded | L |
| HMI-009 | Display health monitoring | display power/health | scaffolded | H |
| HMI-010 | Brightness management | `mdp_display_power.h` | scaffolded | H/L |
| HMI-011 | Accessible alarms | UI + QUAL-356 | scaffolded | P/E |
| HMI-012 | Audio/visual alarm UI | UI (supp. to S03 HW) | scaffolded | H/L |
| HMI-013 | Physical control interfaces | board/GPIO | scaffolded | L |
| HMI-014 | UI resource management | UI | scaffolded | H |
| HMI-015 | UI responsiveness monitoring | UI metrics | planned | H |
| HMI-016 | Display-failure fallback | UI + S03 | planned | L |
| HMI-017 | Localization | UI resources | planned | H/E |

One-pager: [S07_hmi.md](subsystems/S07_hmi.md)

### 11.8 S08 Device management (`DEVMGMT-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| DEVMGMT-001 | Device registration | provisioning | scaffolded | H |
| DEVMGMT-002 | Configuration profiles | `mdp_profile.h` / config | scaffolded | H |
| DEVMGMT-003 | Remote diagnostics | fleet RDM | scaffolded | H |
| DEVMGMT-004 | Fleet health monitoring | `mdp_fleet_rdm.h` | scaffolded | H |
| DEVMGMT-005 | Firmware inventory | OTA lifecycle | scaffolded | H |
| DEVMGMT-006 | Remote update management | OTA + fleet | scaffolded | H/L |
| DEVMGMT-007 | Maintenance schedules | planned | planned | H/P |
| DEVMGMT-008 | Calibration schedules | S12 | planned | H/P |
| DEVMGMT-009 | Service mode | factory/diag | scaffolded | H/L |
| DEVMGMT-010 | Factory reset/recovery | provisioning | scaffolded | H/L |
| DEVMGMT-011 | Usage statistics | planned | planned | H |
| DEVMGMT-012 | Fault history | diag + storage | scaffolded | H |
| DEVMGMT-013 | Repair records | production trace | scaffolded | P |
| DEVMGMT-014 | Serial-number integration | identity + MFG | scaffolded | H/P |
| DEVMGMT-015 | HW revision identification | board + trace | scaffolded | H |
| DEVMGMT-016 | Decommissioning | planned | planned | P |

One-pager: [S08_device_management.md](subsystems/S08_device_management.md)

### 11.9 S09 Storage (`STOR-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| STOR-001 | Unified storage abstraction | `mdp_storage.h` | host_tested | H |
| STOR-002 | Flash/NVS/external backends | `mdp_zephyr_nvs.h` | host_tested | H/L |
| STOR-003 | SD/eMMC support | planned backend | deferred_until_gate | L |
| STOR-004 | Transactional record writing | storage | host_tested | H |
| STOR-005 | Power-loss recovery | STORAGE_RECOVERY_V3_10 | host_tested | H/L |
| STOR-006 | Wear management | planned telemetry | planned | L |
| STOR-007 | Integrity checksums | storage | host_tested | H |
| STOR-008 | Storage encryption | SEC + storage | planned | H/L |
| STOR-009 | Retention policies | storage/config | documented | H |
| STOR-010 | Circular/archival storage | storage | scaffolded | H |
| STOR-011 | Capacity monitoring | storage diag | scaffolded | H |
| STOR-012 | Atomic configuration updates | `mdp_config.h` | scaffolded | H |
| STOR-013 | Record sequencing | storage | host_tested | H |
| STOR-014 | Corruption isolation | storage recovery | host_tested | H |
| STOR-015 | Export/recovery tools | tools + export | planned | P |

One-pager: [S09_storage.md](subsystems/S09_storage.md)

### 11.10 S10 Security (`SEC-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| SEC-001 | Secure boot | board + MCUboot | lab_required | L |
| SEC-002 | Signed firmware | OTA manifest | host_tested | H/L |
| SEC-003 | Secure key storage | crypto/keys | host_tested | H/L |
| SEC-004 | Hardware root of trust | board_security | lab_required | L |
| SEC-005 | Device identity certificates | identity | host_tested | H/L |
| SEC-006 | Mutual authentication | planned mTLS | planned | L |
| SEC-007 | Secure provisioning | provisioning | scaffolded | H/P |
| SEC-008 | Anti-rollback | OTA lifecycle | host_tested | H/L |
| SEC-009 | Secure OTA | OTA lifecycle | host_tested | H/L |
| SEC-010 | A/B recovery | MCUboot path | scaffolded | L |
| SEC-011 | Encrypted persistent storage | STOR-008 | planned | H/L |
| SEC-012 | Credential rotation | key lifecycle | host_tested | H |
| SEC-013 | RBAC | `mdp_rbac.h` | documented | H |
| SEC-014 | Security audit logs | `mdp_security_log.h` | host_tested | H |
| SEC-015 | Vulnerability management | TOOLS/SBOM | documented | P |
| SEC-016 | SBOM | scripts | scaffolded | P |
| SEC-017 | Key lifecycle | `mdp_key_lifecycle.h` | host_tested | H |
| SEC-018 | Debug-port protection | board_security | lab_required | L/P |
| SEC-019 | Secure manufacturing provisioning | MFG + SEC | scaffolded | P |

One-pager: [S10_security.md](subsystems/S10_security.md)

### 11.11 S11 Power (`PWR-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| PWR-001 | PMIC integration | `mdp_power.h` | documented | L |
| PWR-002 | Battery fuel-gauge | `mdp_power.h` | documented | L |
| PWR-003 | Brownout detection | power + SAFE | planned | L |
| PWR-004 | Controlled shutdown | power + SAFE/STOR | planned | L |
| PWR-005 | Power-state policies | `mdp_power.h` | documented | H/L |
| PWR-006 | Energy budgeting | power | planned | H/L |
| PWR-007 | Power-failure coordination | `mdp_power_recovery.h` | scaffolded | H/L |

One-pager: [S11_power.md](subsystems/S11_power.md)

### 11.12 S12 Calibration (`CAL-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| CAL-001 | Calibration records | `mdp_calibration.h` | scaffolded | H |
| CAL-002 | Recalibration schedules | DEVMGMT-008 | planned | H/P |
| CAL-003 | Station workflows | MFG procedures | documented | P |
| CAL-004 | Certificate generation hooks | production trace | scaffolded | P |
| CAL-005 | Instance-bound validity | calibration | scaffolded | H |
| CAL-006 | Production calibration traceability | `mdp_production_trace.h` | scaffolded | P |

One-pager: [S12_calibration.md](subsystems/S12_calibration.md)

### 11.13 S13 Diagnostics (`DIAG-`)

| ID | Capability | Interface | Maturity | Acceptance |
|---|---|---|---|---|
| DIAG-001 | Diagnostic taxonomy | health/event | scaffolded | H |
| DIAG-002 | Bounded logs | event/security log | host_tested | H |
| DIAG-003 | Security/safety audit trails | SEC + SAFE | host_tested | H |
| DIAG-004 | Fault history | storage + health | scaffolded | H |
| DIAG-005 | Remote log collection hooks | fleet/conn | planned | P |
| DIAG-006 | Health snapshots | `mdp_health.h` | scaffolded | H |
| DIAG-007 | POST/BIT | health POST | scaffolded | H/L |

One-pager: [S13_diagnostics.md](subsystems/S13_diagnostics.md)

### 11.14 S14 Application framework (`APPFW-`)

Module contracts (not embedded clinical clearance). Each row is `product_owned` for clinical evidence.

| ID | Module | Maturity | Acceptance |
|---|---|---|---|
| APPFW-001 | Patient monitoring framework | documented | H/E |
| APPFW-002 | ECG interfaces | scaffolded | H/E |
| APPFW-003 | PPG/SpO2 interfaces | scaffolded | H/E |
| APPFW-004 | NIBP interfaces | documented | H/E |
| APPFW-005 | Respiratory interfaces | scaffolded | H/E |
| APPFW-006 | Temperature interfaces | scaffolded | H/E |
| APPFW-007 | Glucose interfaces | documented | H/E |
| APPFW-008 | Infusion control framework | documented | H/E + ADR-0007 |
| APPFW-009 | Ventilation control framework | documented | H/E + ADR-0007 |
| APPFW-010 | AED control framework | documented | H/E + ADR-0007 |
| APPFW-011 | Laboratory analyzer framework | documented | H/E |
| APPFW-012 | Maternal/fetal framework | documented | H/E |
| APPFW-013 | Neonatal framework | documented | H/E |
| APPFW-014 | Rehab framework | documented | H/E |
| APPFW-015 | Hospital infrastructure framework | documented | H/E |
| APPFW-016 | Device-specific alarm/control policy binding | scaffolded | H/E |

Registration interface: `mdp_appfw.h`. One-pager: [S14_app_framework.md](subsystems/S14_app_framework.md)

### 11.15 S15 Engineering infrastructure (`TOOLS-` / `ENG-`)

| ID | Capability | Maturity | Acceptance |
|---|---|---|---|
| TOOLS-001 | CLI tools | planned | P |
| TOOLS-002 | Project scaffolding generator | planned | P |
| TOOLS-003 | Board configuration generator | scaffolded | P |
| TOOLS-004 | Device profile generator | scaffolded | P |
| TOOLS-005 | Automated build system | scaffolded | P |
| TOOLS-006 | Firmware packaging | scaffolded | P |
| TOOLS-007 | Firmware signing tools | scaffolded | P |
| TOOLS-008 | Flashing/recovery utilities | planned | P |
| TOOLS-009 | Serial diagnostic console | scaffolded | P |
| TOOLS-010 | Log collection/analysis | planned | P |
| TOOLS-011 | HIL test runner | documented | P |
| TOOLS-012 | Unit/integration framework | host_tested | H |
| TOOLS-013 | Static analysis | planned | P |
| TOOLS-014 | Memory analysis | planned | P |
| TOOLS-015 | Code coverage | planned | P |
| TOOLS-016 | Reproducible builds | planned | P |
| TOOLS-017 | Dependency vulnerability scanning | documented | P |
| TOOLS-018 | SBOM generation | scaffolded | P |
| TOOLS-019 | Release artifact verification | scaffolded | P |
| TOOLS-020 | Docs/API generation | planned | P |

One-pager: [S15_engineering_infra.md](subsystems/S15_engineering_infra.md)

### 11.16 S16 Quality and production (`QMS-` / `MFG-` / `DOCS-`)

| ID | Capability | Maturity | Acceptance |
|---|---|---|---|
| QMS-001 | ISO 13485 alignment hooks | documented | P |
| QMS-002 | ISO 14971 risk process | documented | P/E |
| QMS-003 | IEC 62304 lifecycle evidence | documented | P |
| QMS-004 | IEC 60601-1 considerations | documented | P/E |
| QMS-005 | IEC 60601-1-2 EMC | documented | P |
| QMS-006 | IEC 62366-1 usability | documented | P/E |
| QMS-007 | IEC 81001-5-1 cybersecurity | documented | P |
| QMS-008 | Particular standards matrix | product_owned | E |
| QMS-009 | Requirements traceability | scaffolded | P |
| QMS-010 | Hazard analysis | documented | P/E |
| QMS-011 | Software safety classification | documented | P/E |
| QMS-012 | V&V records | documented | P |
| QMS-013 | Configuration management | documented | P |
| QMS-014 | Design change control | documented | P |
| QMS-015 | CAPA | documented | P |
| QMS-016 | Release approval | documented | P |
| MFG-001 | Factory flash | scaffolded | P |
| MFG-002 | Provision/test | scaffolded | P |
| MFG-003 | Calibration certificates | scaffolded | P |
| MFG-004 | Serial/PCB traceability | scaffolded | P |
| MFG-005 | Yield/EOL/rework | planned | P |
| DOCS-001 | Platform control docs set | scaffolded | P |

One-pager: [S16_quality_production.md](subsystems/S16_quality_production.md)

---

## 12. Gate ↔ subsystem ↔ prefix matrix

| Gate | Subsystems | Prefixes |
|---|---|---|
| G1 | S01 + ADRs + this spec | CORE-, CTRL-, REL- |
| G2 | S02–S14 claimed | ACQ-, SAFE-, MEDDATA-, AI-, CONN-, HMI-, DEVMGMT-, STOR-, SEC-, PWR-, CAL-, DIAG-, APPFW- |
| G3 | S01 boards | CORE-, HW- |
| G4 | S10 | SEC- |
| G5 | S03, S11 | SAFE-, PWR- |
| G6 | S09, S11, S02 | STOR-, PWR-, ACQ- |
| G7 | S06, S04 | CONN-, MEDDATA- |
| G8 | S08, S12, S16/MFG | DEVMGMT-, CAL-, MFG- |
| G9 | S16/QMS | QMS-, QUAL-, DOCS- |
| G10 | Release | REL-400 |

