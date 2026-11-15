#ifndef TEST_ZEPHYR_DRIVERS_SENSOR_H_
#define TEST_ZEPHYR_DRIVERS_SENSOR_H_
#include <stdint.h>
#include <zephyr/device.h>

enum sensor_channel {
    SENSOR_CHAN_RED = 1,
    SENSOR_CHAN_IR,
    SENSOR_CHAN_GREEN,
    SENSOR_CHAN_AMBIENT_TEMP,
    SENSOR_CHAN_PRESS,
    SENSOR_CHAN_HUMIDITY,
    SENSOR_CHAN_ACCEL_X,
    SENSOR_CHAN_ACCEL_Y,
    SENSOR_CHAN_ACCEL_Z,
    SENSOR_CHAN_GYRO_X,
    SENSOR_CHAN_GYRO_Y,
    SENSOR_CHAN_GYRO_Z
};
struct sensor_value { int32_t val1; int32_t val2; };
extern int test_sensor_fetch_result;
extern int test_sensor_get_result;
extern struct sensor_value test_sensor_value;
static inline int sensor_sample_fetch_chan(const struct device *dev, enum sensor_channel chan)
{ (void)dev; (void)chan; return test_sensor_fetch_result; }
static inline int sensor_channel_get(const struct device *dev, enum sensor_channel chan,
                                     struct sensor_value *value)
{ (void)dev; (void)chan; if (test_sensor_get_result == 0) *value = test_sensor_value; return test_sensor_get_result; }
#endif
