#include <errno.h>
#include <string.h>

#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_sensor_discovery.h"

LOG_MODULE_REGISTER(mdp_sensor_discovery, LOG_LEVEL_INF);

static struct mdp_sensor_i2c_probe probes[CONFIG_MDP_SENSOR_MAX_PROBES];
static struct mdp_sensor_detection results[CONFIG_MDP_SENSOR_MAX_PROBES];
static struct mdp_sensor_probe generic_probes[CONFIG_MDP_SENSOR_MAX_PROBES];
static size_t generic_probe_count;
static size_t probe_count;
static size_t result_count;
static bool result_is_generic[CONFIG_MDP_SENSOR_MAX_PROBES];

/* Caller holds discovery_lock; retain the other scan domain. */
static void remove_scan_results(bool generic)
{
    size_t keep = 0U;
    for (size_t i = 0U; i < result_count; ++i) {
        if (result_is_generic[i] != generic) {
            results[keep] = results[i];
            result_is_generic[keep++] = result_is_generic[i];
        }
    }
    result_count = keep;
}
static struct k_mutex discovery_lock;
static struct k_mutex scan_lock;
static bool discovery_initialized;

int mdp_sensor_discovery_init(void)
{
    k_mutex_init(&discovery_lock);
    k_mutex_init(&scan_lock);
    k_mutex_lock(&discovery_lock, K_FOREVER);
    memset(probes, 0, sizeof(probes));
    memset(results, 0, sizeof(results));
    probe_count = 0U;
    generic_probe_count = 0U;
    result_count = 0U;
    discovery_initialized = true;
    k_mutex_unlock(&discovery_lock);
    return 0;
}

int mdp_sensor_discovery_register_i2c_probe(
    const struct mdp_sensor_i2c_probe *probe)
{
    if (probe == NULL || probe->sensor_name == NULL ||
        probe->i2c_controller == NULL || probe->bus_name == NULL ||
        probe->sensor_id <= MDP_SENSOR_ID_NONE || probe->sensor_id >= MDP_SENSOR_ID_MAX ||
        probe->address < 0x08U || probe->address > 0x77U ||
        probe->identity_mask == 0U) {
        return -EINVAL;
    }
    if (!discovery_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&discovery_lock, K_FOREVER);
    if (probe_count + generic_probe_count >= CONFIG_MDP_SENSOR_MAX_PROBES) {
        k_mutex_unlock(&discovery_lock);
        return -ENOSPC;
    }
    for (size_t i = 0U; i < probe_count; ++i) {
        if (probes[i].i2c_controller == probe->i2c_controller &&
            probes[i].address == probe->address &&
            probes[i].identity_register == probe->identity_register &&
            probes[i].expected_identity == probe->expected_identity) {
            k_mutex_unlock(&discovery_lock);
            return -EEXIST;
        }
    }
    probes[probe_count++] = *probe;
    k_mutex_unlock(&discovery_lock);
    return 0;
}

static enum mdp_sensor_detect_state classify_probe_result(
    const struct mdp_sensor_i2c_probe *probe, uint8_t identity, int rc,
    bool *driver_configured, int *driver_error)
{
    struct mdp_sensor_status status;
    int status_rc;

    *driver_configured = false;
    *driver_error = 0;
    if (rc == -ENXIO) {
        return MDP_SENSOR_DETECT_NOT_RESPONDING;
    }
    if (rc != 0) {
        return MDP_SENSOR_DETECT_BUS_UNAVAILABLE;
    }
    if ((identity & probe->identity_mask) !=
        (probe->expected_identity & probe->identity_mask)) {
        *driver_error = -EBADMSG;
        return MDP_SENSOR_DETECT_IDENTITY_MISMATCH;
    }

    status_rc = mdp_sensor_get_status(probe->sensor_id, &status);
    if (status_rc == -ENODEV) {
        return MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED;
    }
    if (status_rc != 0) {
        *driver_error = status_rc;
        return MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT;
    }
    if (status.bus_name == NULL || strcmp(status.bus_name, probe->bus_name) != 0 ||
        status.bus_address != probe->address) {
        return MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED;
    }
    *driver_configured = true;
    if (status.state == MDP_SENSOR_STATE_READY) {
        return MDP_SENSOR_DETECT_PRESENT_READY;
    }
    *driver_error = status.last_error;
    return MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT;
}

