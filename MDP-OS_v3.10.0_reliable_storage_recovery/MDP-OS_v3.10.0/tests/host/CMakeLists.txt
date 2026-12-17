cmake_minimum_required(VERSION 3.20)
project(mdp_os_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

get_filename_component(MDP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(MDP_INCLUDE "${MDP_ROOT}/app/include")
set(ZEPHYR_STUBS "${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    add_compile_options(/FI"${CMAKE_CURRENT_SOURCE_DIR}/msvc_errno.h")
else()
    add_compile_options(-include "${CMAKE_CURRENT_SOURCE_DIR}/msvc_errno.h")
endif()
# Assertions in these C harnesses execute the operations being tested.
if(MSVC)
    add_compile_options(/UNDEBUG)
else()
    add_compile_options(-UNDEBUG)
endif()

add_executable(mdp_sensor_manager_test
    "${MDP_ROOT}/app/src/sensors/mdp_sensor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_sensor_manager.c")
target_include_directories(mdp_sensor_manager_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_stream_test
    "${MDP_ROOT}/app/src/sensors/mdp_stream.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_stream.c")
target_include_directories(mdp_stream_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_board_status_test
    "${MDP_ROOT}/app/src/core/mdp_board_status.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_board_status.c")
target_include_directories(mdp_board_status_test PRIVATE "${MDP_INCLUDE}")

add_executable(mdp_generic_board_probe_test
    "${MDP_ROOT}/app/src/core/mdp_board_status.c"
    "${MDP_ROOT}/app/src/boards/mdp_board_zephyr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_esp32s3_board_probe.c")
target_include_directories(mdp_generic_board_probe_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_zephyr_sensor_adapter_test
    "${MDP_ROOT}/app/src/sensors/mdp_zephyr_sensor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_zephyr_sensor_adapter.c")
target_include_directories(mdp_zephyr_sensor_adapter_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_max30102_registration_test
    "${MDP_ROOT}/app/src/sensors/mdp_sensor.c"
    "${MDP_ROOT}/app/src/sensors/mdp_zephyr_sensor.c"
    "${MDP_ROOT}/app/src/boards/mdp_board_sensors_zephyr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_max30102_registration.c")
target_include_directories(mdp_max30102_registration_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_sensor_manager_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_stream_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_board_status_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_generic_board_probe_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_zephyr_sensor_adapter_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_max30102_registration_test PRIVATE -Wall -Wextra -Werror)
endif()


add_executable(mdp_dsp_primitives_test
    "${MDP_ROOT}/app/src/dsp/mdp_dsp_biquad.c"
    "${MDP_ROOT}/app/src/dsp/mdp_dsp_dc.c"
    "${MDP_ROOT}/app/src/dsp/mdp_dsp_peak.c"
    "${MDP_ROOT}/app/src/dsp/mdp_dsp_stats.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_dsp_primitives.c")
target_include_directories(mdp_dsp_primitives_test PRIVATE "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_dsp_primitives_test PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(mdp_core_services_test
    "${MDP_ROOT}/app/src/services/mdp_time.c"
    "${MDP_ROOT}/app/src/services/mdp_config.c"
    "${MDP_ROOT}/app/src/services/mdp_storage.c"
    "${MDP_ROOT}/app/src/services/mdp_health.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_core_services.c")
target_include_directories(mdp_core_services_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_core_services_test PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(mdp_alarm_safety_test
    "${MDP_ROOT}/app/src/services/mdp_alarm.c"
    "${MDP_ROOT}/app/src/services/mdp_safety.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/watchdog_stub.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_alarm_safety.c")
target_include_directories(mdp_alarm_safety_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_alarm_safety_test PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(mdp_ai_framework_test
    "${MDP_ROOT}/app/src/ai/mdp_ai.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_ai_framework.c")
target_include_directories(mdp_ai_framework_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_ai_framework_test PRIVATE -Wall -Wextra -Werror)
endif()

enable_testing()
add_test(NAME sensor_manager COMMAND mdp_sensor_manager_test)
add_test(NAME waveform_stream COMMAND mdp_stream_test)
add_test(NAME board_status COMMAND mdp_board_status_test)
add_test(NAME generic_board_probe_stubbed COMMAND mdp_generic_board_probe_test)
add_test(NAME zephyr_sensor_adapter COMMAND mdp_zephyr_sensor_adapter_test)
add_test(NAME max30102_registration COMMAND mdp_max30102_registration_test)
add_test(NAME dsp_primitives COMMAND mdp_dsp_primitives_test)
add_test(NAME core_services COMMAND mdp_core_services_test)
add_test(NAME alarm_safety COMMAND mdp_alarm_safety_test)
add_test(NAME ai_framework COMMAND mdp_ai_framework_test)

add_executable(mdp_connectivity_test
    "${MDP_ROOT}/app/src/services/mdp_connectivity.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_connectivity.c")
target_include_directories(mdp_connectivity_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_security_test
    "${MDP_ROOT}/app/src/services/mdp_security.c"
    "${MDP_ROOT}/app/src/services/mdp_security_log.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_security.c")
target_include_directories(mdp_security_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_connectivity_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_security_test PRIVATE -Wall -Wextra -Werror)
endif()

add_test(NAME connectivity_outbox COMMAND mdp_connectivity_test)
add_test(NAME security_assessment COMMAND mdp_security_test)

add_executable(mdp_phase1_security_gate_test
    "${MDP_ROOT}/app/src/services/mdp_security.c"
    "${MDP_ROOT}/app/src/services/mdp_security_log.c"
    "${MDP_ROOT}/app/src/services/mdp_device_identity.c"
    "${MDP_ROOT}/app/src/services/mdp_ota_lifecycle.c"
    "${MDP_ROOT}/app/src/services/mdp_ota_manifest.c"
    "${MDP_ROOT}/app/src/services/mdp_crypto.c"
    "${MDP_ROOT}/app/src/services/mdp_key_lifecycle.c"
    "${MDP_ROOT}/app/src/services/mdp_credential_psa.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_phase1_security_gate.c")
target_include_directories(mdp_phase1_security_gate_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

add_executable(mdp_readiness_scaffolding_test
    "${MDP_ROOT}/app/src/services/mdp_connectivity_manager.c"
    "${MDP_ROOT}/app/src/services/mdp_cellular_modem.c"
    "${MDP_ROOT}/app/src/services/mdp_safe_state.c"
    "${MDP_ROOT}/app/src/services/mdp_sensor_plausibility.c"
    "${MDP_ROOT}/app/src/services/mdp_power_recovery.c"
    "${MDP_ROOT}/app/src/services/mdp_fleet_rdm.c"
    "${MDP_ROOT}/app/src/services/mdp_crypto.c"
    "${MDP_ROOT}/app/src/services/mdp_credential_psa.c"
    "${MDP_ROOT}/app/src/services/mdp_security_log.c"
    "${MDP_ROOT}/app/src/ai/mdp_ai_preprocess.c"
    "${MDP_ROOT}/app/src/ai/mdp_ai_model_deploy.c"
    "${MDP_ROOT}/app/src/core/mdp_profile.c"
    "${MDP_ROOT}/app/src/profiles/profile_reference.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_readiness_scaffolding.c")
target_include_directories(mdp_readiness_scaffolding_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_phase1_security_gate_test PRIVATE -Wall -Wextra -Werror)
    target_compile_options(mdp_readiness_scaffolding_test PRIVATE -Wall -Wextra -Werror)
endif()

add_test(NAME phase1_security_gate COMMAND mdp_phase1_security_gate_test)
add_test(NAME readiness_scaffolding COMMAND mdp_readiness_scaffolding_test)

add_executable(mdp_connectivity_security_ext_test
    "${MDP_ROOT}/app/src/boards/mdp_board_security.c"
    "${MDP_ROOT}/app/src/services/mdp_security.c"
    "${MDP_ROOT}/app/src/services/mdp_security_log.c"
    "${MDP_ROOT}/app/src/services/mdp_device_identity.c"
    "${MDP_ROOT}/app/src/services/mdp_wifi_credentials_store.c"
    "${MDP_ROOT}/app/src/services/mdp_crypto.c"
    "${MDP_ROOT}/app/src/services/mdp_credential_psa.c"
    "${MDP_ROOT}/app/src/services/mdp_ble_privacy.c"
    "${MDP_ROOT}/app/src/services/mdp_ethernet_link.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_connectivity_security_ext.c")
target_include_directories(mdp_connectivity_security_ext_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_connectivity_security_ext_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME connectivity_security_ext COMMAND mdp_connectivity_security_ext_test)

add_executable(mdp_alarm_supervisor_test
    "${MDP_ROOT}/app/src/services/mdp_alarm_supervisor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_alarm_supervisor.c")
target_include_directories(mdp_alarm_supervisor_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_alarm_supervisor_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME alarm_supervisor COMMAND mdp_alarm_supervisor_test)

add_executable(mdp_calibration_persistence_test
    "${MDP_ROOT}/app/src/acquisition/mdp_calibration.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_calibration_persistence.c")
target_include_directories(mdp_calibration_persistence_test PRIVATE "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_calibration_persistence_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME calibration_persistence_contract COMMAND mdp_calibration_persistence_test)

add_executable(mdp_meddata_actuator_security_lab_test
    "${MDP_ROOT}/app/src/services/mdp_meddata.c"
    "${MDP_ROOT}/app/src/core/mdp_measurement.c"
    "${MDP_ROOT}/app/src/services/mdp_actuator_guard.c"
    "${MDP_ROOT}/app/src/boards/mdp_board_security.c"
    "${MDP_ROOT}/app/src/boards/mdp_board_security_esp32s3.c"
    "${MDP_ROOT}/app/src/services/mdp_security.c"
    "${MDP_ROOT}/app/src/services/mdp_security_log.c"
    "${MDP_ROOT}/app/src/services/mdp_device_identity.c"
    "${MDP_ROOT}/app/src/services/mdp_storage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_meddata_actuator_security_lab.c")
target_include_directories(mdp_meddata_actuator_security_lab_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_meddata_actuator_security_lab_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME meddata_actuator_security_lab COMMAND mdp_meddata_actuator_security_lab_test)

add_executable(mdp_platform_api_closures_test
    "${MDP_ROOT}/app/src/core/mdp_service.c"
    "${MDP_ROOT}/app/src/services/mdp_power.c"
    "${MDP_ROOT}/app/src/services/mdp_safe_state.c"
    "${MDP_ROOT}/app/src/services/mdp_rbac.c"
    "${MDP_ROOT}/app/src/services/mdp_appfw.c"
    "${MDP_ROOT}/app/src/services/mdp_meddata.c"
    "${MDP_ROOT}/app/src/core/mdp_measurement.c"
    "${MDP_ROOT}/app/src/acquisition/mdp_sensor_fusion.c"
    "${MDP_ROOT}/app/src/services/mdp_schedule.c"
    "${MDP_ROOT}/app/src/ai/mdp_ai_monitor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_platform_api_closures.c")
target_include_directories(mdp_platform_api_closures_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_platform_api_closures_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME platform_api_closures COMMAND mdp_platform_api_closures_test)

add_executable(mdp_v41_software_band_test
    "${MDP_ROOT}/app/src/services/mdp_meddata.c"
    "${MDP_ROOT}/app/src/core/mdp_measurement.c"
    "${MDP_ROOT}/app/src/services/mdp_proto_client.c"
    "${MDP_ROOT}/app/src/ui/mdp_hmi_policy.c"
    "${MDP_ROOT}/app/src/services/mdp_storage_policy.c"
    "${MDP_ROOT}/app/src/services/mdp_fleet_ops.c"
    "${MDP_ROOT}/app/src/ai/mdp_ai_provenance.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_v41_software_band.c")
target_include_directories(mdp_v41_software_band_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_v41_software_band_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME v41_software_band COMMAND mdp_v41_software_band_test)

add_executable(mdp_work_role_ui_config_test
    "${MDP_ROOT}/app/src/core/mdp_work_role.c"
    "${MDP_ROOT}/app/src/core/mdp_service.c"
    "${MDP_ROOT}/app/src/services/mdp_appfw.c"
    "${MDP_ROOT}/app/src/services/mdp_config.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_work_role_ui_config.c")
target_include_directories(mdp_work_role_ui_config_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_work_role_ui_config_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME work_role_ui_config COMMAND mdp_work_role_ui_config_test)

add_executable(mdp_product_register_test
    "${MDP_ROOT}/app/src/core/mdp_product_register.c"
    "${MDP_ROOT}/app/src/core/mdp_work_role.c"
    "${MDP_ROOT}/app/src/core/mdp_service.c"
    "${MDP_ROOT}/app/src/services/mdp_appfw.c"
    "${MDP_ROOT}/app/src/services/mdp_config.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_product_register.c")
target_include_directories(mdp_product_register_test PRIVATE
    "${ZEPHYR_STUBS}" "${MDP_INCLUDE}" "${MDP_ROOT}/app/src/core")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mdp_product_register_test PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME product_register COMMAND mdp_product_register_test)

foreach(sensor_suite IN ITEMS sensor_instances sensor_discovery_adapter)
    if(sensor_suite STREQUAL "sensor_instances")
        set(adapter_source "${MDP_ROOT}/app/src/sensors/mdp_sensor.c")
    else()
        set(adapter_source "${MDP_ROOT}/app/src/sensors/mdp_sensor_discovery.c")
    endif()
    add_executable(mdp_${sensor_suite}_test "${CMAKE_CURRENT_SOURCE_DIR}/test_${sensor_suite}.c" "${adapter_source}")
    target_include_directories(mdp_${sensor_suite}_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
    target_compile_definitions(mdp_${sensor_suite}_test PRIVATE CONFIG_MDP_SENSOR_MAX_PROBES=32)
    add_test(NAME ${sensor_suite} COMMAND mdp_${sensor_suite}_test)
endforeach()

add_executable(mdp_recovery_regressions_test
    "${MDP_ROOT}/app/src/services/mdp_safe_state.c"
    "${MDP_ROOT}/app/src/services/mdp_actuator_guard.c"
    "${MDP_ROOT}/app/src/services/mdp_sensor_plausibility.c"
    "${MDP_ROOT}/app/src/acquisition/mdp_sensor_fusion.c"
    "${MDP_ROOT}/app/src/core/mdp_measurement.c"
    "${MDP_ROOT}/app/src/services/mdp_offline.c"
    "${MDP_ROOT}/app/src/services/mdp_meddata.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_recovery_regressions.c")
target_include_directories(mdp_recovery_regressions_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
target_compile_definitions(mdp_recovery_regressions_test PRIVATE MDP_TEST_CLOCK=1)
add_test(NAME recovery_regressions COMMAND mdp_recovery_regressions_test)

add_executable(mdp_local_setup_test
    "${MDP_ROOT}/app/src/services/mdp_setup.c"
    "${MDP_ROOT}/app/src/services/mdp_portal_codec.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_local_setup.c")
target_include_directories(mdp_local_setup_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
target_compile_definitions(mdp_local_setup_test PRIVATE MDP_TEST_CLOCK=1)
add_test(NAME local_setup COMMAND mdp_local_setup_test)

add_executable(mdp_product_runtime_test
    "${MDP_ROOT}/app/src/core/mdp_product_runtime.c"
    "${MDP_ROOT}/app/src/services/mdp_config.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_product_runtime.c")
target_include_directories(mdp_product_runtime_test PRIVATE "${ZEPHYR_STUBS}" "${MDP_INCLUDE}")
target_compile_definitions(mdp_product_runtime_test PRIVATE MDP_TEST_CLOCK=1 MDP_TEST_PRODUCTS=1)
add_test(NAME product_runtime COMMAND mdp_product_runtime_test)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME product_contracts_schema COMMAND "${Python3_EXECUTABLE}" "${MDP_ROOT}/scripts/generate_product_contracts.py" --check)
add_test(NAME library_catalogue COMMAND "${Python3_EXECUTABLE}" "${MDP_ROOT}/scripts/libraries.py" validate)
