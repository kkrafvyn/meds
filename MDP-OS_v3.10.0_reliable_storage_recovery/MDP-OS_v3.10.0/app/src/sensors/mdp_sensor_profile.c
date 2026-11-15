#include <stddef.h>

#include <zephyr/logging/log.h>

#include "mdp/mdp_profile.h"
#include "mdp/mdp_sensor.h"

LOG_MODULE_REGISTER(mdp_sensor_profile, LOG_LEVEL_INF);

int mdp_sensor_profile_check(void)
{
    size_t count = 0U;
    const struct mdp_sensor_requirement *requirements =
        mdp_profile_sensor_requirements(&count);

    LOG_INF("Checking %u sensor requirements for %s",
            (unsigned int)count, mdp_profile_get()->product_id);
    return mdp_sensor_check_requirements(requirements, count);
}
