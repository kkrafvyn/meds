#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_board.h"

LOG_MODULE_REGISTER(mdp_board, LOG_LEVEL_INF);

#ifndef MDP_BOARD_TARGET
#define MDP_BOARD_TARGET "unspecified-zephyr-board"
#endif

static struct mdp_board_status board_status;
static bool board_initialized;

#if DT_HAS_CHOSEN(zephyr_console)
#define MDP_HAS_CONSOLE_DEVICE 1
static const struct device *const console_dev =
    DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
#else
#define MDP_HAS_CONSOLE_DEVICE 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(gpio0)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(gpio0), okay)
#define MDP_HAS_GPIO0_DEVICE 1
static const struct device *const gpio0_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
#else
#define MDP_HAS_GPIO0_DEVICE 0
#endif

#if DT_NODE_EXISTS(DT_NODELABEL(gpio1)) && \
    DT_NODE_HAS_STATUS(DT_NODELABEL(gpio1), okay)
#define MDP_HAS_GPIO1_DEVICE 1
static const struct device *const gpio1_dev = DEVICE_DT_GET(DT_NODELABEL(gpio1));
#else
#define MDP_HAS_GPIO1_DEVICE 0
#endif

/*
 * I2C is intentionally optional and discovered only through an explicit
 * application alias. A board port must map mdp-i2c0 to the selected controller
 * in a board/product overlay after verifying the actual schematic and pins.
 */
#if DT_NODE_EXISTS(DT_ALIAS(mdp_i2c0)) && \
    DT_NODE_HAS_STATUS(DT_ALIAS(mdp_i2c0), okay)
#define MDP_HAS_I2C0_DEVICE 1
static const struct device *const i2c0_dev = DEVICE_DT_GET(DT_ALIAS(mdp_i2c0));
#else
#define MDP_HAS_I2C0_DEVICE 0
#endif

int mdp_board_init(void)
{
    int rc;

    mdp_board_status_reset(&board_status);

#if MDP_HAS_CONSOLE_DEVICE
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_CONSOLE,
                         true, device_is_ready(console_dev));
#else
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_CONSOLE,
                         false, false);
#endif

#if MDP_HAS_GPIO0_DEVICE
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_GPIO0,
                         true, device_is_ready(gpio0_dev));
#else
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_GPIO0,
                         false, false);
#endif

#if MDP_HAS_GPIO1_DEVICE
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_GPIO1,
                         true, device_is_ready(gpio1_dev));
#else
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_GPIO1,
                         false, false);
#endif

#if MDP_HAS_I2C0_DEVICE
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_I2C0,
                         true, device_is_ready(i2c0_dev));
#else
    mdp_board_status_set(&board_status, MDP_BOARD_RESOURCE_I2C0,
                         false, false);
#endif

    LOG_INF("MDP-OS board target: %s", MDP_BOARD_TARGET);
    for (unsigned int resource = 0U;
         resource < (unsigned int)MDP_BOARD_RESOURCE_COUNT;
         ++resource) {
        enum mdp_board_resource id = (enum mdp_board_resource)resource;
        LOG_INF("  %s: %s", mdp_board_resource_name(id),
                mdp_board_status_is_ready(&board_status, id) ? "ready" :
                (mdp_board_status_is_present(&board_status, id) ? "not-ready" :
                                                                    "not-described"));
    }

    rc = mdp_board_status_validate_core(&board_status);
    board_initialized = (rc == 0);
    if (rc != 0) {
        LOG_ERR("Required board resources unavailable: %d", rc);
        return rc;
    }

    if (!mdp_board_status_is_ready(&board_status, MDP_BOARD_RESOURCE_I2C0)) {
        LOG_INF("No MDP I2C alias configured; external I2C sensors remain unavailable");
    }

    LOG_INF("Generic Zephyr board adapter initialized");
    return 0;
}

int mdp_board_get_status(struct mdp_board_status *status)
{
    if (status == NULL) {
        return -EINVAL;
    }
    if (!board_initialized) {
        return -EAGAIN;
    }

    memcpy(status, &board_status, sizeof(*status));
    return 0;
}
