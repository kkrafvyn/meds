#ifndef MDP_ZEPHYR_CAN_H_
#define MDP_ZEPHYR_CAN_H_
#include <stdbool.h>
#include <zephyr/device.h>
#include "mdp/mdp_comm.h"
#ifdef __cplusplus
extern "C" {
#endif
struct mdp_zephyr_can_context {
    const struct device *device;
    uint8_t link_id;
    int rx_filter_id;
    bool registered;
};
int mdp_zephyr_can_register(struct mdp_zephyr_can_context *context,
                            const struct device *can_device,
                            const char *name,
                            uint8_t *link_id);
#ifdef __cplusplus
}
#endif
#endif
