#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "mdp/mdp_board.h"
#include "mdp/mdp_sensor.h"
#include "mdp/mdp_sensor_discovery.h"
#include "mdp/mdp_zephyr_sensor.h"

LOG_MODULE_REGISTER(mdp_board_sensors, LOG_LEVEL_INF);

/*
 * Optional product sensors are discovered only when the board/product overlay
 * declares the documented node label and enables that node. The MDP layer
 * never invents an I2C address, SPI bus, GPIO, IRQ or sensor power rail.
 * These are polling adapters using Zephyr's common Sensor API. They do not
 * claim high-rate ECG/PPG streaming or clinical measurement validity.
 */

const struct mdp_zephyr_sensor_channel_map max30102_map[] = {
    { MDP_SENSOR_CHAN_RAW_RED, SENSOR_CHAN_RED, MDP_UNIT_COUNT, 1 },
    { MDP_SENSOR_CHAN_RAW_IR, SENSOR_CHAN_IR, MDP_UNIT_COUNT, 1 }
};

const struct mdp_zephyr_sensor_channel_map max30101_map[] = {
    { MDP_SENSOR_CHAN_RAW_RED, SENSOR_CHAN_RED, MDP_UNIT_COUNT, 1 },
    { MDP_SENSOR_CHAN_RAW_IR, SENSOR_CHAN_IR, MDP_UNIT_COUNT, 1 },
    { MDP_SENSOR_CHAN_RAW_GREEN, SENSOR_CHAN_GREEN, MDP_UNIT_COUNT, 1 }
};

const struct mdp_zephyr_sensor_channel_map bme280_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_PRESSURE_AMBIENT, SENSOR_CHAN_PRESS, MDP_UNIT_PASCAL, 1000 },
    { MDP_SENSOR_CHAN_HUMIDITY_RELATIVE, SENSOR_CHAN_HUMIDITY, MDP_UNIT_PERCENT, 1 }
};

const struct mdp_zephyr_sensor_channel_map bmp390_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_PRESSURE_AMBIENT, SENSOR_CHAN_PRESS, MDP_UNIT_PASCAL, 1000 }
};

const struct mdp_zephyr_sensor_channel_map sht4x_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_HUMIDITY_RELATIVE, SENSOR_CHAN_HUMIDITY, MDP_UNIT_PERCENT, 1 }
};

const struct mdp_zephyr_sensor_channel_map lis2dh_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 }
};

const struct mdp_zephyr_sensor_channel_map adxl355_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 }
};

const struct mdp_zephyr_sensor_channel_map lsm6dsl_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_GYRO_X, SENSOR_CHAN_GYRO_X, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Y, SENSOR_CHAN_GYRO_Y, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Z, SENSOR_CHAN_GYRO_Z, MDP_UNIT_RAD_PER_S, 1 }
};

const struct mdp_zephyr_sensor_channel_map lps22hh_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_PRESSURE_AMBIENT, SENSOR_CHAN_PRESS, MDP_UNIT_PASCAL, 1000 }
};

const struct mdp_zephyr_sensor_channel_map bmi270_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_GYRO_X, SENSOR_CHAN_GYRO_X, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Y, SENSOR_CHAN_GYRO_Y, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Z, SENSOR_CHAN_GYRO_Z, MDP_UNIT_RAD_PER_S, 1 }
};

const struct mdp_zephyr_sensor_channel_map tmp112_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map mcp9808_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map max30210_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map max31865_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map adt7420_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map hts221_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_HUMIDITY_RELATIVE, SENSOR_CHAN_HUMIDITY, MDP_UNIT_PERCENT, 1 }
};

const struct mdp_zephyr_sensor_channel_map icm42688_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_GYRO_X, SENSOR_CHAN_GYRO_X, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Y, SENSOR_CHAN_GYRO_Y, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Z, SENSOR_CHAN_GYRO_Z, MDP_UNIT_RAD_PER_S, 1 }
};

const struct mdp_zephyr_sensor_channel_map mpu6050_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_GYRO_X, SENSOR_CHAN_GYRO_X, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Y, SENSOR_CHAN_GYRO_Y, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Z, SENSOR_CHAN_GYRO_Z, MDP_UNIT_RAD_PER_S, 1 }
};

