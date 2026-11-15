#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include "mdp/mdp_sensor_discovery.h"

struct device test_dt_device = { .ready = true };
int i2c_write_read(const struct device *dev, uint16_t addr, const void *w,
                   size_t wl, void *r, size_t rl)
{ (void)dev; (void)addr; (void)w; (void)wl; (void)r; (void)rl; return -ENOTSUP; }
int mdp_sensor_get_status(enum mdp_sensor_id id, struct mdp_sensor_status *status)
{ (void)id; (void)status; return -ENODEV; }
int mdp_sensor_get_status_by_instance(const char *instance_id, struct mdp_sensor_status *status)
{ (void)instance_id; (void)status; return -ENODEV; }
static int probe_ok(void *ctx, uint32_t *identity)
{ *identity = *(uint32_t *)ctx; return 0; }
int main(void)
{
    uint32_t id = 0x1234U;
    struct mdp_sensor_probe probe = { .sensor_id=MDP_SENSOR_ID_ADXL355,
        .instance_id="imu-spi-0", .sensor_name="ADXL355", .bus_type=MDP_SENSOR_BUS_SPI,
        .bus_name="spi1", .expected_identity=0x1234U, .identity_mask=0xffffU,
        .probe=probe_ok, .context=&id };
    struct mdp_sensor_detection result;
    assert(mdp_sensor_discovery_init() == 0);
    assert(mdp_sensor_discovery_register_probe(&probe) == 0);
    assert(mdp_sensor_discovery_register_probe(&probe) == -EEXIST);
    assert(mdp_sensor_discovery_scan_registered() == 1);
    assert(mdp_sensor_discovery_count() == 1U);
    assert(mdp_sensor_discovery_get(0U, &result) == 0);
    assert(result.bus_type == MDP_SENSOR_BUS_SPI);
    assert(strcmp(result.instance_id, "imu-spi-0") == 0);
    assert(result.state == MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED);
    puts("MDP-OS bus-agnostic discovery adapter host test: PASS");
    return 0;
}
