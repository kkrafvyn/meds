#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_board.h"

static bool resource_valid(enum mdp_board_resource resource)
{
    return (unsigned int)resource < (unsigned int)MDP_BOARD_RESOURCE_COUNT;
}

void mdp_board_status_reset(struct mdp_board_status *status)
{
    if (status == NULL) {
        return;
    }

    status->present_mask = 0U;
    status->ready_mask = 0U;
}

void mdp_board_status_set(struct mdp_board_status *status,
                          enum mdp_board_resource resource,
                          bool present,
                          bool ready)
{
    uint32_t bit;

    if ((status == NULL) || !resource_valid(resource)) {
        return;
    }

    bit = MDP_BOARD_RESOURCE_BIT(resource);
    if (!present) {
        status->present_mask &= ~bit;
        status->ready_mask &= ~bit;
        return;
    }

    status->present_mask |= bit;
    if (ready) {
        status->ready_mask |= bit;
    } else {
        status->ready_mask &= ~bit;
    }
}

bool mdp_board_status_is_present(const struct mdp_board_status *status,
                                 enum mdp_board_resource resource)
{
    if ((status == NULL) || !resource_valid(resource)) {
        return false;
    }

    return (status->present_mask & MDP_BOARD_RESOURCE_BIT(resource)) != 0U;
}

bool mdp_board_status_is_ready(const struct mdp_board_status *status,
                               enum mdp_board_resource resource)
{
    if ((status == NULL) || !resource_valid(resource)) {
        return false;
    }

    return (status->ready_mask & MDP_BOARD_RESOURCE_BIT(resource)) != 0U;
}

int mdp_board_status_validate_core(const struct mdp_board_status *status)
{
    if (status == NULL) {
        return -EINVAL;
    }

    if ((status->present_mask & MDP_BOARD_CORE_REQUIRED_MASK) !=
        MDP_BOARD_CORE_REQUIRED_MASK) {
        return -ENODEV;
    }

    if ((status->ready_mask & MDP_BOARD_CORE_REQUIRED_MASK) !=
        MDP_BOARD_CORE_REQUIRED_MASK) {
        return -EIO;
    }

    return 0;
}

const char *mdp_board_resource_name(enum mdp_board_resource resource)
{
    switch (resource) {
    case MDP_BOARD_RESOURCE_CONSOLE:
        return "console";
    case MDP_BOARD_RESOURCE_GPIO0:
        return "gpio0";
    case MDP_BOARD_RESOURCE_GPIO1:
        return "gpio1";
    case MDP_BOARD_RESOURCE_I2C0:
        return "i2c0";
    case MDP_BOARD_RESOURCE_COUNT:
    default:
        return "unknown";
    }
}
