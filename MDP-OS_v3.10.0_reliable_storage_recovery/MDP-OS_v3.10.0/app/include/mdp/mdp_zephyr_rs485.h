#ifndef MDP_ZEPHYR_RS485_H_
#define MDP_ZEPHYR_RS485_H_
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include "mdp/mdp_comm.h"
#ifdef __cplusplus
extern "C" {
#endif
struct mdp_zephyr_rs485_context {
    const struct device *uart;
    struct gpio_dt_spec driver_enable;
    uint32_t pre_tx_delay_us;
    uint32_t post_tx_delay_us;
    bool running;
};
int mdp_zephyr_rs485_register(struct mdp_zephyr_rs485_context *context,
                              const struct device *uart,
                              const struct gpio_dt_spec *driver_enable,
                              uint32_t pre_tx_delay_us,
                              uint32_t post_tx_delay_us,
                              const char *name, uint8_t *link_id);
#ifdef __cplusplus
}
#endif
#endif
