#ifndef MDP_SENSOR_HEALTH_H_
#define MDP_SENSOR_HEALTH_H_
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum mdp_sensor_health_state { MDP_SENSOR_HEALTH_UNKNOWN=0, MDP_SENSOR_HEALTH_ONLINE, MDP_SENSOR_HEALTH_STALE, MDP_SENSOR_HEALTH_SEQUENCE_ERROR };
struct mdp_sensor_health { uint64_t last_sample_timestamp_us; uint32_t last_sequence; uint32_t missed_sequences; uint32_t stale_transitions; bool initialized; enum mdp_sensor_health_state state; };
int mdp_sensor_health_init(struct mdp_sensor_health *health);
int mdp_sensor_health_observe(struct mdp_sensor_health *health, uint32_t sequence, uint64_t timestamp_us);
int mdp_sensor_health_check_timeout(struct mdp_sensor_health *health, uint64_t now_us, uint64_t timeout_us);
#ifdef __cplusplus
}
#endif
#endif
