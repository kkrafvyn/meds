#ifndef MDP_ZIGBEE_H_
#define MDP_ZIGBEE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_zigbee_role {
    MDP_ZIGBEE_ROLE_END_DEVICE = 0,
    MDP_ZIGBEE_ROLE_ROUTER,
    MDP_ZIGBEE_ROLE_COORDINATOR
};

struct mdp_zigbee_device_status {
    bool reachable;
    bool battery_valid;
    uint8_t battery_percent;
    bool requires_service;
    uint32_t firmware_version;
};

struct mdp_zigbee_status {
    bool stack_started;
    bool network_joined;
    enum mdp_zigbee_role role;
    uint16_t short_address;
    uint16_t pan_id;
    uint8_t channel;
    uint8_t link_quality;
};

struct mdp_zigbee_port_ops {
    int (*start)(void *context, enum mdp_zigbee_role role);
    int (*stop)(void *context);
    int (*commission)(void *context, uint16_t timeout_seconds);
    int (*leave_network)(void *context);
    int (*publish_device_status)(void *context,
                                 const struct mdp_zigbee_device_status *status);
    int (*status_get)(void *context, struct mdp_zigbee_status *status);
};

int mdp_zigbee_register_port(const struct mdp_zigbee_port_ops *ops, void *context);
int mdp_zigbee_start(enum mdp_zigbee_role role);
int mdp_zigbee_stop(void);
/* Commissioning is deliberately gated by explicit local user authorization. */
int mdp_zigbee_commission(uint16_t timeout_seconds, bool local_authorized);
int mdp_zigbee_leave_network(void);
int mdp_zigbee_publish_device_status(const struct mdp_zigbee_device_status *status);
int mdp_zigbee_status_get(struct mdp_zigbee_status *status);

#ifdef __cplusplus
}
#endif

#endif /* MDP_ZIGBEE_H_ */
