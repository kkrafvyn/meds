#ifndef MDP_BOARD_H_
#define MDP_BOARD_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Board resources are discovered from the board's Zephyr devicetree.
 * This layer intentionally does not assign GPIO numbers or sensor addresses.
 */
enum mdp_board_resource {
    MDP_BOARD_RESOURCE_CONSOLE = 0,
    MDP_BOARD_RESOURCE_GPIO0,
    MDP_BOARD_RESOURCE_GPIO1,
    MDP_BOARD_RESOURCE_I2C0,
    MDP_BOARD_RESOURCE_COUNT
};

#define MDP_BOARD_RESOURCE_BIT(resource) (1UL << (unsigned int)(resource))
/* A working console is the only common boot prerequisite. GPIO and buses are
 * optional resources whose exact presence depends on the selected board. */
#define MDP_BOARD_CORE_REQUIRED_MASK \
    MDP_BOARD_RESOURCE_BIT(MDP_BOARD_RESOURCE_CONSOLE)

struct mdp_board_status {
    uint32_t present_mask;
    uint32_t ready_mask;
};

void mdp_board_status_reset(struct mdp_board_status *status);
void mdp_board_status_set(struct mdp_board_status *status,
                          enum mdp_board_resource resource,
                          bool present,
                          bool ready);
bool mdp_board_status_is_present(const struct mdp_board_status *status,
                                 enum mdp_board_resource resource);
bool mdp_board_status_is_ready(const struct mdp_board_status *status,
                               enum mdp_board_resource resource);
int mdp_board_status_validate_core(const struct mdp_board_status *status);
const char *mdp_board_resource_name(enum mdp_board_resource resource);

/* Board-specific implementation. */
int mdp_board_init(void);
int mdp_board_get_status(struct mdp_board_status *status);
int mdp_board_sensors_register(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_BOARD_H_ */