int mdp_sensor_discovery_register_probe(const struct mdp_sensor_probe *probe)
{
    if (probe == NULL || probe->sensor_name == NULL || probe->instance_id == NULL ||
        probe->instance_id[0] == '\0' || strlen(probe->instance_id) >= 32U ||
        probe->bus_name == NULL || probe->probe == NULL ||
        probe->sensor_id <= MDP_SENSOR_ID_NONE || probe->sensor_id >= MDP_SENSOR_ID_MAX ||
        probe->bus_type < MDP_SENSOR_BUS_I2C || probe->bus_type > MDP_SENSOR_BUS_CUSTOM ||
        probe->identity_mask == 0U) {
        return -EINVAL;
    }
    if (!discovery_initialized) return -EACCES;
    k_mutex_lock(&discovery_lock, K_FOREVER);
    if (probe_count + generic_probe_count >= CONFIG_MDP_SENSOR_MAX_PROBES) {
        k_mutex_unlock(&discovery_lock);
        return -ENOSPC;
    }
    for (size_t i = 0U; i < generic_probe_count; ++i) {
        if (strcmp(generic_probes[i].instance_id, probe->instance_id) == 0) {
            k_mutex_unlock(&discovery_lock);
            return -EEXIST;
        }
    }
    generic_probes[generic_probe_count++] = *probe;
    k_mutex_unlock(&discovery_lock);
    return 0;
}

int mdp_sensor_discovery_scan_registered(void)
{
    if (!discovery_initialized) return -EACCES;
    k_mutex_lock(&scan_lock, K_FOREVER);
    k_mutex_lock(&discovery_lock, K_FOREVER);
    const size_t count = generic_probe_count;
    remove_scan_results(true);
    k_mutex_unlock(&discovery_lock);

    for (size_t i = 0U; i < count; ++i) {
        struct mdp_sensor_probe probe;
        struct mdp_sensor_detection detection;
        uint32_t identity = 0U;
        int rc;
        k_mutex_lock(&discovery_lock, K_FOREVER);
        probe = generic_probes[i];
        k_mutex_unlock(&discovery_lock);

        rc = probe.probe(probe.context, &identity);
        memset(&detection, 0, sizeof(detection));
        detection.sensor_id = probe.sensor_id;
        detection.sensor_name = probe.sensor_name;
        detection.bus_name = probe.bus_name;
        detection.bus_type = probe.bus_type;
        detection.identity_value_full = identity;
        (void)snprintk(detection.instance_id, sizeof(detection.instance_id), "%s",
                       probe.instance_id);
        if (rc == -ENOTSUP) {
            detection.state = MDP_SENSOR_DETECT_UNKNOWN;
        } else if (rc == -ENXIO || rc == -ENODEV) {
            detection.state = MDP_SENSOR_DETECT_NOT_RESPONDING;
        } else if (rc != 0) {
            detection.state = MDP_SENSOR_DETECT_BUS_UNAVAILABLE;
        } else if ((identity & probe.identity_mask) !=
                   (probe.expected_identity & probe.identity_mask)) {
            detection.state = MDP_SENSOR_DETECT_IDENTITY_MISMATCH;
            detection.error_code = -EBADMSG;
        } else {
            struct mdp_sensor_status status;
            rc = mdp_sensor_get_status_by_instance(probe.instance_id, &status);
            if (rc == -ENODEV) {
                detection.state = MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED;
            } else if (rc != 0) {
                detection.state = MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT;
                detection.error_code = rc;
            } else {
                detection.driver_configured = true;
                detection.state = (status.state == MDP_SENSOR_STATE_READY) ?
                    MDP_SENSOR_DETECT_PRESENT_READY : MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT;
                detection.error_code = status.last_error;
            }
        }
        if (rc != 0 && detection.error_code == 0) detection.error_code = rc;
        k_mutex_lock(&discovery_lock, K_FOREVER);
        if (result_count < CONFIG_MDP_SENSOR_MAX_PROBES) {
            result_is_generic[result_count] = true;
            results[result_count++] = detection;
        }
        k_mutex_unlock(&discovery_lock);
    }
    k_mutex_unlock(&scan_lock);
    return (int)count;
}

