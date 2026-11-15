#include <errno.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include "mdp/mdp_alarm_gpio.h"

static int gpio_visual(void *ctx, bool active, enum mdp_alarm_priority priority)
{
    ARG_UNUSED(priority);
    struct mdp_alarm_gpio_outputs *o = ctx;
    if (o == NULL || !o->initialized) return -ENODEV;
    return gpio_pin_set_dt(&o->visual, active ? 1 : 0);
}
static int gpio_audible(void *ctx, bool active)
{
    struct mdp_alarm_gpio_outputs *o = ctx;
    if (o == NULL || !o->initialized) return -ENODEV;
    return gpio_pin_set_dt(&o->audible, active ? 1 : 0);
}
static const struct mdp_alarm_output_ops ops = {
    .set_visual = gpio_visual, .set_audible = gpio_audible
};
int mdp_alarm_gpio_init(struct mdp_alarm_gpio_outputs *o,
                        const struct gpio_dt_spec *visual,
                        const struct gpio_dt_spec *audible)
{
    if (o == NULL || visual == NULL || audible == NULL ||
        visual->port == NULL || audible->port == NULL) return -EINVAL;
    if (!gpio_is_ready_dt(visual) || !gpio_is_ready_dt(audible)) return -ENODEV;
    memset(o, 0, sizeof(*o));
    o->visual = *visual;
    o->audible = *audible;
    int rc = gpio_pin_configure_dt(&o->visual, GPIO_OUTPUT_INACTIVE);
    if (rc != 0) return rc;
    rc = gpio_pin_configure_dt(&o->audible, GPIO_OUTPUT_INACTIVE);
    if (rc != 0) {
        (void)gpio_pin_configure_dt(&o->visual, GPIO_INPUT);
        return rc;
    }
    o->initialized = true;
    return 0;
}
const struct mdp_alarm_output_ops *mdp_alarm_gpio_get_ops(void) { return &ops; }
