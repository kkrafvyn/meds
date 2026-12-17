cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(mdp_os)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/generate_product_contracts.py" --check
    RESULT_VARIABLE MDP_CONTRACT_CHECK_RESULT)
if(NOT MDP_CONTRACT_CHECK_RESULT EQUAL 0)
    message(FATAL_ERROR "Product contract validation failed; regenerate/review the contract source")
endif()

set(MDP_PROFILE "reference" CACHE STRING "MDP product profile")
set_property(CACHE MDP_PROFILE PROPERTY STRINGS reference p01_sepsis patient_monitor wearable_monitor maternal_neonatal portable_diagnostics infusion_surgical home_emergency rehab_assistive hospital_infra)

# A catalogue selection identifies a family-baseline build, not a completed
# product implementation. Keep exact identities in build artifacts and reject
# nonexistent IDs or incompatible family selections before compiling.
set(MDP_PRODUCT_ID "" CACHE STRING "Exact catalogue ID for a family-baseline build")
if(NOT MDP_PRODUCT_ID STREQUAL "")
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/core/mdp_product_register.inc"
        MDP_CATALOGUE_LINE REGEX "^[ ]*\\{\"${MDP_PRODUCT_ID}\",")
    if(NOT MDP_CATALOGUE_LINE OR NOT MDP_PRODUCT_ID MATCHES "^MDP-[PDMHETRI][0-9][0-9]$")
        message(FATAL_ERROR "Unknown catalogue product '${MDP_PRODUCT_ID}'")
    endif()
    string(SUBSTRING "${MDP_PRODUCT_ID}" 4 1 MDP_PRODUCT_DIVISION)
    if(MDP_PRODUCT_ID STREQUAL "MDP-P01")
        set(MDP_EXPECTED_PROFILE p01_sepsis)
    elseif(MDP_PRODUCT_ID STREQUAL "MDP-P03")
        set(MDP_EXPECTED_PROFILE wearable_monitor)
    elseif(MDP_PRODUCT_DIVISION STREQUAL "P")
        set(MDP_EXPECTED_PROFILE patient_monitor)
    elseif(MDP_PRODUCT_DIVISION STREQUAL "D")
        set(MDP_EXPECTED_PROFILE portable_diagnostics)
    elseif(MDP_PRODUCT_DIVISION STREQUAL "M")
        set(MDP_EXPECTED_PROFILE maternal_neonatal)
    elseif(MDP_PRODUCT_DIVISION MATCHES "^[HE]$")
        set(MDP_EXPECTED_PROFILE home_emergency)
    elseif(MDP_PRODUCT_DIVISION STREQUAL "T")
        set(MDP_EXPECTED_PROFILE infusion_surgical)
    elseif(MDP_PRODUCT_DIVISION STREQUAL "R")
        set(MDP_EXPECTED_PROFILE rehab_assistive)
    else()
        set(MDP_EXPECTED_PROFILE hospital_infra)
    endif()
    if(MDP_PROFILE STREQUAL "reference")
        set(MDP_PROFILE "${MDP_EXPECTED_PROFILE}")
    elseif(NOT MDP_PROFILE STREQUAL MDP_EXPECTED_PROFILE)
        message(FATAL_ERROR "${MDP_PRODUCT_ID} requires family profile ${MDP_EXPECTED_PROFILE}, got ${MDP_PROFILE}")
    endif()
    set_property(SOURCE src/core/mdp_profile.c APPEND PROPERTY COMPILE_DEFINITIONS
        "MDP_BUILD_PRODUCT_ID=\"${MDP_PRODUCT_ID}\"")
    message(STATUS "Catalogue identity: ${MDP_PRODUCT_ID}; family baseline only")
endif()

