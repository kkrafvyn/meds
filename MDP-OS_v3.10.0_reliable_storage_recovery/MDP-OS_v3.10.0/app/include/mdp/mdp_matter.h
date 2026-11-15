#ifndef MDP_MATTER_H_
#define MDP_MATTER_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Matter is an optional external ConnectedHomeIP stack integration. This C port
 * contract is intended to be implemented by a small platform/C++ bridge. */
struct mdp_matter_operational_status {
    bool reachable;
    bool battery_valid;
    uint8_t battery_percent;
    bool requires_service;
    uint32_t firmware_version;
};

struct mdp_matter_status {
    bool stack_started;
    bool commissioned;
    bool commissioning_window_open;
};

struct mdp_matter_port_ops {
    int (*start)(void *context);
    int (*stop)(void *context);
    int (*publish_operational_status)(void *context,
                                      const struct mdp_matter_operational_status *status);
    int (*open_commissioning_window)(void *context, uint16_t timeout_seconds);
    int (*close_commissioning_window)(void *context);
    int (*status_get)(void *context, struct mdp_matter_status *status);
};

int mdp_matter_register_port(const struct mdp_matter_port_ops *ops, void *context);
int mdp_matter_start(void);
int mdp_matter_stop(void);
int mdp_matter_publish_operational_status(
    const struct mdp_matter_operational_status *status);
/* A commissioning window may only be opened after a local, user-authorized action. */
int mdp_matter_open_commissioning_window(uint16_t timeout_seconds,
                                          bool local_authorized);
int mdp_matter_close_commissioning_window(void);
int mdp_matter_status_get(struct mdp_matter_status *status);

#ifdef __cplusplus
}
#endif

#endif /* MDP_MATTER_H_ */