const struct mdp_zephyr_sensor_channel_map bmg160_map[] = {
    { MDP_SENSOR_CHAN_GYRO_X, SENSOR_CHAN_GYRO_X, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Y, SENSOR_CHAN_GYRO_Y, MDP_UNIT_RAD_PER_S, 1 },
    { MDP_SENSOR_CHAN_GYRO_Z, SENSOR_CHAN_GYRO_Z, MDP_UNIT_RAD_PER_S, 1 }
};

const struct mdp_zephyr_sensor_channel_map dps310_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_PRESSURE_AMBIENT, SENSOR_CHAN_PRESS, MDP_UNIT_PASCAL, 1000 }
};

const struct mdp_zephyr_sensor_channel_map sht3xd_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_HUMIDITY_RELATIVE, SENSOR_CHAN_HUMIDITY, MDP_UNIT_PERCENT, 1 }
};

const struct mdp_zephyr_sensor_channel_map adxl345_map[] = {
    { MDP_SENSOR_CHAN_ACCEL_X, SENSOR_CHAN_ACCEL_X, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Y, SENSOR_CHAN_ACCEL_Y, MDP_UNIT_M_PER_S2, 1 },
    { MDP_SENSOR_CHAN_ACCEL_Z, SENSOR_CHAN_ACCEL_Z, MDP_UNIT_M_PER_S2, 1 }
};

const struct mdp_zephyr_sensor_channel_map max31875_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 }
};

const struct mdp_zephyr_sensor_channel_map bme680_map[] = {
    { MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT, SENSOR_CHAN_AMBIENT_TEMP, MDP_UNIT_CELSIUS, 1 },
    { MDP_SENSOR_CHAN_PRESSURE_AMBIENT, SENSOR_CHAN_PRESS, MDP_UNIT_PASCAL, 1000 },
    { MDP_SENSOR_CHAN_HUMIDITY_RELATIVE, SENSOR_CHAN_HUMIDITY, MDP_UNIT_PERCENT, 1 }
};

#define CHANNEL_BIT(ch) MDP_SENSOR_CHANNEL_BIT(ch)
#define DEFINE_SENSOR(node_label, symbol, sensor_id, display_name, map_array, mask) \
    static const struct mdp_zephyr_sensor_context symbol##_context = { \
        .zephyr_device = DEVICE_DT_GET(DT_NODELABEL(node_label)), \
        .channel_map = map_array, \
        .channel_map_count = sizeof(map_array) / sizeof((map_array)[0]) \
    }; \
    static struct mdp_sensor_device symbol##_device = { \
        .id = sensor_id, .instance_id = DEVICE_DT_NAME(DT_NODELABEL(node_label)), \
        .name = display_name, \
        .bus_name = DEVICE_DT_NAME(DT_BUS(DT_NODELABEL(node_label))), \
        .bus_address = DT_REG_ADDR(DT_NODELABEL(node_label)), \
        .channel_mask = mask, .required_by_profile = false, \
        .ops = &mdp_zephyr_sensor_ops, \
        .driver_data = (void *)&symbol##_context \
    }

#if DT_NODE_EXISTS(DT_NODELABEL(max30102_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(max30102_sensor), okay)
DEFINE_SENSOR(max30102_sensor, max30102, MDP_SENSOR_ID_MAX30102,
              "MAX30102 red/IR optical sensor", max30102_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED) | CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_IR));
#define MDP_HAVE_MAX30102 1
#else
#define MDP_HAVE_MAX30102 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(max30101_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(max30101_sensor), okay)
DEFINE_SENSOR(max30101_sensor, max30101, MDP_SENSOR_ID_MAX30101,
              "MAX30101 red/IR/green optical sensor", max30101_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED) | CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_IR) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_GREEN));
#define MDP_HAVE_MAX30101 1
#else
#define MDP_HAVE_MAX30101 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(bme280_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(bme280_sensor), okay)
DEFINE_SENSOR(bme280_sensor, bme280, MDP_SENSOR_ID_BME280,
              "BME280 temperature/pressure/humidity", bme280_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_PRESSURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_HUMIDITY_RELATIVE));
