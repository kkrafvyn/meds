#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_event.h"
#include "mdp/mdp_sensor.h"

LOG_MODULE_REGISTER(mdp_sensor, LOG_LEVEL_INF);

static struct mdp_sensor_device *sensor_registry[CONFIG_MDP_SENSOR_MAX_DEVICES];
static size_t sensor_registry_count;
static struct k_mutex registry_lock;
static bool manager_initialized;

static struct mdp_sensor_device *find_sensor_instance_locked(const char *instance_id)
{
    if (instance_id == NULL || instance_id[0] == '\0') return NULL;
    for (size_t i = 0U; i < sensor_registry_count; ++i) {
        if (sensor_registry[i] != NULL && sensor_registry[i]->instance_id != NULL &&
            strcmp(sensor_registry[i]->instance_id, instance_id) == 0) return sensor_registry[i];
    }
    return NULL;
}

static struct mdp_sensor_device *find_sensor_locked(enum mdp_sensor_id id)
{
    for (size_t i = 0U; i < sensor_registry_count; ++i) {
        if (sensor_registry[i] != NULL && sensor_registry[i]->id == id) {
            return sensor_registry[i];
        }
    }
    return NULL;
}

static struct mdp_sensor_device *find_sensor_role_locked(const char *role)
{
    if (role == NULL || role[0] == '\0') return NULL;
    for (size_t i = 0U; i < sensor_registry_count; ++i) {
        if (sensor_registry[i] != NULL && sensor_registry[i]->measurement_role != NULL &&
            strcmp(sensor_registry[i]->measurement_role, role) == 0) return sensor_registry[i];
    }
    return NULL;
}

int mdp_sensor_manager_init(void)
{
    k_mutex_init(&registry_lock);
    k_mutex_lock(&registry_lock, K_FOREVER);
    memset(sensor_registry, 0, sizeof(sensor_registry));
    sensor_registry_count = 0U;
    manager_initialized = true;
    k_mutex_unlock(&registry_lock);
    LOG_INF("Sensor manager initialized; registry capacity=%u",
            (unsigned int)CONFIG_MDP_SENSOR_MAX_DEVICES);
    return 0;
}

int mdp_sensor_register(struct mdp_sensor_device *sensor)
{
    if (sensor == NULL || sensor->name == NULL || sensor->ops == NULL ||
        sensor->ops->init == NULL ||
        (sensor->ops->read == NULL && sensor->ops->start_stream == NULL) ||
        sensor->id <= MDP_SENSOR_ID_NONE || sensor->id >= MDP_SENSOR_ID_MAX ||
        (sensor->measurement_role != NULL && sensor->measurement_role[0] == '\0') ||
        sensor->channel_mask == 0U ||
        ((sensor->ops->start_stream == NULL) != (sensor->ops->stop_stream == NULL))) {
        return -EINVAL;
    }

    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);

    if (sensor->instance_id != NULL &&
        find_sensor_instance_locked(sensor->instance_id) != NULL) {
        k_mutex_unlock(&registry_lock);
        return -EEXIST;
    }
    for (size_t i = 0U; i < sensor_registry_count; ++i) {
        const struct mdp_sensor_device *existing = sensor_registry[i];
        if (existing != NULL && existing->id == sensor->id &&
            (sensor->instance_id == NULL || existing->instance_id == NULL)) {
            /* A family can be legacy-singleton OR fully instance-addressed,
             * never a mixture that makes family-ID routing ambiguous. */
            k_mutex_unlock(&registry_lock);
            return -EEXIST;
        }
    }
    if (sensor_registry_count >= CONFIG_MDP_SENSOR_MAX_DEVICES) {
        k_mutex_unlock(&registry_lock);
        return -ENOSPC;
    }

    sensor->state = MDP_SENSOR_STATE_REGISTERED;
    sensor->last_error = 0;
    sensor->successful_reads = 0U;
    sensor->failed_reads = 0U;
    sensor->next_sequence = 1U;
    sensor->active_stream_mask = 0U;
    sensor->last_success_uptime_ms = 0U;
    k_mutex_init(&sensor->io_lock);
    sensor_registry[sensor_registry_count++] = sensor;

    k_mutex_unlock(&registry_lock);
    (void)mdp_event_publish(MDP_EVENT_SENSOR_REGISTERED, (int32_t)sensor->id, K_NO_WAIT);
    LOG_INF("Registered sensor %s (id=%d, channels=0x%08x)",
            sensor->name, (int)sensor->id, (unsigned int)sensor->channel_mask);
    return 0;
}

