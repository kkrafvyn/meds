#ifndef MDP_SENSOR_H_
#define MDP_SENSOR_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <zephyr/kernel.h>

#include "mdp/mdp_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Bounded registry: no heap allocation is used by the sensor manager. */
#ifndef CONFIG_MDP_SENSOR_MAX_DEVICES
#define CONFIG_MDP_SENSOR_MAX_DEVICES 24U
#endif

#define MDP_SENSOR_CHANNEL_BIT(channel) (1UL << (unsigned int)(channel))

/* IDs describe sensor families, not specific PCB addresses or pin assignments. */
enum mdp_sensor_id {
    MDP_SENSOR_ID_NONE = 0,
    MDP_SENSOR_ID_MAX30102,
    MDP_SENSOR_ID_MAX30101,
    MDP_SENSOR_ID_BME280,
    MDP_SENSOR_ID_SHT4X,
    MDP_SENSOR_ID_LIS2DH,
    MDP_SENSOR_ID_LSM6DSL,
    MDP_SENSOR_ID_LPS22HH,
    MDP_SENSOR_ID_BMI270,
    MDP_SENSOR_ID_TMP112,
    MDP_SENSOR_ID_MCP9808,
    MDP_SENSOR_ID_MAX30210,
    MDP_SENSOR_ID_ADT7420,
    MDP_SENSOR_ID_HTS221,
    MDP_SENSOR_ID_ICM42688,
    MDP_SENSOR_ID_MPU6050,
    MDP_SENSOR_ID_BMG160,
    MDP_SENSOR_ID_DPS310,
    MDP_SENSOR_ID_SHT3XD,
    MDP_SENSOR_ID_ADXL345,
    MDP_SENSOR_ID_MAX31875,
    MDP_SENSOR_ID_BME680,
    MDP_SENSOR_ID_AD8232,
    MDP_SENSOR_ID_MLX90614,
    MDP_SENSOR_ID_ADXL355,
    MDP_SENSOR_ID_BMP390,
    MDP_SENSOR_ID_PT100_RTD,
    MDP_SENSOR_ID_GENERIC_ADC,
    MDP_SENSOR_ID_GENERIC_AUDIO,
    MDP_SENSOR_ID_MAX
};

enum mdp_sensor_state {
    MDP_SENSOR_STATE_UNREGISTERED = 0,
    MDP_SENSOR_STATE_REGISTERED,
    MDP_SENSOR_STATE_INITIALIZING,
    MDP_SENSOR_STATE_READY,
    MDP_SENSOR_STATE_DEGRADED,
    MDP_SENSOR_STATE_FAULT,
    MDP_SENSOR_STATE_DISABLED
};

enum mdp_sensor_channel {
    MDP_SENSOR_CHAN_NONE = 0,
    MDP_SENSOR_CHAN_RAW_RED,
    MDP_SENSOR_CHAN_RAW_IR,
    MDP_SENSOR_CHAN_RAW_GREEN,
    MDP_SENSOR_CHAN_ECG_RAW,
    MDP_SENSOR_CHAN_TEMPERATURE_OBJECT,
    MDP_SENSOR_CHAN_TEMPERATURE_AMBIENT,
    MDP_SENSOR_CHAN_ACCEL_X,
    MDP_SENSOR_CHAN_ACCEL_Y,
    MDP_SENSOR_CHAN_ACCEL_Z,
    MDP_SENSOR_CHAN_GYRO_X,
    MDP_SENSOR_CHAN_GYRO_Y,
    MDP_SENSOR_CHAN_GYRO_Z,
    MDP_SENSOR_CHAN_HUMIDITY_RELATIVE,
    MDP_SENSOR_CHAN_PRESSURE_AMBIENT,
    MDP_SENSOR_CHAN_AUDIO_FRAME,
    MDP_SENSOR_CHAN_MAX
};

enum mdp_sample_flag {
    MDP_SAMPLE_FLAG_NONE = 0U,
    MDP_SAMPLE_FLAG_SATURATED = 1U << 0,
    MDP_SAMPLE_FLAG_GAP_BEFORE = 1U << 1,
    MDP_SAMPLE_FLAG_CALIBRATION_DUE = 1U << 2,
    MDP_SAMPLE_FLAG_WARMUP = 1U << 3
};

enum mdp_unit {
    MDP_UNIT_UNKNOWN = 0,
    MDP_UNIT_COUNT,
    MDP_UNIT_MICROVOLT,
    MDP_UNIT_CELSIUS,
    MDP_UNIT_PASCAL,
    MDP_UNIT_M_PER_S2,
    MDP_UNIT_PERCENT,
    MDP_UNIT_BPM,
    MDP_UNIT_BREATHS_PER_MIN,
    MDP_UNIT_RAD_PER_S,
    MDP_UNIT_BYTE
};