set(MDP_SOURCES
    src/main.c
    src/core/mdp_profile.c
    src/core/mdp_event.c
    src/core/mdp_measurement.c
    src/acquisition/mdp_calibration.c
    src/acquisition/mdp_acquisition.c
    src/acquisition/mdp_acquisition_buffer.c
    src/acquisition/mdp_acquisition_stream.c
    src/acquisition/mdp_zephyr_adc.c
    src/core/mdp_board_status.c
    src/ai/mdp_ai.c
    src/ai/mdp_ai_micro.c
    src/ai/mdp_ai_model_store.c
    src/services/mdp_connectivity.c
    src/services/mdp_wifi.c
    src/services/mdp_wifi_reconnect.c
    src/services/mdp_wifi_ap.c
    src/services/mdp_device_wifi_config.c
    src/services/mdp_http_portal.c
    src/services/mdp_portal_codec.c
    src/services/mdp_setup.c
    src/services/mdp_setup_runtime.c
    src/services/mdp_inventory.c
    src/services/mdp_offline.c
    src/services/mdp_ble_gatt.c
    src/services/mdp_display.c
    src/services/mdp_display_multi.c
    src/services/mdp_display_power.c
    src/ui/mdp_waveform_view.c
    src/ui/mdp_ui.c
    src/services/mdp_comm.c
    src/services/mdp_matter.c
    src/services/mdp_zigbee.c
    src/services/mdp_security.c
    src/services/mdp_security_log.c
    src/services/mdp_device_identity.c
    src/services/mdp_ota_lifecycle.c
    src/services/mdp_ota_manifest.c
    src/services/mdp_crypto.c
    src/services/mdp_key_lifecycle.c
    src/services/mdp_connectivity_manager.c
    src/services/mdp_cellular_modem.c
    src/services/mdp_safe_state.c
    src/services/mdp_sensor_plausibility.c
    src/services/mdp_power_recovery.c
    src/ai/mdp_ai_preprocess.c
    src/ai/mdp_ai_model_deploy.c
    src/services/mdp_provisioning.c
    src/services/mdp_factory_diagnostics.c
    src/services/mdp_production_trace.c
    src/services/mdp_fleet_rdm.c
    src/dsp/mdp_dsp_biquad.c
    src/dsp/mdp_dsp_dc.c
    src/dsp/mdp_dsp_peak.c
    src/dsp/mdp_dsp_stats.c
    src/services/mdp_time.c
    src/services/mdp_config.c
    src/services/mdp_config_shell.c
    src/services/mdp_storage.c
    src/services/mdp_zephyr_nvs.c
    src/services/mdp_watchdog_zephyr.c
    src/services/mdp_alarm_gpio.c
    src/services/mdp_ota_mcuboot.c
    src/services/mdp_zephyr_can.c
    src/services/mdp_zephyr_rs485.c
    src/services/mdp_credential_psa.c
    src/services/mdp_health.c
    src/services/mdp_alarm.c
    src/services/mdp_alarm_supervisor.c
    src/services/mdp_alarm_supervisor_gpio.c
    src/services/mdp_safety.c
    src/services/mdp_safety_runtime.c
    src/sensors/mdp_sensor.c
    src/sensors/mdp_sensor_health.c
    src/sensors/mdp_sensor_discovery.c
    src/sensors/mdp_sensor_profile.c
    src/sensors/mdp_stream.c
    src/sensors/mdp_zephyr_sensor.c
    src/boards/mdp_board_zephyr.c
    src/boards/mdp_board_sensors_zephyr.c
    src/boards/mdp_board_security.c
    src/boards/mdp_board_security_esp32s3.c
    src/boards/mdp_pinmux.c
    src/boards/mdp_pinmux_soc.c
    src/services/mdp_wifi_credentials_store.c
    src/services/mdp_ble_privacy.c
    src/services/mdp_ethernet_link.c
    src/services/mdp_meddata.c
    src/services/mdp_actuator_guard.c
    src/core/mdp_service.c
    src/core/mdp_work_role.c
    src/core/mdp_product_register.c
    src/core/mdp_product_runtime.c
    src/services/mdp_power.c
    src/services/mdp_bmon.c
    src/services/mdp_rbac.c
    src/services/mdp_appfw.c
    src/services/mdp_schedule.c
    src/acquisition/mdp_sensor_fusion.c
    src/ai/mdp_ai_monitor.c
    src/ai/mdp_ai_provenance.c
    src/services/mdp_proto_client.c
    src/ui/mdp_hmi_policy.c
    src/services/mdp_storage_policy.c
    src/services/mdp_fleet_ops.c
)

