#ifndef MDP_WATCHDOG_ZEPHYR_H_
#define MDP_WATCHDOG_ZEPHYR_H_
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/device.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Binds a real Zephyr watchdog device. The caller must only feed after the
 * independent safety supervisor reports all required tasks healthy. */
int mdp_watchdog_zephyr_start(const struct device *device, uint32_t timeout_ms);
int mdp_watchdog_zephyr_feed(void);
bool mdp_watchdog_zephyr_ready(void);
#ifdef __cplusplus
}
#endif
#endif