int mdp_sensor_initialize_all(void)
{
    struct mdp_sensor_device *local[CONFIG_MDP_SENSOR_MAX_DEVICES];
    size_t count;
    int first_error = 0;

    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    count = sensor_registry_count;
    memcpy(local, sensor_registry, count * sizeof(local[0]));
    k_mutex_unlock(&registry_lock);

    for (size_t i = 0U; i < count; ++i) {
        struct mdp_sensor_device *sensor = local[i];
        int rc;

        k_mutex_lock(&sensor->io_lock, K_FOREVER);
        sensor->state = MDP_SENSOR_STATE_INITIALIZING;
        rc = sensor->ops->init(sensor);
        sensor->last_error = rc;
        sensor->state = (rc == 0) ? MDP_SENSOR_STATE_READY : MDP_SENSOR_STATE_FAULT;
        k_mutex_unlock(&sensor->io_lock);

        if (rc == 0) {
            (void)mdp_event_publish(MDP_EVENT_SENSOR_READY, (int32_t)sensor->id, K_NO_WAIT);
            LOG_INF("Sensor ready: %s", sensor->name);
        } else {
            (void)mdp_event_publish(MDP_EVENT_SENSOR_FAULT, rc, K_NO_WAIT);
            LOG_ERR("Sensor initialization failed: %s (%d)", sensor->name, rc);
            if (first_error == 0) {
                first_error = rc;
            }
        }
    }

    if (count == 0U) {
        LOG_WRN("No physical sensor drivers registered; profile declarations are not hardware detection");
    }

    return first_error;
}

