#include <errno.h>
#include <stdbool.h>
#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include "mdp/mdp_watchdog_zephyr.h"

static const struct device *wdt_device;
static int wdt_channel = -1;
static bool wdt_ready;

int mdp_watchdog_zephyr_start(const struct device *device, uint32_t timeout_ms)
{
    if (device == NULL || timeout_ms == 0U) return -EINVAL;
    if (!device_is_ready(device)) return -ENODEV;
    if (wdt_ready) return -EALREADY;
    struct wdt_timeout_cfg cfg = {
        .flags = WDT_FLAG_RESET_SOC,
        .window = { .min = 0U, .max = timeout_ms },
        .callback = NULL
    };
    int channel = wdt_install_timeout(device, &cfg);
    if (channel < 0) return channel;
    int rc = wdt_setup(device, WDT_OPT_PAUSE_HALTED_BY_DBG);
    if (rc != 0) return rc;
    wdt_device = device;
    wdt_channel = channel;
    wdt_ready = true;
    return 0;
}

int mdp_watchdog_zephyr_feed(void)
{
    if (!wdt_ready || wdt_device == NULL || wdt_channel < 0) return -ENODEV;
    return wdt_feed(wdt_device, (int8_t)wdt_channel);
}

bool mdp_watchdog_zephyr_ready(void) { return wdt_ready; }
