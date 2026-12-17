
#include <stdio.h>
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include "mdp/mdp_sensor_discovery.h"
struct device test_dt_device={.ready=true};
int i2c_write_read(const struct device *d,uint16_t a,const void*w,size_t n,void*r,size_t m) {(void)d;(void)a;(void)w;(void)n;(void)m;*(uint8_t*)r=0x15;return 0;}
int mdp_sensor_get_status(enum mdp_sensor_id id,struct mdp_sensor_status*s){(void)id;(void)s;return -ENODEV;}
int mdp_sensor_get_status_by_instance(const char*i,struct mdp_sensor_status*s){(void)i;(void)s;return -ENODEV;}
int probe(void*c,uint32_t*i){(void)c;*i=0x1234;return 0;}
int main(void){
 struct mdp_sensor_i2c_probe a={.sensor_id=MDP_SENSOR_ID_MAX30102,.sensor_name="PPG",.bus_name="i2c0",.i2c_controller=&test_dt_device,.address=0x57,.identity_register=0xff,.expected_identity=0x15,.identity_mask=0xff};
 struct mdp_sensor_probe b={.sensor_id=MDP_SENSOR_ID_ADXL355,.instance_id="imu0",.sensor_name="IMU",.bus_type=MDP_SENSOR_BUS_SPI,.bus_name="spi0",.expected_identity=0x1234,.identity_mask=0xffff,.probe=probe};
 mdp_sensor_discovery_init(); mdp_sensor_discovery_register_i2c_probe(&a); mdp_sensor_discovery_register_probe(&b);
 mdp_sensor_discovery_scan_i2c();printf("after_i2c=%zu\n",mdp_sensor_discovery_count());
 mdp_sensor_discovery_scan_registered();printf("after_generic=%zu expected_combined=2\n",mdp_sensor_discovery_count());
 mdp_sensor_discovery_init(); mdp_sensor_discovery_register_i2c_probe(&a);
 mdp_sensor_discovery_scan_i2c(); mdp_sensor_discovery_scan_registered();
 printf("i2c_only_after_both_scans=%zu expected=1 (inventory calls both)\n",mdp_sensor_discovery_count());
 return 0;
}