int mdp_sensor_read(enum mdp_sensor_id id,
                    enum mdp_sensor_channel channel,
                    struct mdp_sensor_sample *sample,
                    k_timeout_t timeout)
{
    struct mdp_sensor_device *sensor;
    int rc;

    if (sample == NULL || id <= MDP_SENSOR_ID_NONE || id >= MDP_SENSOR_ID_MAX ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX) {
        return -EINVAL;
    }

    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    sensor = find_sensor_locked(id);
    k_mutex_unlock(&registry_lock);

    if (sensor == NULL) {
        return -ENODEV;
    }

    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) {
        return -ENOTSUP;
    }
    if (sensor->ops->read == NULL) {
        return -ENOTSUP;
    }

    rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) {
        return rc;
    }

    if (sensor->state != MDP_SENSOR_STATE_READY &&
        sensor->state != MDP_SENSOR_STATE_DEGRADED) {
        k_mutex_unlock(&sensor->io_lock);
        return -EHOSTDOWN;
    }

    memset(sample, 0, sizeof(*sample));
    rc = sensor->ops->read(sensor, channel, sample);
    if (rc == 0) {
        if (sample->unit == MDP_UNIT_UNKNOWN ||
            (int)sample->quality < (int)MDP_QUALITY_UNKNOWN ||
            (int)sample->quality > (int)MDP_QUALITY_SIMULATED) {
            rc = -EBADMSG;
        } else {
            sample->sensor_id = id;
            sample->channel = channel;
            sample->timestamp_uptime_ms = (uint64_t)k_uptime_get();
            sample->sequence = sensor->next_sequence++;
            sensor->successful_reads++;
            sensor->last_success_uptime_ms = sample->timestamp_uptime_ms;
            sensor->last_error = 0;
            sensor->state = MDP_SENSOR_STATE_READY;
        }
    }

    if (rc != 0) {
        sensor->failed_reads++;
        sensor->last_error = rc;
        if (sensor->state == MDP_SENSOR_STATE_READY) {
            sensor->state = MDP_SENSOR_STATE_DEGRADED;
        }
        (void)mdp_event_publish(MDP_EVENT_SENSOR_READ_FAILED, rc, K_NO_WAIT);
    }

    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_read_instance(const char *instance_id,
                             enum mdp_sensor_channel channel,
                             struct mdp_sensor_sample *sample,
                             k_timeout_t timeout)
{
    if (instance_id == NULL || instance_id[0] == '\0' || sample == NULL ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX) return -EINVAL;
    if (!manager_initialized) return -EACCES;
    k_mutex_lock(&registry_lock, K_FOREVER);
    struct mdp_sensor_device *sensor = find_sensor_instance_locked(instance_id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) return -ENODEV;
    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) return -ENOTSUP;
    if (sensor->ops->read == NULL) return -ENOTSUP;
    int rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) return rc;
    if (sensor->state != MDP_SENSOR_STATE_READY && sensor->state != MDP_SENSOR_STATE_DEGRADED) {
        k_mutex_unlock(&sensor->io_lock);
        return -EHOSTDOWN;
    }
    memset(sample, 0, sizeof(*sample));
    rc = sensor->ops->read(sensor, channel, sample);
    if (rc == 0) {
        if (sample->unit == MDP_UNIT_UNKNOWN ||
            (int)sample->quality < (int)MDP_QUALITY_UNKNOWN ||
            (int)sample->quality > (int)MDP_QUALITY_SIMULATED) rc = -EBADMSG;
        else {
            sample->sensor_id = sensor->id;
            sample->channel = channel;
            sample->timestamp_uptime_ms = (uint64_t)k_uptime_get();
            sample->sequence = sensor->next_sequence++;
            sensor->successful_reads++;
            sensor->last_success_uptime_ms = sample->timestamp_uptime_ms;
            sensor->last_error = 0;
            sensor->state = MDP_SENSOR_STATE_READY;
        }
    }
    if (rc != 0) {
        sensor->failed_reads++;
        sensor->last_error = rc;
        if (sensor->state == MDP_SENSOR_STATE_READY) sensor->state = MDP_SENSOR_STATE_DEGRADED;
        (void)mdp_event_publish(MDP_EVENT_SENSOR_READ_FAILED, rc, K_NO_WAIT);
    }
    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_self_test(enum mdp_sensor_id id, k_timeout_t timeout)
{
    struct mdp_sensor_device *sensor;
    int rc;

    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    sensor = find_sensor_locked(id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) {
        return -ENODEV;
    }
    if (sensor->ops->self_test == NULL) {
        return -ENOTSUP;
    }

    rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) {
        return rc;
    }

    rc = sensor->ops->self_test(sensor);
    sensor->last_error = rc;
    if (rc != 0) {
        sensor->state = MDP_SENSOR_STATE_FAULT;
        (void)mdp_event_publish(MDP_EVENT_SENSOR_FAULT, rc, K_NO_WAIT);
    } else if (sensor->state != MDP_SENSOR_STATE_DISABLED) {
        sensor->state = MDP_SENSOR_STATE_READY;
    }

    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_start_stream_instance(const char *instance_id,
                                     enum mdp_sensor_channel channel,
                                     uint32_t sample_rate_hz,
                                     k_timeout_t timeout)
{
    if (instance_id == NULL || instance_id[0] == '\0' ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX ||
        sample_rate_hz == 0U) return -EINVAL;
    if (!manager_initialized) return -EACCES;
    k_mutex_lock(&registry_lock, K_FOREVER);
    struct mdp_sensor_device *sensor = find_sensor_instance_locked(instance_id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) return -ENODEV;
    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) return -ENOTSUP;
    if (sensor->ops->start_stream == NULL) return -ENOTSUP;
    int rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) return rc;
    if (sensor->state != MDP_SENSOR_STATE_READY) {
        k_mutex_unlock(&sensor->io_lock); return -EHOSTDOWN;
    }
    if ((sensor->active_stream_mask & MDP_SENSOR_CHANNEL_BIT(channel)) != 0U) {
        k_mutex_unlock(&sensor->io_lock); return -EALREADY;
    }
    rc = sensor->ops->start_stream(sensor, channel, sample_rate_hz);
    sensor->last_error = rc;
    if (rc != 0) sensor->state = MDP_SENSOR_STATE_DEGRADED;
    else sensor->active_stream_mask |= MDP_SENSOR_CHANNEL_BIT(channel);
    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_stop_stream_instance(const char *instance_id,
                                    enum mdp_sensor_channel channel,
                                    k_timeout_t timeout)
{
    if (instance_id == NULL || instance_id[0] == '\0' ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX) return -EINVAL;
    if (!manager_initialized) return -EACCES;
    k_mutex_lock(&registry_lock, K_FOREVER);
    struct mdp_sensor_device *sensor = find_sensor_instance_locked(instance_id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) return -ENODEV;
    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) return -ENOTSUP;
    if (sensor->ops->stop_stream == NULL) return -ENOTSUP;
    int rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) return rc;
    if ((sensor->active_stream_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) {
        k_mutex_unlock(&sensor->io_lock); return -EALREADY;
    }
    rc = sensor->ops->stop_stream(sensor, channel);
    sensor->last_error = rc;
    if (rc != 0) sensor->state = MDP_SENSOR_STATE_DEGRADED;
    else sensor->active_stream_mask &= ~MDP_SENSOR_CHANNEL_BIT(channel);
    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_start_stream(enum mdp_sensor_id id,
                            enum mdp_sensor_channel channel,
                            uint32_t sample_rate_hz,
                            k_timeout_t timeout)
{
    struct mdp_sensor_device *sensor;
    int rc;

    if (id <= MDP_SENSOR_ID_NONE || id >= MDP_SENSOR_ID_MAX ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX ||
        sample_rate_hz == 0U) {
        return -EINVAL;
    }
    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    sensor = find_sensor_locked(id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) {
        return -ENODEV;
    }
    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) {
        return -ENOTSUP;
    }
    if (sensor->ops->start_stream == NULL) {
        return -ENOTSUP;
    }

    rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) {
        return rc;
    }
    if (sensor->state != MDP_SENSOR_STATE_READY) {
        k_mutex_unlock(&sensor->io_lock);
        return -EHOSTDOWN;
    }
    if ((sensor->active_stream_mask & MDP_SENSOR_CHANNEL_BIT(channel)) != 0U) {
        k_mutex_unlock(&sensor->io_lock);
        return -EALREADY;
    }

    rc = sensor->ops->start_stream(sensor, channel, sample_rate_hz);
    sensor->last_error = rc;
    if (rc != 0) {
        sensor->state = MDP_SENSOR_STATE_DEGRADED;
    } else {
        sensor->active_stream_mask |= MDP_SENSOR_CHANNEL_BIT(channel);
    }
    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_stop_stream(enum mdp_sensor_id id,
                           enum mdp_sensor_channel channel,
                           k_timeout_t timeout)
{
    struct mdp_sensor_device *sensor;
    int rc;

    if (id <= MDP_SENSOR_ID_NONE || id >= MDP_SENSOR_ID_MAX ||
        channel <= MDP_SENSOR_CHAN_NONE || channel >= MDP_SENSOR_CHAN_MAX) {
        return -EINVAL;
    }
    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    sensor = find_sensor_locked(id);
    k_mutex_unlock(&registry_lock);
    if (sensor == NULL) {
        return -ENODEV;
    }
    if ((sensor->channel_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) {
        return -ENOTSUP;
    }
    if (sensor->ops->stop_stream == NULL) {
        return -ENOTSUP;
    }

    rc = k_mutex_lock(&sensor->io_lock, timeout);
    if (rc != 0) {
        return rc;
    }
    if ((sensor->active_stream_mask & MDP_SENSOR_CHANNEL_BIT(channel)) == 0U) {
        k_mutex_unlock(&sensor->io_lock);
        return -EALREADY;
    }

    rc = sensor->ops->stop_stream(sensor, channel);
    sensor->last_error = rc;
    if (rc != 0) {
        sensor->state = MDP_SENSOR_STATE_DEGRADED;
    } else {
        sensor->active_stream_mask &= ~MDP_SENSOR_CHANNEL_BIT(channel);
    }
    k_mutex_unlock(&sensor->io_lock);
    return rc;
}

int mdp_sensor_get_status(enum mdp_sensor_id id, struct mdp_sensor_status *status)
{
    struct mdp_sensor_device *sensor;

    if (status == NULL) {
        return -EINVAL;
    }
    if (!manager_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    sensor = find_sensor_locked(id);
    if (sensor == NULL) {
        k_mutex_unlock(&registry_lock);
        return -ENODEV;
    }
    k_mutex_lock(&sensor->io_lock, K_FOREVER);
    k_mutex_unlock(&registry_lock);

    status->id = sensor->id;
    status->state = sensor->state;
    status->bus_name = sensor->bus_name;
    status->bus_address = sensor->bus_address;
    status->last_error = sensor->last_error;
    status->calibration_valid = sensor->calibration_valid;
    status->successful_reads = sensor->successful_reads;
    status->failed_reads = sensor->failed_reads;
    status->active_stream_mask = sensor->active_stream_mask;
    status->last_success_uptime_ms = sensor->last_success_uptime_ms;

    k_mutex_unlock(&sensor->io_lock);
    return 0;
}

int mdp_sensor_get_status_by_instance(const char *instance_id,
                                      struct mdp_sensor_status *status)
{
    if (instance_id == NULL || instance_id[0] == '\0' || status == NULL) return -EINVAL;
    if (!manager_initialized) return -EACCES;
    k_mutex_lock(&registry_lock, K_FOREVER);
    struct mdp_sensor_device *sensor = find_sensor_instance_locked(instance_id);
    if (sensor == NULL) { k_mutex_unlock(&registry_lock); return -ENODEV; }
    k_mutex_lock(&sensor->io_lock, K_FOREVER);
    k_mutex_unlock(&registry_lock);
    status->id = sensor->id;
    status->state = sensor->state;
    status->bus_name = sensor->bus_name;
    status->bus_address = sensor->bus_address;
    status->last_error = sensor->last_error;
    status->calibration_valid = sensor->calibration_valid;
    status->successful_reads = sensor->successful_reads;
    status->failed_reads = sensor->failed_reads;
    status->active_stream_mask = sensor->active_stream_mask;
    status->last_success_uptime_ms = sensor->last_success_uptime_ms;
    k_mutex_unlock(&sensor->io_lock);
    return 0;
}

int mdp_sensor_set_calibration_valid(const char *instance_id, bool valid)
{
    if (instance_id == NULL || instance_id[0] == '\0') return -EINVAL;
    if (!manager_initialized) return -EACCES;
    k_mutex_lock(&registry_lock, K_FOREVER);
    struct mdp_sensor_device *sensor = find_sensor_instance_locked(instance_id);
    if (sensor == NULL) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    k_mutex_lock(&sensor->io_lock, K_FOREVER);
    k_mutex_unlock(&registry_lock);
    sensor->calibration_valid = valid;
    k_mutex_unlock(&sensor->io_lock);
    return 0;
}

size_t mdp_sensor_count(void)
{
    size_t count;

    if (!manager_initialized) {
        return 0U;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    count = sensor_registry_count;
    k_mutex_unlock(&registry_lock);
    return count;
}

int mdp_sensor_check_requirements(const struct mdp_sensor_requirement *requirements,
                                  size_t requirement_count)
{
    int missing_required = 0;

    if (requirements == NULL && requirement_count != 0U) {
        return -EINVAL;
    }
    if (!manager_initialized) {
        return -EACCES;
    }

    for (size_t i = 0U; i < requirement_count; ++i) {
        struct mdp_sensor_device *sensor;
        bool present;
        bool ready;
        bool streaming_available;

        k_mutex_lock(&registry_lock, K_FOREVER);
        sensor = (requirements[i].measurement_role != NULL) ?
                 find_sensor_role_locked(requirements[i].measurement_role) :
                 find_sensor_locked(requirements[i].id);
        present = (sensor != NULL);
        if (present) {
            k_mutex_lock(&sensor->io_lock, K_FOREVER);
        }
        k_mutex_unlock(&registry_lock);

        ready = present && sensor->state == MDP_SENSOR_STATE_READY;
        streaming_available = present && sensor->ops->start_stream != NULL &&
                              sensor->ops->stop_stream != NULL;
        const bool calibration_ok = present &&
            (!requirements[i].requires_calibration || sensor->calibration_valid);
        if (present) {
            k_mutex_unlock(&sensor->io_lock);
        }
        if (!present || !ready || !calibration_ok ||
            (requirements[i].requires_streaming && !streaming_available)) {
            LOG_WRN("Profile sensor unavailable/not ready/incomplete: %s (required=%s, streaming=%s, calibrated=%s)",
                    requirements[i].name,
                    requirements[i].required ? "yes" : "no",
                    requirements[i].requires_streaming ? "yes" : "no",
                    requirements[i].requires_calibration ? "yes" : "no");
            (void)mdp_event_publish(MDP_EVENT_SENSOR_DRIVER_NOT_CONFIGURED,
                                    (int32_t)requirements[i].id, K_NO_WAIT);
            if (requirements[i].required) {
                missing_required++;
            }
        }
    }

    return (missing_required == 0) ? 0 : -ENODEV;
}

const char *mdp_sensor_state_name(enum mdp_sensor_state state)
{
    switch (state) {
    case MDP_SENSOR_STATE_UNREGISTERED: return "unregistered";
    case MDP_SENSOR_STATE_REGISTERED: return "registered";
    case MDP_SENSOR_STATE_INITIALIZING: return "initializing";
    case MDP_SENSOR_STATE_READY: return "ready";
    case MDP_SENSOR_STATE_DEGRADED: return "degraded";
    case MDP_SENSOR_STATE_FAULT: return "fault";
    case MDP_SENSOR_STATE_DISABLED: return "disabled";
    default: return "unknown";
    }
}

const char *mdp_sensor_id_name(enum mdp_sensor_id id)
{
    switch (id) {
    case MDP_SENSOR_ID_MAX30102: return "MAX30102";
    case MDP_SENSOR_ID_MAX30101: return "MAX30101";
    case MDP_SENSOR_ID_BME280: return "BME280";
    case MDP_SENSOR_ID_SHT4X: return "SHT4X";
    case MDP_SENSOR_ID_LIS2DH: return "LIS2DH";
    case MDP_SENSOR_ID_LSM6DSL: return "LSM6DSL";
    case MDP_SENSOR_ID_LPS22HH: return "LPS22HH";
    case MDP_SENSOR_ID_BMI270: return "BMI270";
    case MDP_SENSOR_ID_TMP112: return "TMP112";
    case MDP_SENSOR_ID_MCP9808: return "MCP9808";
    case MDP_SENSOR_ID_MAX30210: return "MAX30210";
    case MDP_SENSOR_ID_ADT7420: return "ADT7420";
    case MDP_SENSOR_ID_HTS221: return "HTS221";
    case MDP_SENSOR_ID_ICM42688: return "ICM42688";
    case MDP_SENSOR_ID_MPU6050: return "MPU6050";
    case MDP_SENSOR_ID_BMG160: return "BMG160";
    case MDP_SENSOR_ID_DPS310: return "DPS310";
    case MDP_SENSOR_ID_SHT3XD: return "SHT3XD";
    case MDP_SENSOR_ID_ADXL345: return "ADXL345";
    case MDP_SENSOR_ID_MAX31875: return "MAX31875";
    case MDP_SENSOR_ID_BME680: return "BME680";
    case MDP_SENSOR_ID_AD8232: return "AD8232";
    case MDP_SENSOR_ID_MLX90614: return "MLX90614";
    case MDP_SENSOR_ID_ADXL355: return "ADXL355";
    case MDP_SENSOR_ID_BMP390: return "BMP390";
    case MDP_SENSOR_ID_PT100_RTD: return "PT100/PT1000 RTD";
    case MDP_SENSOR_ID_GENERIC_ADC: return "generic ADC";
    case MDP_SENSOR_ID_GENERIC_AUDIO: return "generic audio";
    case MDP_SENSOR_ID_NONE: return "none";
    default: return "unknown";
    }
}

const char *mdp_sensor_channel_name(enum mdp_sensor_channel channel)
{
    switch (channel) {
    case MDP_SENSOR_CHAN_RAW_RED: return "raw_red";
    case MDP_SENSOR_CHAN_RAW_IR: return "raw_ir";
    case MDP_SENSOR_CHAN_RAW_GREEN: return "raw_green";
    case MDP_SENSOR_CHAN_ECG_RAW: return "ecg_raw";
    case MDP_SENSOR_CHAN_TEMPERATURE_OBJECT: return "temperature_object";
    case MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT: return "temperature_ambient";
    case MDP_SENSOR_CHAN_ACCEL_X: return "accel_x";
    case MDP_SENSOR_CHAN_ACCEL_Y: return "accel_y";
    case MDP_SENSOR_CHAN_ACCEL_Z: return "accel_z";
    case MDP_SENSOR_CHAN_GYRO_X: return "gyro_x";
    case MDP_SENSOR_CHAN_GYRO_Y: return "gyro_y";
    case MDP_SENSOR_CHAN_GYRO_Z: return "gyro_z";
    case MDP_SENSOR_CHAN_HUMIDITY_RELATIVE: return "humidity_relative";
    case MDP_SENSOR_CHAN_PRESSURE_AMBIENT: return "pressure_ambient";
    case MDP_SENSOR_CHAN_AUDIO_FRAME: return "audio_frame";
    case MDP_SENSOR_CHAN_NONE: return "none";
    default: return "unknown";
    }
}
