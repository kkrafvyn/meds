#ifndef MDP_ALARM_GPIO_H_
#define MDP_ALARM_GPIO_H_
#include <zephyr/drivers/gpio.h>
#include "mdp/mdp_alarm.h"
#ifdef __cplusplus
extern "C" {
#endif
struct mdp_alarm_gpio_outputs {
    struct gpio_dt_spec visual;
    struct gpio_dt_spec audible;
    bool initialized;
};
int mdp_alarm_gpio_init(struct mdp_alarm_gpio_outputs *outputs,
                        const struct gpio_dt_spec *visual,
                        const struct gpio_dt_spec *audible);
const struct mdp_alarm_output_ops *mdp_alarm_gpio_get_ops(void);
#ifdef __cplusplus
}
#endif
#endif
