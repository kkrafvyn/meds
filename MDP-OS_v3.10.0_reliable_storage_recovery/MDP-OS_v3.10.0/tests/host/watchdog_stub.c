#include <errno.h>
#include <stdbool.h>
#include "mdp/mdp_watchdog_zephyr.h"

int mdp_watchdog_zephyr_start(const struct device *device, uint32_t timeout_ms)
{
    (void)device;
    (void)timeout_ms;
    return -ENODEV;
}

int mdp_watchdog_zephyr_feed(void)
{
    return -ENODEV;
}

bool mdp_watchdog_zephyr_ready(void)
{
    return false;
}
