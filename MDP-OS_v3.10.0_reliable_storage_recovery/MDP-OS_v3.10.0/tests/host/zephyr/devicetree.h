#ifndef TEST_ZEPHYR_DEVICETREE_H_
#define TEST_ZEPHYR_DEVICETREE_H_
#define DT_HAS_CHOSEN(prop) 1
#define DT_CHOSEN(prop) chosen_##prop
#define DT_NODELABEL(label) node_##label
#define DT_ALIAS(alias) node_alias_##alias
#define DT_BUS(node_id) node_bus_##node_id
#define DT_REG_ADDR(node_id) 0x57
#define DEVICE_DT_NAME(node_id) "i2c0"
#define DT_NODE_EXISTS(node_id) DT_NODE_EXISTS_EXPAND(node_id)
#define DT_NODE_EXISTS_EXPAND(node_id) DT_NODE_EXISTS_TOKEN(node_id)
#define DT_NODE_EXISTS_TOKEN(node_id) DT_NODE_EXISTS_##node_id
#define DT_NODE_EXISTS_node_alias_mdp_i2c0 1
#define DT_NODE_EXISTS_node_alias_mdp_i2c1 1
#define DT_NODE_EXISTS_node_gpio0 1
#define DT_NODE_EXISTS_node_gpio1 1
#define DT_NODE_EXISTS_node_max30102_sensor 1
#define DT_NODE_EXISTS_node_max30101_sensor 0
#define DT_NODE_EXISTS_node_bme280_sensor 0
#define DT_NODE_EXISTS_node_bmp390_sensor 0
#define DT_NODE_EXISTS_node_sht4x_sensor 0
#define DT_NODE_EXISTS_node_lis2dh_sensor 0
#define DT_NODE_EXISTS_node_adxl355_sensor 0
#define DT_NODE_EXISTS_node_lsm6dsl_sensor 0
#define DT_NODE_EXISTS_node_lps22hh_sensor 0
#define DT_NODE_EXISTS_node_bmi270_sensor 0
#define DT_NODE_EXISTS_node_tmp112_sensor 0
#define DT_NODE_EXISTS_node_mcp9808_sensor 0
#define DT_NODE_EXISTS_node_max30210_sensor 0
#define DT_NODE_EXISTS_node_max31865_sensor 0
#define DT_NODE_EXISTS_node_adt7420_sensor 0
#define DT_NODE_EXISTS_node_hts221_sensor 0
#define DT_NODE_EXISTS_node_icm42688_sensor 0
#define DT_NODE_EXISTS_node_mpu6050_sensor 0
#define DT_NODE_EXISTS_node_bmg160_sensor 0
#define DT_NODE_EXISTS_node_dps310_sensor 0
#define DT_NODE_EXISTS_node_sht3xd_sensor 0
#define DT_NODE_EXISTS_node_adxl345_sensor 0
#define DT_NODE_EXISTS_node_max31875_sensor 0
#define DT_NODE_EXISTS_node_bme680_sensor 0
#define DT_NODE_HAS_STATUS(node_id, status) 1
#endif /* TEST_ZEPHYR_DEVICETREE_H_ */