#define MDP_HAVE_BME280 1
#else
#define MDP_HAVE_BME280 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(bmp390_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(bmp390_sensor), okay)
DEFINE_SENSOR(bmp390_sensor, bmp390, MDP_SENSOR_ID_BMP390,
              "BMP390 ambient pressure/temperature", bmp390_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_PRESSURE_AMBIENT));
#define MDP_HAVE_BMP390 1
#else
#define MDP_HAVE_BMP390 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(sht4x_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(sht4x_sensor), okay)
DEFINE_SENSOR(sht4x_sensor, sht4x, MDP_SENSOR_ID_SHT4X,
              "SHT4X temperature/humidity", sht4x_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_HUMIDITY_RELATIVE));
#define MDP_HAVE_SHT4X 1
#else
#define MDP_HAVE_SHT4X 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(lis2dh_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(lis2dh_sensor), okay)
DEFINE_SENSOR(lis2dh_sensor, lis2dh, MDP_SENSOR_ID_LIS2DH,
              "LIS2DH 3-axis accelerometer", lis2dh_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z));
#define MDP_HAVE_LIS2DH 1
#else
#define MDP_HAVE_LIS2DH 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(adxl355_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(adxl355_sensor), okay)
DEFINE_SENSOR(adxl355_sensor, adxl355, MDP_SENSOR_ID_ADXL355,
              "ADXL355 low-noise 3-axis accelerometer", adxl355_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z));
#define MDP_HAVE_ADXL355 1
#else
#define MDP_HAVE_ADXL355 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(lsm6dsl_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(lsm6dsl_sensor), okay)
DEFINE_SENSOR(lsm6dsl_sensor, lsm6dsl, MDP_SENSOR_ID_LSM6DSL,
              "LSM6DSL 6-axis IMU", lsm6dsl_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_X) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Y) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Z));
#define MDP_HAVE_LSM6DSL 1
#else
#define MDP_HAVE_LSM6DSL 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(lps22hh_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(lps22hh_sensor), okay)
DEFINE_SENSOR(lps22hh_sensor, lps22hh, MDP_SENSOR_ID_LPS22HH,
              "LPS22HH pressure/temperature", lps22hh_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_PRESSURE_AMBIENT));
#define MDP_HAVE_LPS22HH 1
#else
#define MDP_HAVE_LPS22HH 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(bmi270_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(bmi270_sensor), okay)
DEFINE_SENSOR(bmi270_sensor, bmi270, MDP_SENSOR_ID_BMI270,
              "BMI270 6-axis IMU", bmi270_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_X) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Y) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Z));
#define MDP_HAVE_BMI270 1
#else
#define MDP_HAVE_BMI270 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(tmp112_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(tmp112_sensor), okay)
DEFINE_SENSOR(tmp112_sensor, tmp112, MDP_SENSOR_ID_TMP112,
              "TMP112 temperature sensor", tmp112_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_TMP112 1
#else
#define MDP_HAVE_TMP112 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(max30210_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(max30210_sensor), okay)
DEFINE_SENSOR(max30210_sensor, max30210, MDP_SENSOR_ID_MAX30210,
              "MAX30210 high-accuracy temperature sensor", max30210_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_MAX30210 1
#else
#define MDP_HAVE_MAX30210 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(max31865_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(max31865_sensor), okay)
DEFINE_SENSOR(max31865_sensor, max31865, MDP_SENSOR_ID_PT100_RTD,
              "MAX31865 PT100/PT1000 RTD interface", max31865_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_MAX31865 1
#else
#define MDP_HAVE_MAX31865 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(mcp9808_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(mcp9808_sensor), okay)
DEFINE_SENSOR(mcp9808_sensor, mcp9808, MDP_SENSOR_ID_MCP9808,
              "MCP9808 temperature sensor", mcp9808_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_MCP9808 1
#else
#define MDP_HAVE_MCP9808 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(adt7420_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(adt7420_sensor), okay)
DEFINE_SENSOR(adt7420_sensor, adt7420, MDP_SENSOR_ID_ADT7420,
              "ADT7420 high-accuracy temperature sensor", adt7420_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_ADT7420 1
#else
#define MDP_HAVE_ADT7420 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(hts221_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(hts221_sensor), okay)
DEFINE_SENSOR(hts221_sensor, hts221, MDP_SENSOR_ID_HTS221,
              "HTS221 temperature/humidity sensor", hts221_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_HUMIDITY_RELATIVE));
#define MDP_HAVE_HTS221 1
#else
#define MDP_HAVE_HTS221 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(icm42688_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(icm42688_sensor), okay)
DEFINE_SENSOR(icm42688_sensor, icm42688, MDP_SENSOR_ID_ICM42688,
              "ICM42688 6-axis motion sensor", icm42688_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_X) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Y) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Z));
#define MDP_HAVE_ICM42688 1
#else
#define MDP_HAVE_ICM42688 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(mpu6050_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(mpu6050_sensor), okay)
DEFINE_SENSOR(mpu6050_sensor, mpu6050, MDP_SENSOR_ID_MPU6050,
              "MPU6050 6-axis motion sensor", mpu6050_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_X) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Y) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Z));