if(MDP_PROFILE STREQUAL "reference")
    list(APPEND MDP_SOURCES src/profiles/profile_reference.c)
    set(MDP_PROFILE_DEFINE MDP_PROFILE_REFERENCE=1)
elseif(MDP_PROFILE STREQUAL "p01_sepsis")
    list(APPEND MDP_SOURCES src/profiles/profile_p01_sepsis.c src/acquisition/mdp_max30102_stream.c src/acquisition/mdp_ad8232.c)
    set(MDP_PROFILE_DEFINE MDP_PROFILE_P01_SEPSIS=1)
elseif(MDP_PROFILE MATCHES "^(patient_monitor|wearable_monitor|maternal_neonatal|portable_diagnostics|infusion_surgical|home_emergency|rehab_assistive|hospital_infra)$")
    list(APPEND MDP_SOURCES "src/profiles/profile_${MDP_PROFILE}.c")
    string(TOUPPER "${MDP_PROFILE}" MDP_PROFILE_UPPER)
    set(MDP_PROFILE_DEFINE "MDP_PROFILE_${MDP_PROFILE_UPPER}=1")
else()
    message(FATAL_ERROR "Unsupported MDP_PROFILE='${MDP_PROFILE}'. See supported profile list.")
endif()

if(CONFIG_MDP_ZEPHYR_DMA_STREAM)
    list(APPEND MDP_SOURCES src/acquisition/mdp_zephyr_dma_stream.c)
endif()

target_sources(app PRIVATE ${MDP_SOURCES})
target_include_directories(app PRIVATE include src/core)
target_compile_definitions(app PRIVATE ${MDP_PROFILE_DEFINE})

if(DEFINED BOARD AND NOT BOARD STREQUAL "")
    set(MDP_BOARD_TARGET_VALUE "${BOARD}")
else()
    set(MDP_BOARD_TARGET_VALUE "unspecified-zephyr-board")
endif()
target_compile_definitions(app PRIVATE "MDP_BOARD_TARGET=\"${MDP_BOARD_TARGET_VALUE}\"")

# Pin providers are selected by the exact Zephyr board target, never by vendor
# family alone. Each provider only declares routes grounded in that board's
# published DTS/documentation; custom targets use imported manifests.
if(BOARD STREQUAL "esp32s3_devkitc/esp32s3/procpu" OR (BOARD STREQUAL "esp32s3_devkitc" AND CONFIG_SOC_ESP32S3))
    target_compile_definitions(app PRIVATE MDP_PIN_PROFILE_ESP32S3=1)
elseif(BOARD STREQUAL "nrf52840dk/nrf52840")
    target_compile_definitions(app PRIVATE MDP_PIN_PROFILE_NRF52840DK=1)
elseif(BOARD STREQUAL "rpi_pico/rp2040")
    target_compile_definitions(app PRIVATE MDP_PIN_PROFILE_RPI_PICO=1)
elseif(BOARD STREQUAL "nucleo_f446re")
    target_compile_definitions(app PRIVATE MDP_PIN_PROFILE_NUCLEO_F446RE=1)
elseif(BOARD STREQUAL "frdm_mcxn947/mcxn947/cpu0")
    target_compile_definitions(app PRIVATE MDP_PIN_PROFILE_FRDM_MCXN947_CPU0=1)
endif()

message(STATUS "MDP-OS product profile: ${MDP_PROFILE}")
message(STATUS "MDP-OS Zephyr board target: ${MDP_BOARD_TARGET_VALUE}")
