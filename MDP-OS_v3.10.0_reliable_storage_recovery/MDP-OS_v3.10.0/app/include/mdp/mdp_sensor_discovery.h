#ifndef MDP_SENSOR_DISCOVERY_H_
#define MDP_SENSOR_DISCOVERY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>

#include "mdp/mdp_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_SENSOR_MAX_PROBES
#define CONFIG_MDP_SENSOR_MAX_PROBES 32U
#endif

/* A read-only identity probe. Only board-approved address/register tuples are used. */
struct mdp_sensor_i2c_probe {
    enum mdp_sensor_id sensor_id;
    const char *sensor_name;
    const struct device *i2c_controller;
    const char *bus_name;
    uint8_t address;
    uint8_t identity_register;
    uint8_t expected_identity;
    uint8_t identity_mask;
};

enum mdp_sensor_bus_type {
    MDP_SENSOR_BUS_I2C = 0,
    MDP_SENSOR_BUS_SPI,
    MDP_SENSOR_BUS_I3C,
    MDP_SENSOR_BUS_UART,
    MDP_SENSOR_BUS_ADC,
    MDP_SENSOR_BUS_ONEWIRE,
    MDP_SENSOR_BUS_CUSTOM
};

/* Bus-specific, read-only identity transaction supplied by a board/driver.
 * This keeps discovery portable without unsafe generic bus scans. Return 0
 * only when the identity transaction completed; return -ENOTSUP when the
 * device has no safe identity mechanism. */
typedef int (*mdp_sensor_identity_probe_t)(void *context, uint32_t *identity);

struct mdp_sensor_probe {
    enum mdp_sensor_id sensor_id;
    const char *instance_id; /* stable physical instance, e.g. "ecg-front-end-0" */
    const char *sensor_name;
    enum mdp_sensor_bus_type bus_type;
    const char *bus_name;
    uint32_t expected_identity;
    uint32_t identity_mask;
    mdp_sensor_identity_probe_t probe;
    void *context;
};

enum mdp_sensor_detect_state {
    MDP_SENSOR_DETECT_UNKNOWN = 0,
    MDP_SENSOR_DETECT_PRESENT_READY,
    MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT,
    MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED,
    MDP_SENSOR_DETECT_NOT_RESPONDING,
    MDP_SENSOR_DETECT_IDENTITY_MISMATCH,
    MDP_SENSOR_DETECT_BUS_UNAVAILABLE,
    MDP_SENSOR_DETECT_DUPLICATE_PROBE
};

struct mdp_sensor_detection {
    enum mdp_sensor_id sensor_id;
    enum mdp_sensor_detect_state state;
    const char *sensor_name;
    const char *bus_name;
    uint8_t address;
    uint8_t identity_value;
    enum mdp_sensor_bus_type bus_type;
    char instance_id[32];
    uint32_t identity_value_full;
    int error_code;
    bool driver_configured;
};

int mdp_sensor_discovery_init(void);
int mdp_sensor_discovery_register_i2c_probe(
    const struct mdp_sensor_i2c_probe *probe);
int mdp_sensor_discovery_scan_i2c(void);
int mdp_sensor_discovery_register_probe(const struct mdp_sensor_probe *probe);
int mdp_sensor_discovery_scan_registered(void);
size_t mdp_sensor_discovery_count(void);
int mdp_sensor_discovery_get(size_t index,
                             struct mdp_sensor_detection *detection);
const char *mdp_sensor_detect_state_name(enum mdp_sensor_detect_state state);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SENSOR_DISCOVERY_H_ */