#define MDP_HAVE_MPU6050 1
#else
#define MDP_HAVE_MPU6050 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(bmg160_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(bmg160_sensor), okay)
DEFINE_SENSOR(bmg160_sensor, bmg160, MDP_SENSOR_ID_BMG160,
              "BMG160 3-axis gyroscope", bmg160_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_GYRO_Z));
#define MDP_HAVE_BMG160 1
#else
#define MDP_HAVE_BMG160 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(dps310_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(dps310_sensor), okay)
DEFINE_SENSOR(dps310_sensor, dps310, MDP_SENSOR_ID_DPS310,
              "DPS310 pressure/temperature sensor", dps310_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_PRESSURE_AMBIENT));
#define MDP_HAVE_DPS310 1
#else
#define MDP_HAVE_DPS310 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(sht3xd_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(sht3xd_sensor), okay)
DEFINE_SENSOR(sht3xd_sensor, sht3xd, MDP_SENSOR_ID_SHT3XD,
              "SHT3XD temperature/humidity sensor", sht3xd_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_HUMIDITY_RELATIVE));
#define MDP_HAVE_SHT3XD 1
#else
#define MDP_HAVE_SHT3XD 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(adxl345_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(adxl345_sensor), okay)
DEFINE_SENSOR(adxl345_sensor, adxl345, MDP_SENSOR_ID_ADXL345,
              "ADXL345 3-axis accelerometer", adxl345_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_X) | CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Y) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_ACCEL_Z));
#define MDP_HAVE_ADXL345 1
#else
#define MDP_HAVE_ADXL345 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(max31875_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(max31875_sensor), okay)
DEFINE_SENSOR(max31875_sensor, max31875, MDP_SENSOR_ID_MAX31875,
              "MAX31875 temperature sensor", max31875_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT));
#define MDP_HAVE_MAX31875 1
#else
#define MDP_HAVE_MAX31875 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(bme680_sensor)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(bme680_sensor), okay)
DEFINE_SENSOR(bme680_sensor, bme680, MDP_SENSOR_ID_BME680,
              "BME680 temperature/pressure/humidity sensor", bme680_map,
              CHANNEL_BIT(MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_PRESSURE_AMBIENT) |
              CHANNEL_BIT(MDP_SENSOR_CHAN_HUMIDITY_RELATIVE));
#define MDP_HAVE_BME680 1
#else
#define MDP_HAVE_BME680 0
#endif

