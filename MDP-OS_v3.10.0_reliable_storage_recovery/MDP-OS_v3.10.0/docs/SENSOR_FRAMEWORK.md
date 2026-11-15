# MDP-OS Sensor Framework — v1.4.0

## Purpose

The sensor framework provides one MDP-owned interface for registering, initializing, reading, self-testing and supervising sensors across product profiles. It is deliberately separate from the clinical measurement algorithms.

## Two acquisition paths

### Scalar / low-rate acquisition

Use `mdp_sensor_register()` with an `mdp_sensor_ops` implementation. `mdp_sensor_read()` invokes the driver in thread context and returns a normalized `mdp_sensor_sample`.

This path is suitable for low-rate measurements such as temperature, ambient pressure, battery information and other slow-changing channels. A driver may implement `self_test`; it may leave streaming callbacks unset.

### High-rate waveform acquisition

ECG, PPG, audio and other continuous signals must not be acquired by repeatedly calling a blocking sensor-read API from an interrupt handler. A driver implements `start_stream` / `stop_stream`, acquires data using its appropriate timer, interrupt, FIFO or DMA mechanism, groups the samples into `mdp_stream_frame` blocks and publishes them with `mdp_stream_publish()`.

`mdp_stream_frame` currently supports up to 32 signed 32-bit samples per frame. The queue is bounded and uses no dynamic allocation. Drivers publishing from ISR context must pass `K_NO_WAIT`; a full queue increments the dropped-frame counter. Any nonzero dropped-frame count must be surfaced to diagnostics and must not be silently ignored by downstream signal processing.

## Sample units and quality

`mdp_sensor_sample.value` is an integer with a base-10 exponent. The represented value is:

`actual_value = value × 10^decimal_exponent`

For example, `365` with exponent `-1` represents 36.5 °C. This avoids depending on floating-point serialization. The unit is an explicit enum.

A raw driver sample normally starts with `MDP_QUALITY_UNKNOWN`. Signal-processing modules must calculate signal quality before treating a derived physiological measurement as valid. `MDP_QUALITY_SIMULATED` is reserved for synthetic test data and must never be presented as a patient's measured value.

## Driver contract

- Driver context is provided through `mdp_sensor_device.driver_data`.
- `init`, `read`, `self_test`, `start_stream` and `stop_stream` execute in thread context unless a driver-specific contract explicitly says otherwise.
- Driver callbacks must return negative errno values on failure.
- Drivers must not block indefinitely.
- Drivers must not publish clinical diagnoses or directly mutate patient records.
- The manager owns `state`, counters, sequence numbers and `io_lock`.
- Register statically allocated sensor descriptors before calling `mdp_sensor_initialize_all()`.
- A product profile declares what it expects; Device Tree and board integration determine what is physically present. A profile declaration is not proof of sensor detection.

## Zephyr Sensor API adapter

`mdp_zephyr_sensor_ops` adapts scalar channels exposed by Zephyr's standard sensor API. It uses `sensor_sample_fetch_chan()` followed by `sensor_channel_get()`. These operations block and therefore run in thread context. This adapter is not the high-rate ECG/PPG stream driver.

The v1.4.0 board adapter can register the following optional Zephyr Sensor API devices when a product overlay defines the documented node label and enables that node:

| Sensor | MDP channels | MDP path |
|---|---|---|
| MAX30101 | raw red, raw IR, raw green | Scalar reads; not validated SpO₂ |
| MAX30102 | raw red, raw IR | Scalar reads; not validated SpO₂ |
| BME280 | ambient temperature, pressure, relative humidity | Scalar reads |
| BMP390 | ambient temperature, pressure | Scalar reads |
| SHT4x | ambient temperature, relative humidity | Scalar reads |
| LIS2DH | acceleration X/Y/Z | Scalar reads |
| ADXL355 | acceleration X/Y/Z | Scalar reads |
| LSM6DSL | acceleration X/Y/Z, gyro X/Y/Z | Scalar reads |
| LPS22HH | ambient temperature, pressure | Scalar reads |
| BMI270 | acceleration X/Y/Z, gyro X/Y/Z | Scalar reads |
| TMP112 | ambient temperature | Scalar reads |
| MCP9808 | ambient temperature | Scalar reads |
| MAX30210 | ambient temperature | Scalar reads; high-accuracy temperature element, not clinical validation |
| MAX31865 + PT100/PT1000 probe | ambient temperature | Scalar reads through the RTD converter |
| ADT7420 | ambient temperature | Scalar reads; not a patient-contact probe |
| HTS221 | ambient temperature, relative humidity | Scalar reads |
| ICM42688 | acceleration X/Y/Z, gyro X/Y/Z | Scalar reads; FIFO streaming requires a separate provider |
| MPU6050 | acceleration X/Y/Z, gyro X/Y/Z | Scalar reads; validate bias and drift |
| BMG160 | gyro X/Y/Z | Scalar reads |
| DPS310 | ambient temperature, pressure | Scalar reads |
| SHT3XD | ambient temperature, relative humidity | Scalar reads |
| ADXL345 | acceleration X/Y/Z | Scalar reads |
| MAX31875 | ambient temperature | Scalar reads; not clinical validation |
| BME680 | ambient temperature, pressure, relative humidity | Scalar reads; gas resistance is not exposed by this adapter |

The board adapter uses compile-time Devicetree labels such as `max30101_sensor`, `bme280_sensor`, `adt7420_sensor`, `icm42688_sensor`, `adxl355_sensor` and `lsm6dsl_sensor`. If a node is absent or disabled, it is not registered. The MDP source does not choose an I²C/SPI controller, address, pinctrl, interrupt pin, reset line or power rail. Use the exact board schematic and sensor breakout documentation to author the product overlay.

The Zephyr Sensor API reports `SENSOR_CHAN_PRESS` in kPa; the adapter multiplies by 1000 before exposing the MDP `MDP_UNIT_PASCAL` sample. MDP sample values use the exponent convention described above. Other mapped channels preserve the Zephyr fixed-point representation.

For the MAX30101/MAX30102 research acquisition path, the scalar adapter is only for basic driver communication and slow reads. For a sustained 100 Hz PPG pipeline, evaluate FIFO depth, timing, interrupt handling, timestamps and sample loss, then implement a stream provider using the FIFO/interrupt path. No SpO₂ accuracy is implied by driver registration or optical channel availability.

## Current v1.4.0 limitations

- Sensor descriptors are optional and compile-time selected by Devicetree labels; the registrations are not a runtime auto-detection bus scanner.
- No GPIO, I²C, SPI or ADC pin map is selected because the actual prototype wiring and board revision are not frozen.
- The MAX30101/MAX30102, environment, temperature and IMU adapters use scalar fetch/get; high-rate FIFO/trigger/DMA streaming is not implemented by these adapters.
- AD8232 analog ECG, PT100/PT1000 RTDs, MLX90614 object temperature, audio/microphone capture and other product-specific front ends still need their own acquisition providers.
- No sensor in this repository is claimed to be calibrated or clinically validated.
- The stream queue API exists, but per-sensor streaming providers and full DSP consumers remain outstanding.
- No alarms, clinical scoring or medical-record integration are validated by this sensor layer.

## Profile streaming requirements

A product sensor requirement can declare `requires_streaming=true`. Such a sensor is not considered complete unless its registered driver provides both `start_stream` and `stop_stream` callbacks. This prevents a scalar-only adapter from being treated as sufficient for a product requiring continuous ECG/PPG acquisition.
