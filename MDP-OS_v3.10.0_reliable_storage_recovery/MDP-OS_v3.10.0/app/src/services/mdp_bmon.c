#include "mdp/mdp_power.h"
#include "mdp/mdp_product_runtime.h"
#include <errno.h>
#include <string.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#if DT_NODE_HAS_STATUS(DT_NODELABEL(ina219_bmon), okay)
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
static const struct device *const monitor =
    DEVICE_DT_GET(DT_NODELABEL(ina219_bmon));
int mdp_bmon_poll(void) {
  struct sensor_value volts, amps;
  int rc = device_is_ready(monitor) ? sensor_sample_fetch(monitor) : -ENODEV;
  if (!rc)
    rc = sensor_channel_get(monitor, SENSOR_CHAN_VOLTAGE, &volts);
  if (!rc)
    rc = sensor_channel_get(monitor, SENSOR_CHAN_CURRENT, &amps);
  uint64_t now = (uint64_t)k_uptime_get();
  if (rc) {
    (void)mdp_power_set_input_telemetry(false, 0, 0, now);
    (void)mdp_product_remove_capability("bmon-voltage");
    (void)mdp_product_remove_capability("bmon-current");
    return rc;
  }
  int64_t mv = sensor_value_to_milli(&volts), ma = sensor_value_to_milli(&amps);
  if (mv < 0 || mv > 16000 || ma < INT32_MIN || ma > INT32_MAX) {
    (void)mdp_power_set_input_telemetry(false, 0, 0, now);
    (void)mdp_product_remove_capability("bmon-voltage");
    (void)mdp_product_remove_capability("bmon-current");
    return -ERANGE;
  }
  rc = mdp_power_set_input_telemetry(true, (int32_t)mv, (int32_t)ma, now);
  if (rc)
    return rc;
  struct mdp_module_capability c = {.instance = "bmon-voltage",
                                    .role = "input_voltage",
                                    .unit = "mV",
                                    .driver_id = "ti-ina219-nominal",
                                    .channels = 1,
                                    .rate_hz = 1,
                                    .recognized = true,
                                    .driver_ready = true,
                                    .calibration_valid = false};
  /* Exact fixed-board binding only. INA219 has no unique model ID; this is not
   * a discovery proof, battery SoC, pack presence or traceable calibration. */
  (void)mdp_product_publish_capability(&c);
  strcpy(c.instance, "bmon-current");
  strcpy(c.role, "input_current");
  strcpy(c.unit, "mA");
  (void)mdp_product_publish_capability(&c);
  return 0;
}
#else
int mdp_bmon_poll(void) { return -ENOTSUP; }
#endif
