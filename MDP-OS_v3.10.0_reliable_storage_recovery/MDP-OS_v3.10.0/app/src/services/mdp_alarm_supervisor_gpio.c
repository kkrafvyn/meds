#include <errno.h>
#include <string.h>

#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>

#include "mdp/mdp_alarm_supervisor_gpio.h"

static int gpio_set_fallback(void *context, bool active,
                             enum mdp_alarm_supervisor_fault reason)
{
    struct mdp_alarm_supervisor_gpio *gpio = context;
    ARG_UNUSED(reason);
    if (gpio == NULL || !gpio->initialized) return -ENODEV;
    return gpio_pin_set_dt(&gpio->fallback_output, active ? 1 : 0);
}

static int gpio_feedback_ok(void *context, bool *ok)
{
    struct mdp_alarm_supervisor_gpio *gpio = context;
    int value;
    if (gpio == NULL || !gpio->initialized || ok == NULL) return -EINVAL;
    if (!gpio->has_feedback) { *ok = true; return 0; }
    value = gpio_pin_get_dt(&gpio->healthy_feedback);
    if (value < 0) return value;
    *ok = (value != 0);
    return 0;
}

static const struct mdp_alarm_supervisor_ops gpio_ops = {
    .set_fallback = gpio_set_fallback,
    .feedback_ok = gpio_feedback_ok,
};

int mdp_alarm_supervisor_gpio_init(
    struct mdp_alarm_supervisor_gpio *gpio,
    const struct gpio_dt_spec *fallback_output,
    const struct gpio_dt_spec *healthy_feedback)
{
    int rc;
    if (gpio == NULL || fallback_output == NULL || fallback_output->port == NULL) {
        return -EINVAL;
    }
    if (!gpio_is_ready_dt(fallback_output)) return -ENODEV;
    if (healthy_feedback != NULL &&
        (healthy_feedback->port == NULL || !gpio_is_ready_dt(healthy_feedback))) {
        return -ENODEV;
    }

    memset(gpio, 0, sizeof(*gpio));
    gpio->fallback_output = *fallback_output;
    if (healthy_feedback != NULL) {
        gpio->healthy_feedback = *healthy_feedback;
        gpio->has_feedback = true;
    }

    rc = gpio_pin_configure_dt(&gpio->fallback_output, GPIO_OUTPUT_INACTIVE);
    if (rc != 0) return rc;
    if (gpio->has_feedback) {
        rc = gpio_pin_configure_dt(&gpio->healthy_feedback, GPIO_INPUT);
        if (rc != 0) {
            (void)gpio_pin_configure_dt(&gpio->fallback_output, GPIO_INPUT);
            return rc;
        }
    }
    gpio->initialized = true;
    return 0;
}

const struct mdp_alarm_supervisor_ops *mdp_alarm_supervisor_gpio_get_ops(void)
{
    return &gpio_ops;
}
