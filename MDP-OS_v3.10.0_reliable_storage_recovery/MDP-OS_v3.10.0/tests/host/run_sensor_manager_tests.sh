#!/usr/bin/env sh
set -eu
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"
OUT1="${TMPDIR:-/tmp}/mdp_sensor_manager_test"
OUT2="${TMPDIR:-/tmp}/mdp_stream_test"
OUT3="${TMPDIR:-/tmp}/mdp_zephyr_sensor_adapter_test"
OUT4="${TMPDIR:-/tmp}/mdp_board_status_test"
OUT5="${TMPDIR:-/tmp}/mdp_generic_board_probe_test"
OUT6="${TMPDIR:-/tmp}/mdp_max30102_registration_test"
CC="${CC:-cc}"
COMMON="-std=c11 -Wall -Wextra -Werror -I$ROOT/tests/host -I$ROOT/app/include"
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_sensor.c" \
  "$ROOT/tests/host/test_sensor_manager.c" -o "$OUT1"
"$OUT1"
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_stream.c" \
  "$ROOT/tests/host/test_stream.c" -o "$OUT2"
"$OUT2"
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_zephyr_sensor.c" \
  "$ROOT/tests/host/test_zephyr_sensor_adapter.c" -o "$OUT3"
"$OUT3"
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/core/mdp_board_status.c" \
  "$ROOT/tests/host/test_board_status.c" -o "$OUT4"
"$OUT4"

# Compile the board probe against test-only Zephyr Device Tree/device stubs.
# This checks MDP code paths and macro syntax, not the real Zephyr board DTS.
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/core/mdp_board_status.c" \
  "$ROOT/app/src/boards/mdp_board_zephyr.c" \
  "$ROOT/tests/host/test_esp32s3_board_probe.c" -o "$OUT5"
"$OUT5"

# Compile the MDP MAX30102 board registration path with stubbed Zephyr APIs.
# This verifies registration/channel mappings and preserves the incomplete
# streaming requirement; it does not communicate with a physical sensor.
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_sensor.c" \
  "$ROOT/app/src/sensors/mdp_zephyr_sensor.c" \
  "$ROOT/app/src/boards/mdp_board_sensors_zephyr.c" \
  "$ROOT/tests/host/test_max30102_registration.c" -o "$OUT6"
"$OUT6"

# Multiple physical instances of one sensor family are independently addressable.
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_sensor.c" \
  "$ROOT/tests/host/test_sensor_instances.c" -o "${TMPDIR:-/tmp}/mdp_sensor_instances_test"
"${TMPDIR:-/tmp}/mdp_sensor_instances_test"

# Bus-agnostic discovery callback contract (SPI/I3C/UART/ADC/1-Wire board adapters).
# shellcheck disable=SC2086
$CC $COMMON "$ROOT/app/src/sensors/mdp_sensor_discovery.c" \
  "$ROOT/tests/host/test_sensor_discovery_adapter.c" -o "${TMPDIR:-/tmp}/mdp_sensor_discovery_adapter_test"
"${TMPDIR:-/tmp}/mdp_sensor_discovery_adapter_test"

# Pure C DSP primitives: coefficient checks, filter math, DC tracking,
# refractory peak detection and integer-window statistics.
# shellcheck disable=SC2086
$CC -std=c11 -Wall -Wextra -Werror -I"$ROOT/app/include" \
  "$ROOT/app/src/dsp/mdp_dsp_biquad.c" \
  "$ROOT/app/src/dsp/mdp_dsp_dc.c" \
  "$ROOT/app/src/dsp/mdp_dsp_peak.c" \
  "$ROOT/app/src/dsp/mdp_dsp_stats.c" \
  "$ROOT/tests/host/test_dsp_primitives.c" -lm -o "${TMPDIR:-/tmp}/mdp_dsp_primitives_test"
"${TMPDIR:-/tmp}/mdp_dsp_primitives_test"

# Core services: monotonic/wall-clock handling, validated runtime config,
# CRC-protected backend-neutral records, and combined diagnostics snapshot.
# The test store is an in-memory fake; it is not persistent device storage.
# shellcheck disable=SC2086
$CC $COMMON \
  "$ROOT/app/src/services/mdp_time.c" \
  "$ROOT/app/src/services/mdp_config.c" \
  "$ROOT/app/src/services/mdp_storage.c" \
  "$ROOT/app/src/services/mdp_health.c" \
  "$ROOT/tests/host/test_core_services.c" \
  -o "${TMPDIR:-/tmp}/mdp_core_services_test"
"${TMPDIR:-/tmp}/mdp_core_services_test"

# Alarm lifecycle and software heartbeat supervision tests. These test the
# state machines and board callbacks, not an independent hardware alarm path.
# shellcheck disable=SC2086
$CC $COMMON \
  "$ROOT/app/src/services/mdp_alarm.c" \
  "$ROOT/app/src/services/mdp_safety.c" \
  "$ROOT/tests/host/test_alarm_safety.c" \
  -o "${TMPDIR:-/tmp}/mdp_alarm_safety_test"
"${TMPDIR:-/tmp}/mdp_alarm_safety_test"

# MDP-AI model registry, preprocessing-range checks, backend inference contract,
# confidence gate, result validation and fail-closed backend fault behavior.
# shellcheck disable=SC2086
$CC $COMMON \
  "$ROOT/app/src/ai/mdp_ai.c" \
  "$ROOT/tests/host/test_ai_framework.c" \
  -o "${TMPDIR:-/tmp}/mdp_ai_framework_test"
"${TMPDIR:-/tmp}/mdp_ai_framework_test"

# Connectivity state machine, secure transport policy and bounded RAM outbox.
# This fake backend validates contracts; it is not a real Wi-Fi/MQTT connection.
# shellcheck disable=SC2086
$CC $COMMON \
  "$ROOT/app/src/services/mdp_connectivity.c" \
  "$ROOT/tests/host/test_connectivity.c" \
  -o "${TMPDIR:-/tmp}/mdp_connectivity_test"
"${TMPDIR:-/tmp}/mdp_connectivity_test"

# Platform security evidence assessment; no hardware security is enabled by this test.
# shellcheck disable=SC2086
$CC $COMMON \
  "$ROOT/app/src/services/mdp_security.c" \
  "$ROOT/tests/host/test_security.c" \
  -o "${TMPDIR:-/tmp}/mdp_security_test"
"${TMPDIR:-/tmp}/mdp_security_test"

# Validate the documented board target matrix (static JSON checks only).
python3 "$ROOT/tests/host/test_board_matrix.py"
