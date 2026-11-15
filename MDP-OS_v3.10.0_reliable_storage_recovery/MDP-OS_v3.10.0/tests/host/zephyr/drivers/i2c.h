#ifndef TEST_ZEPHYR_I2C_H_
#define TEST_ZEPHYR_I2C_H_
#include <stddef.h>
#include <stdint.h>
#include <zephyr/device.h>
int i2c_write_read(const struct device *dev, uint16_t addr,
                   const void *write_data, size_t write_len,
                   void *read_data, size_t read_len);
#endif
