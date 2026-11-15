#ifndef MDP_ALARM_SUPERVISOR_GPIO_H_
#define MDP_ALARM_SUPERVISOR_GPIO_H_

#include <stdbool.h>
#include <zephyr/drivers/gpio.h>
#include "mdp/mdp_alarm_supervisor.h"

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_alarm_supervisor_gpio {
    struct gpio_dt_spec fallback_output;
    struct gpio_dt_spec healthy_feedback;
    bool has_feedback;
    bool initialized;
};

/* healthy_feedback may be NULL when the hardware has no physical readback. */
int mdp_alarm_supervisor_gpio_init(
    struct mdp_alarm_supervisor_gpio *gpio,
    const struct gpio_dt_spec *fallback_output,
    const struct gpio_dt_spec *healthy_feedback);
const struct mdp_alarm_supervisor_ops *mdp_alarm_supervisor_gpio_get_ops(void);

#ifdef __cplusplus
}
#endif
#endif /* MDP_ALARM_SUPERVISOR_GPIO_H_ */