struct mdp_sensor_sample {
    enum mdp_sensor_id sensor_id;
    enum mdp_sensor_channel channel;
    enum mdp_unit unit;
    enum mdp_quality quality;
    int64_t value;
    int8_t decimal_exponent;
    uint64_t timestamp_uptime_ms;
    uint32_t sequence;
    uint32_t flags;
};

struct mdp_sensor_device;

struct mdp_sensor_ops {
    int (*init)(struct mdp_sensor_device *sensor);
    int (*read)(struct mdp_sensor_device *sensor,
                enum mdp_sensor_channel channel,
                struct mdp_sensor_sample *sample);
    int (*self_test)(struct mdp_sensor_device *sensor);
    int (*start_stream)(struct mdp_sensor_device *sensor,
                        enum mdp_sensor_channel channel,
                        uint32_t sample_rate_hz);
    int (*stop_stream)(struct mdp_sensor_device *sensor,
                       enum mdp_sensor_channel channel);
};

struct mdp_sensor_device {
    enum mdp_sensor_id id;
    /* Stable unique physical instance key. Legacy single-instance drivers may leave NULL. */
    const char *instance_id;
    const char *name;
    /* Product-neutral measurement role, e.g. "ecg", "ppg", "body_temperature". */
    const char *measurement_role;
    /* True only after a device-specific calibration record has been loaded/verified. */
    bool calibration_valid;
    /* Physical connection identity for diagnostics; address is bus-specific. */
    const char *bus_name;
    uint16_t bus_address;
    uint32_t channel_mask;
    bool required_by_profile;
    const struct mdp_sensor_ops *ops;
    void *driver_data;

    /* Manager-owned runtime state. Drivers must not modify these fields. */
    enum mdp_sensor_state state;
    int last_error;
    uint32_t successful_reads;
    uint32_t failed_reads;
    uint32_t next_sequence;
    uint32_t active_stream_mask;
    uint64_t last_success_uptime_ms;
    struct k_mutex io_lock;
};

struct mdp_sensor_status {
    enum mdp_sensor_id id;
    enum mdp_sensor_state state;
    const char *bus_name;
    uint16_t bus_address;
    int last_error;
    bool calibration_valid;
    uint32_t successful_reads;
    uint32_t failed_reads;
    uint32_t active_stream_mask;
    uint64_t last_success_uptime_ms;
};

struct mdp_sensor_requirement {
    enum mdp_sensor_id id; /* Use MDP_SENSOR_ID_NONE when matching by measurement_role. */
    const char *name;
    const char *measurement_role;
    bool required;
    bool requires_streaming;
    bool requires_calibration;
};

int mdp_sensor_manager_init(void);
int mdp_sensor_register(struct mdp_sensor_device *sensor);
int mdp_sensor_initialize_all(void);
int mdp_sensor_read_instance(const char *instance_id,
                             enum mdp_sensor_channel channel,
                             struct mdp_sensor_sample *sample,
                             k_timeout_t timeout);
int mdp_sensor_read(enum mdp_sensor_id id,
                    enum mdp_sensor_channel channel,
                    struct mdp_sensor_sample *sample,
                    k_timeout_t timeout);
int mdp_sensor_self_test(enum mdp_sensor_id id, k_timeout_t timeout);
int mdp_sensor_start_stream_instance(const char *instance_id,
                                     enum mdp_sensor_channel channel,
                                     uint32_t sample_rate_hz,
                                     k_timeout_t timeout);
int mdp_sensor_stop_stream_instance(const char *instance_id,
                                    enum mdp_sensor_channel channel,
                                    k_timeout_t timeout);
int mdp_sensor_start_stream(enum mdp_sensor_id id,
                            enum mdp_sensor_channel channel,
                            uint32_t sample_rate_hz,
                            k_timeout_t timeout);
int mdp_sensor_stop_stream(enum mdp_sensor_id id,
                           enum mdp_sensor_channel channel,
                           k_timeout_t timeout);
int mdp_sensor_get_status(enum mdp_sensor_id id, struct mdp_sensor_status *status);
int mdp_sensor_get_status_by_instance(const char *instance_id,
                                      struct mdp_sensor_status *status);
int mdp_sensor_set_calibration_valid(const char *instance_id, bool valid);
size_t mdp_sensor_count(void);
int mdp_sensor_check_requirements(const struct mdp_sensor_requirement *requirements,
                                  size_t requirement_count);
int mdp_sensor_profile_check(void);
const char *mdp_sensor_state_name(enum mdp_sensor_state state);
const char *mdp_sensor_id_name(enum mdp_sensor_id id);
const char *mdp_sensor_channel_name(enum mdp_sensor_channel channel);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SENSOR_H_ */
