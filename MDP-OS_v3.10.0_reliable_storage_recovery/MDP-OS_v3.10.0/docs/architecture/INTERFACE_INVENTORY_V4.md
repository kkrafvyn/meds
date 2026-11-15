# Interface inventory v4

Maps `mdp_*.h` (and planned stubs) → subsystem → maturity → primary requirement IDs.  
Maturity is approximate at v3.14.0; authoritative status is `REQUIREMENTS_REGISTER.csv`.

## Existing headers

| Header | Subsystem | Maturity | Requirement IDs |
|---|---|---|---|
| `mdp_board.h` | S01 | scaffolded | CORE-001, CORE-010 |
| `mdp_pinmux.h` | S01 | scaffolded | CORE-004 |
| `mdp_event.h` | S01/S13 | scaffolded / host_tested | CORE-008, CORE-013, DIAG-002 |
| `mdp_profile.h` | S01/S08/S14 | scaffolded | CORE-012, DEVMGMT-002, APPFW-016 |
| `mdp_sensor_discovery.h` | S01/S02 | scaffolded | CORE-003 |
| `mdp_acquisition.h` | S02 | scaffolded | ACQ-001, ACQ-012 |
| `mdp_acquisition_buffer.h` | S02 | scaffolded | ACQ-013 |
| `mdp_acquisition_stream.h` | S02 | scaffolded | ACQ-013 |
| `mdp_stream.h` | S02 | scaffolded | ACQ-009 |
| `mdp_zephyr_dma_stream.h` | S02 | scaffolded | ACQ-002, ACQ-003 |
| `mdp_dsp.h` | S02 | scaffolded | ACQ-008, ACQ-010 |
| `mdp_sensor.h` | S02 | scaffolded | ACQ-* |
| `mdp_sensor_health.h` | S02 | scaffolded | ACQ-007, ACQ-014, ACQ-015 |
| `mdp_zephyr_sensor.h` | S02 | scaffolded | ACQ-* |
| `mdp_zephyr_adc.h` | S02 | scaffolded | ACQ-* |
| `mdp_ad8232.h` | S02/S14 | scaffolded | APPFW-002 |
| `mdp_max30102_stream.h` | S02/S14 | scaffolded | APPFW-003 |
| `mdp_measurement.h` | S04 | scaffolded | MEDDATA-001, MEDDATA-004, ACQ-011 |
| `mdp_time.h` | S01/S04 | scaffolded | ACQ-004, MEDDATA-006 |
| `mdp_safety.h` / `mdp_safety_runtime.h` | S03 | scaffolded | SAFE-001, SAFE-006, SAFE-014 |
| `mdp_safe_state.h` | S03 | scaffolded | SAFE-004 |
| `mdp_alarm.h` / `mdp_alarm_supervisor*.h` / `mdp_alarm_gpio.h` | S03 | scaffolded | SAFE-002, SAFE-008, SAFE-009 |
| `mdp_watchdog_zephyr.h` | S03 | scaffolded | SAFE-003 |
| `mdp_sensor_plausibility.h` | S03 | scaffolded | SAFE-007 |
| `mdp_power_recovery.h` | S03/S11 | scaffolded | SAFE-010, PWR-007 |
| `mdp_health.h` | S03/S13 | scaffolded | SAFE-012, DIAG-001, DIAG-006, DIAG-007 |
| `mdp_ai.h` / `mdp_ai_micro.h` | S05 | scaffolded | AI-001, AI-002 |
| `mdp_ai_preprocess.h` | S05 | host_tested | AI-009 |
| `mdp_ai_model_deploy.h` / `mdp_ai_model_store.h` | S05 | scaffolded | AI-005…AI-008 |
| `mdp_wifi*.h` / `mdp_wifi_credentials_store.h` / `mdp_wifi_reconnect.h` | S06 | scaffolded | CONN-001, CONN-017 |
| `mdp_ble_gatt.h` / `mdp_ble_privacy.h` | S06 | scaffolded | CONN-002, CONN-019 |
| `mdp_ethernet_link.h` | S06 | scaffolded | CONN-003 |
| `mdp_cellular_modem.h` | S06 | scaffolded | CONN-004 |
| `mdp_connectivity*.h` / `mdp_comm.h` | S06 | scaffolded | CONN-012…018 |
| `mdp_zephyr_can.h` / `mdp_zephyr_rs485.h` | S06 | scaffolded | CONN-006, CONN-007 |
| `mdp_matter.h` / `mdp_zigbee.h` | S06 | scaffolded | CONN-011, CONN-009 |
| `mdp_display*.h` / `mdp_ui.h` / `mdp_waveform_view.h` | S07 | scaffolded | HMI-001…014 |
| `mdp_display_power.h` | S07/S11 | scaffolded | HMI-009, HMI-010 |
| `mdp_provisioning.h` | S08/S10 | scaffolded | DEVMGMT-001, SEC-007 |
| `mdp_factory_diagnostics.h` | S08 | scaffolded | DEVMGMT-009 |
| `mdp_production_trace.h` | S08/S12/S16 | scaffolded | DEVMGMT-013, CAL-004, MFG-004 |
| `mdp_fleet_rdm.h` | S08 | scaffolded | DEVMGMT-003, DEVMGMT-004 |
| `mdp_storage.h` / `mdp_zephyr_nvs.h` / `mdp_config.h` | S09 | host_tested / scaffolded | STOR-001…014 |
| `mdp_security*.h` / `mdp_device_identity.h` | S10 | host_tested | SEC-005, SEC-014 |
| `mdp_ota_*.h` | S10 | host_tested / scaffolded | SEC-002, SEC-008…010 |
| `mdp_crypto.h` / `mdp_key_lifecycle.h` / `mdp_credential_psa.h` | S10 | host_tested | SEC-003, SEC-012, SEC-017 |
| `mdp_board_security.h` | S10 | lab_required | SEC-001, SEC-004, SEC-018 |
| `mdp_calibration.h` | S12 | scaffolded | CAL-001, CAL-005, ACQ-005 |

## Planned interface stubs (docs-first anchors)

| Header | Subsystem | Requirement IDs | Notes |
|---|---|---|---|
| `mdp_meddata_observation.h` | S04 | MEDDATA-003 | Observation record contract |
| `mdp_meddata_context.h` | S04 | MEDDATA-002 | Patient/encounter context |
| `mdp_meddata_export.h` | S04 | MEDDATA-008…011, 013 | Gateway export hooks (not hospital DB) |
| `mdp_power.h` | S11 | PWR-001…006 | PMIC/fuel/brownout policy |
| `mdp_appfw.h` | S14 | APPFW-000…016 | Module registration |
| `mdp_rbac.h` | S10 | SEC-013 | Access policy |
| `mdp_service.h` | S01 | CORE-009 | Service lifecycle (planned) |

Tooling contracts: `scripts/security/` for SBOM/sign/verify (`TOOLS-018`, `TOOLS-019`, `SEC-016`).

Thin stubs may exist only to anchor register `evidence_artifact` paths — not fake protocol implementations.