static const char *default_measurement_role(enum mdp_sensor_id id)
{
    switch (id) {
    case MDP_SENSOR_ID_MAX30102:
    case MDP_SENSOR_ID_MAX30101: return "ppg";
    case MDP_SENSOR_ID_AD8232: return "ecg";
    case MDP_SENSOR_ID_MLX90614:
    case MDP_SENSOR_ID_TMP112:
    case MDP_SENSOR_ID_MCP9808:
    case MDP_SENSOR_ID_MAX30210:
    case MDP_SENSOR_ID_ADT7420:
    case MDP_SENSOR_ID_MAX31875:
    case MDP_SENSOR_ID_PT100_RTD: return "body_temperature";
    case MDP_SENSOR_ID_ADXL355:
    case MDP_SENSOR_ID_ADXL345:
    case MDP_SENSOR_ID_LIS2DH:
    case MDP_SENSOR_ID_LSM6DSL:
    case MDP_SENSOR_ID_BMI270:
    case MDP_SENSOR_ID_ICM42688:
    case MDP_SENSOR_ID_MPU6050: return "motion";
    case MDP_SENSOR_ID_GENERIC_AUDIO: return "auscultation_audio";
    default: return NULL;
    }
}

static int register_one(struct mdp_sensor_device *sensor)
{
    if (sensor->measurement_role == NULL)
        sensor->measurement_role = default_measurement_role(sensor->id);
    int rc = mdp_sensor_register(sensor);

    if (rc == 0) {
        LOG_INF("Registered %s", sensor->name);
    } else {
        LOG_ERR("Could not register %s: %d", sensor->name, rc);
    }
    return rc;
}

static int register_safe_i2c_identity_probes_for_bus(
    const struct device *bus, const char *bus_name)
{
    static const struct mdp_sensor_i2c_probe probes[] = {
        { MDP_SENSOR_ID_MAX30102, "MAX30102", NULL, NULL, 0x57, 0xFF, 0x15, 0xFF },
        { MDP_SENSOR_ID_BME280, "BME280", NULL, NULL, 0x76, 0xD0, 0x60, 0xFF },
        { MDP_SENSOR_ID_BME280, "BME280", NULL, NULL, 0x77, 0xD0, 0x60, 0xFF },
        { MDP_SENSOR_ID_LIS2DH, "LIS2DH", NULL, NULL, 0x18, 0x0F, 0x33, 0xFF },
        { MDP_SENSOR_ID_LIS2DH, "LIS2DH", NULL, NULL, 0x19, 0x0F, 0x33, 0xFF },
        { MDP_SENSOR_ID_LSM6DSL, "LSM6DSL", NULL, NULL, 0x6A, 0x0F, 0x6A, 0xFF },
        { MDP_SENSOR_ID_LSM6DSL, "LSM6DSL", NULL, NULL, 0x6B, 0x0F, 0x6A, 0xFF },
        { MDP_SENSOR_ID_ADXL345, "ADXL345", NULL, NULL, 0x1D, 0x00, 0xE5, 0xFF },
        { MDP_SENSOR_ID_ADXL345, "ADXL345", NULL, NULL, 0x53, 0x00, 0xE5, 0xFF },
        { MDP_SENSOR_ID_HTS221, "HTS221", NULL, NULL, 0x5F, 0x0F, 0xBC, 0xFF }
    };
    int first_error = 0;

    for (size_t i = 0U; i < ARRAY_SIZE(probes); ++i) {
        struct mdp_sensor_i2c_probe probe = probes[i];
        int rc;
        probe.i2c_controller = bus;
        probe.bus_name = bus_name;
        rc = mdp_sensor_discovery_register_i2c_probe(&probe);
        if (rc != 0 && rc != -EEXIST && first_error == 0) {
            first_error = rc;
        }
    }
    return first_error;
}

