#ifndef MDP_EVENT_H_
#define MDP_EVENT_H_

#include <stdint.h>
#include <zephyr/kernel.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_EVENT_QUEUE_DEPTH 16U

enum mdp_event_type {
    MDP_EVENT_BOOT = 1,
    MDP_EVENT_PROFILE_READY,
    MDP_EVENT_AI_RUNTIME_UNAVAILABLE,
    MDP_EVENT_SENSOR_DRIVER_NOT_CONFIGURED,
    MDP_EVENT_SENSOR_REGISTERED,
    MDP_EVENT_SENSOR_READY,
    MDP_EVENT_SENSOR_FAULT,
    MDP_EVENT_SENSOR_READ_FAILED,
    MDP_EVENT_DIAGNOSTIC,
    MDP_EVENT_SECURITY
};

struct mdp_event {
    enum mdp_event_type type;
    uint64_t timestamp_uptime_ms;
    int32_t detail;
};

int mdp_event_publish(enum mdp_event_type type, int32_t detail, k_timeout_t timeout);
int mdp_event_receive(struct mdp_event *event, k_timeout_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* MDP_EVENT_H_ */
