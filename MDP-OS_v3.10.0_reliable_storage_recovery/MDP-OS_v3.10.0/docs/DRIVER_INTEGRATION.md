# Adding a sensor driver

## 1. Select the right acquisition model

- Use the Zephyr Sensor API adapter for supported low-rate scalar sensors.
- Use a custom `mdp_sensor_ops` driver for analog front-ends, unusual protocols or specialized control.
- Use the MDP waveform stream API for high-rate ECG, PPG, audio and motion acquisition that requires FIFO, interrupt, timer or DMA handling.

## 2. Implement the driver callbacks

A driver supplies a static `mdp_sensor_device` descriptor and an `mdp_sensor_ops` table. Its `driver_data` points to an immutable configuration structure plus mutable private state owned by that driver.

Illustrative pattern (not a complete hardware driver):

```c
static int example_init(struct mdp_sensor_device *sensor)
{
    struct example_context *ctx = sensor->driver_data;
    /* Check bus readiness, configure the part and verify its identity. */
    return ctx == NULL ? -EINVAL : 0;
}

static int example_read(struct mdp_sensor_device *sensor,
                        enum mdp_sensor_channel channel,
                        struct mdp_sensor_sample *sample)
{
    struct example_context *ctx = sensor->driver_data;
    /* Read a raw value; do not label it clinically valid here. */
    sample->unit = MDP_UNIT_COUNT;
    sample->value = ctx->last_raw;
    sample->decimal_exponent = 0;
    sample->quality = MDP_QUALITY_UNKNOWN;
    return 0;
}

static const struct mdp_sensor_ops example_ops = {
    .init = example_init,
    .read = example_read,
    .self_test = NULL,
    .start_stream = NULL,
    .stop_stream = NULL,
};
```

The example omits the sensor's actual bus operations, datasheet limits, fault checks, locking and timing. It is only an interface illustration.

## 3. Register before initialization

The board's sensor registration function should create the static descriptor and call `mdp_sensor_register(&descriptor)` before `mdp_sensor_initialize_all()`.

## 4. Device Tree and Kconfig

Use Device Tree to describe the physical bus, address, interrupts, power rails and pin routing. Use Kconfig to select drivers and MDP product features. Do not put board-specific GPIO numbers in a product profile. Freeze the exact board/module revision and wiring before committing a product overlay.

## 5. Verification

For every driver, provide tests for identity detection, bus errors, disconnect/reconnect behavior, invalid values, sample timing, buffer overflow, self-test response and low-power behavior. For high-rate providers, measure missed samples and stream queue drops under simultaneous display, storage and communications load.

## Optional sensor adapters in v1.4.0

The following Devicetree node labels enable the common MDP scalar adapter when the matching Zephyr driver is selected by the target:

| MDP ID | Expected node label | Sensor family |
|---|---|---|
| `MDP_SENSOR_ID_MAX30101` | `max30101_sensor` | MAX30101 red/IR/green optical channels |
| `MDP_SENSOR_ID_MAX30102` | `max30102_sensor` | MAX30102 red/IR optical channels |
| `MDP_SENSOR_ID_BME280` | `bme280_sensor` | Temperature, pressure, humidity |
| `MDP_SENSOR_ID_BMP390` | `bmp390_sensor` | Temperature, pressure |
| `MDP_SENSOR_ID_SHT4X` | `sht4x_sensor` | Temperature, humidity |
| `MDP_SENSOR_ID_LIS2DH` | `lis2dh_sensor` | 3-axis acceleration |
| `MDP_SENSOR_ID_ADXL355` | `adxl355_sensor` | 3-axis low-noise acceleration |
| `MDP_SENSOR_ID_LSM6DSL` | `lsm6dsl_sensor` | 3-axis acceleration and gyro |
| `MDP_SENSOR_ID_LPS22HH` | `lps22hh_sensor` | Temperature, pressure |
| `MDP_SENSOR_ID_BMI270` | `bmi270_sensor` | 3-axis acceleration and gyro |
| `MDP_SENSOR_ID_TMP112` | `tmp112_sensor` | Temperature |
| `MDP_SENSOR_ID_MCP9808` | `mcp9808_sensor` | Temperature |
| `MDP_SENSOR_ID_MAX30210` | `max30210_sensor` | High-accuracy temperature sensing |
| `MDP_SENSOR_ID_PT100_RTD` | `max31865_sensor` | MAX31865 RTD converter with PT100/PT1000 probe |
| `MDP_SENSOR_ID_ADT7420` | `adt7420_sensor` | Ambient temperature |
| `MDP_SENSOR_ID_HTS221` | `hts221_sensor` | Temperature and humidity |
| `MDP_SENSOR_ID_ICM42688` | `icm42688_sensor` | 6-axis accelerometer/gyroscope |
| `MDP_SENSOR_ID_MPU6050` | `mpu6050_sensor` | 6-axis accelerometer/gyroscope |
| `MDP_SENSOR_ID_BMG160` | `bmg160_sensor` | 3-axis gyroscope |
| `MDP_SENSOR_ID_DPS310` | `dps310_sensor` | Pressure and temperature |
| `MDP_SENSOR_ID_SHT3XD` | `sht3xd_sensor` | Temperature and humidity |
| `MDP_SENSOR_ID_ADXL345` | `adxl345_sensor` | 3-axis accelerometer |
| `MDP_SENSOR_ID_MAX31875` | `max31875_sensor` | Temperature |
| `MDP_SENSOR_ID_BME680` | `bme680_sensor` | Temperature, pressure and humidity; gas resistance omitted |

A node label is an MDP integration convention, not a hard-coded bus or GPIO mapping. For example, an overlay can label an existing upstream node as `bme280_sensor`; the actual I²C controller, address, pinctrl, interrupt and supply must match the physical board. Do not copy a node fragment across boards without checking the schematic and upstream binding.

Example structure only (the `&i2cX` controller must be replaced with the real controller label and its pins must be configured in the same board overlay):

```dts
/* Illustrative fragment; not a complete board overlay. */
&i2cX {
    status = "okay";

    bme280_sensor: bme280@76 {
        compatible = "bosch,bme280";
        reg = <0x76>;
        status = "okay";
    };
};
```

The example above uses a common BME280 address selection only; the actual breakout may strap the alternate address and may use another I²C controller. For MAX30101 use its upstream `maxim,max30101` binding; MAX30102 uses `maxim,max30102`. See the upstream Zephyr bindings for every other sensor before writing its node.

## MAX30102 starting point on Zephyr 4.5

Zephyr 4.5.0 includes the `maxim,max30102` Device Tree binding and uses the shared MAX30101/MAX30102 driver source. The binding requires `acq-mode`, with `spo2` as one supported option. A node fragment (to be placed beneath the actual I²C controller after its pins and bus configuration are verified) can look like this:

```dts
mdp_max30102: max30102@57 {
    compatible = "maxim,max30102";
    reg = <0x57>;
    acq-mode = "spo2";
    smp-sr = <100>;
    status = "okay";
};
```

The board layer can then use `DEVICE_DT_GET(DT_NODELABEL(mdp_max30102))` and the MDP Zephyr Sensor API adapter with `SENSOR_CHAN_RED` / `SENSOR_CHAN_IR` mapped to the MDP raw-red/raw-IR channels. The `i2c0`/`i2c1` choice, SCL/SDA GPIOs, pinctrl, interrupt GPIO, power rail, pull-ups and module voltage must come from the exact board schematic and selected breakout. This fragment is not a complete board overlay.

The upstream adapter is suitable for first communication and scalar-read smoke tests. P01 declares PPG as a streaming requirement; therefore a scalar-only adapter does not satisfy the P01 requirement. We must evaluate FIFO depth, interrupt behavior, timestamps, sustained 100 Hz acquisition and drop rates, then implement or adapt a streaming provider before treating the PPG path as integrated.