static int register_safe_i2c_identity_probes(void)
{
    int first_error = 0;
    int rc;

#if DT_NODE_EXISTS(DT_ALIAS(mdp_i2c0))
#if DT_NODE_HAS_STATUS(DT_ALIAS(mdp_i2c0), okay)
    rc = register_safe_i2c_identity_probes_for_bus(
        DEVICE_DT_GET(DT_ALIAS(mdp_i2c0)),
        DEVICE_DT_NAME(DT_ALIAS(mdp_i2c0)));
    if (rc != 0 && first_error == 0) first_error = rc;
#endif
#elif DT_NODE_EXISTS(DT_NODELABEL(i2c0)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(i2c0), okay)
    rc = register_safe_i2c_identity_probes_for_bus(
        DEVICE_DT_GET(DT_NODELABEL(i2c0)), "i2c0");
    if (rc != 0 && first_error == 0) first_error = rc;
#endif

#if DT_NODE_EXISTS(DT_ALIAS(mdp_i2c1)) && \
    DT_NODE_HAS_STATUS(DT_ALIAS(mdp_i2c1), okay)
    rc = register_safe_i2c_identity_probes_for_bus(
        DEVICE_DT_GET(DT_ALIAS(mdp_i2c1)),
        DEVICE_DT_NAME(DT_ALIAS(mdp_i2c1)));
    if (rc != 0 && first_error == 0) first_error = rc;
#endif

    return first_error;
}

int mdp_board_sensors_register(void)
{
    int first_error = 0;
    int rc;

    rc = register_safe_i2c_identity_probes();
    if (rc != 0) {
        LOG_WRN("Could not register all optional I2C identity probes: %d", rc);
        first_error = rc;
    }

#define REGISTER_SENSOR(sensor) do { \
    rc = register_one(&(sensor)); \
    if (rc != 0 && first_error == 0) { first_error = rc; } \
} while (0)

#if MDP_HAVE_MAX30102
    REGISTER_SENSOR(max30102_device);
#endif
#if MDP_HAVE_MAX30101
    REGISTER_SENSOR(max30101_device);
#endif
#if MDP_HAVE_BME280
    REGISTER_SENSOR(bme280_device);
#endif
#if MDP_HAVE_BMP390
    REGISTER_SENSOR(bmp390_device);
#endif
#if MDP_HAVE_SHT4X
    REGISTER_SENSOR(sht4x_device);
#endif
#if MDP_HAVE_LIS2DH
    REGISTER_SENSOR(lis2dh_device);
#endif
#if MDP_HAVE_ADXL355
    REGISTER_SENSOR(adxl355_device);
#endif
#if MDP_HAVE_LSM6DSL
    REGISTER_SENSOR(lsm6dsl_device);
#endif
#if MDP_HAVE_LPS22HH
    REGISTER_SENSOR(lps22hh_device);
#endif
#if MDP_HAVE_BMI270
    REGISTER_SENSOR(bmi270_device);
#endif
#if MDP_HAVE_TMP112
    REGISTER_SENSOR(tmp112_device);
#endif
#if MDP_HAVE_MCP9808
    REGISTER_SENSOR(mcp9808_device);
#endif
#if MDP_HAVE_MAX30210
    REGISTER_SENSOR(max30210_device);
#endif
#if MDP_HAVE_MAX31865
    REGISTER_SENSOR(max31865_device);
#endif
#if MDP_HAVE_ADT7420
    REGISTER_SENSOR(adt7420_device);
#endif
#if MDP_HAVE_HTS221
    REGISTER_SENSOR(hts221_device);
#endif
#if MDP_HAVE_ICM42688
    REGISTER_SENSOR(icm42688_device);
#endif
#if MDP_HAVE_MPU6050
    REGISTER_SENSOR(mpu6050_device);
#endif
#if MDP_HAVE_BMG160
    REGISTER_SENSOR(bmg160_device);
#endif
#if MDP_HAVE_DPS310
    REGISTER_SENSOR(dps310_device);
#endif
#if MDP_HAVE_SHT3XD
    REGISTER_SENSOR(sht3xd_device);
#endif
#if MDP_HAVE_ADXL345
    REGISTER_SENSOR(adxl345_device);
#endif
#if MDP_HAVE_MAX31875
    REGISTER_SENSOR(max31875_device);
#endif
#if MDP_HAVE_BME680
    REGISTER_SENSOR(bme680_device);
#endif

#undef REGISTER_SENSOR

    if (first_error == 0) {
        LOG_INF("Optional Zephyr sensor registration complete");
    }
    LOG_WRN("Sensor reads are raw driver values; no clinical algorithm or sensor calibration is implied");
    LOG_WRN("Generic fetch/get adapters do not provide high-rate ECG/PPG waveform streaming");
    return first_error;
}