int mdp_sensor_discovery_scan_i2c(void)
{
    size_t count;

    if (!discovery_initialized) {
        return -EACCES;
    }

    /* Serialize scans and keep stack use bounded on small MCU shell threads. */
    k_mutex_lock(&scan_lock, K_FOREVER);
    k_mutex_lock(&discovery_lock, K_FOREVER);
    count = probe_count;
    remove_scan_results(false);
    k_mutex_unlock(&discovery_lock);

    for (size_t i = 0U; i < count; ++i) {
        struct mdp_sensor_i2c_probe probe;
        struct mdp_sensor_detection detection;
        uint8_t reg;
        uint8_t identity = 0U;
        bool configured = false;
        int driver_error = 0;
        int rc;

        k_mutex_lock(&discovery_lock, K_FOREVER);
        probe = probes[i];
        k_mutex_unlock(&discovery_lock);
        memset(&detection, 0, sizeof(detection));
        detection.bus_type = MDP_SENSOR_BUS_I2C;

        reg = probe.identity_register;
        if (!device_is_ready(probe.i2c_controller)) {
            rc = -ENODEV;
            detection.state = MDP_SENSOR_DETECT_BUS_UNAVAILABLE;
        } else {
            /* This reads only the documented identity register. No broad bus scan. */
            rc = i2c_write_read(probe.i2c_controller, probe.address,
                                &reg, sizeof(reg), &identity, sizeof(identity));
            detection.state = classify_probe_result(&probe, identity, rc,
                                                      &configured, &driver_error);
        }

        detection.sensor_id = probe.sensor_id;
        detection.sensor_name = probe.sensor_name;
        detection.bus_name = probe.bus_name;
        detection.address = probe.address;
        (void)snprintk(detection.instance_id, sizeof(detection.instance_id),
                       "%.24s@%02x", probe.bus_name, probe.address);
        detection.identity_value = identity;
        detection.identity_value_full = identity;
        detection.driver_configured = configured;
        detection.error_code = (driver_error != 0) ? driver_error : rc;

        k_mutex_lock(&discovery_lock, K_FOREVER);
        if (result_count < CONFIG_MDP_SENSOR_MAX_PROBES) {
            result_is_generic[result_count] = false;
            results[result_count++] = detection;
        }
        k_mutex_unlock(&discovery_lock);

        LOG_INF("Sensor probe %s on %s addr=0x%02x: %s (rc=%d id=0x%02x)",
                detection.sensor_name, detection.bus_name,
                detection.address,
                mdp_sensor_detect_state_name(detection.state),
                detection.error_code, detection.identity_value);
    }

    k_mutex_unlock(&scan_lock);
    return (int)count;
}

size_t mdp_sensor_discovery_count(void)
{
    size_t count;
    if (!discovery_initialized) {
        return 0U;
    }
    k_mutex_lock(&discovery_lock, K_FOREVER);
    count = result_count;
    k_mutex_unlock(&discovery_lock);
    return count;
}

int mdp_sensor_discovery_get(size_t index,
                             struct mdp_sensor_detection *detection)
{
    if (detection == NULL) {
        return -EINVAL;
    }
    if (!discovery_initialized) {
        return -EACCES;
    }
    k_mutex_lock(&discovery_lock, K_FOREVER);
    if (index >= result_count) {
        k_mutex_unlock(&discovery_lock);
        return -ENOENT;
    }
    *detection = results[index];
    k_mutex_unlock(&discovery_lock);
    return 0;
}

const char *mdp_sensor_detect_state_name(enum mdp_sensor_detect_state state)
{
    switch (state) {
    case MDP_SENSOR_DETECT_PRESENT_READY: return "present_ready";
    case MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT: return "present_driver_fault";
    case MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED: return "present_unconfigured";
    case MDP_SENSOR_DETECT_NOT_RESPONDING: return "not_responding";
    case MDP_SENSOR_DETECT_IDENTITY_MISMATCH: return "identity_mismatch";
    case MDP_SENSOR_DETECT_BUS_UNAVAILABLE: return "bus_unavailable";
    case MDP_SENSOR_DETECT_DUPLICATE_PROBE: return "duplicate_probe";
    case MDP_SENSOR_DETECT_UNKNOWN:
    default: return "unknown";
    }
}
