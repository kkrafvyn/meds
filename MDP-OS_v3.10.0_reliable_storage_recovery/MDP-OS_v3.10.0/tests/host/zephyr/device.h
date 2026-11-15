#ifndef TEST_ZEPHYR_DEVICE_H_
#define TEST_ZEPHYR_DEVICE_H_
#include <stdbool.h>
struct device { bool ready; };
extern struct device test_dt_device;
extern struct device test_dt_device_i2c1;
#define DEVICE_DT_GET(node_id) DEVICE_DT_GET_EXPAND(node_id)
#define DEVICE_DT_GET_EXPAND(node_id) DEVICE_DT_GET_##node_id
#define DEVICE_DT_GET_chosen_zephyr_console (&test_dt_device)
#define DEVICE_DT_GET_node_gpio0 (&test_dt_device)
#define DEVICE_DT_GET_node_gpio1 (&test_dt_device)
#define DEVICE_DT_GET_node_alias_mdp_i2c0 (&test_dt_device)
#define DEVICE_DT_GET_node_alias_mdp_i2c1 (&test_dt_device_i2c1)
#define DEVICE_DT_GET_node_max30102_sensor (&test_dt_device)
static inline bool device_is_ready(const struct device *dev)
{ return dev != 0 && dev->ready; }
#endif
