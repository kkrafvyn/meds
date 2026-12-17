#include <zephyr/kernel.h>

#if defined(CONFIG_MDP_CONFIG_SHELL)
#include <errno.h>
#include <zephyr/shell/shell.h>

#include "mdp/mdp_sensor_discovery.h"
#include "mdp/mdp_setup.h"

static int cmd_sensor_scan(const struct shell *sh, size_t argc, char **argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

    int rc = mdp_sensor_discovery_scan_i2c();
    if (rc < 0) {
        shell_error(sh, "sensor discovery failed: %d", rc);
        return rc;
    }

    shell_print(sh, "MDP_JSON:{\"type\":\"sensor_scan\",\"count\":%d}", rc);
    for (size_t i = 0U; i < mdp_sensor_discovery_count(); ++i) {
        struct mdp_sensor_detection d;
        if (mdp_sensor_discovery_get(i, &d) != 0) {
            continue;
        }
        shell_print(sh,
            "MDP_JSON:{\"type\":\"sensor\",\"sensor_id\":%d,\"name\":\"%s\","
            "\"state\":\"%s\",\"bus\":\"%s\",\"address\":\"0x%02x\","
            "\"identity\":\"0x%02x\",\"driver_configured\":%s,\"error\":%d}",
            (int)d.sensor_id, d.sensor_name, mdp_sensor_detect_state_name(d.state),
            d.bus_name, d.address, d.identity_value,
            d.driver_configured ? "true" : "false", d.error_code);
    }
    shell_print(sh, "MDP_JSON:{\"type\":\"sensor_scan_end\"}");
    return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(mdp_sensor_subcmds,
    SHELL_CMD(scan, NULL, "Run allow-listed I2C sensor identity probes", cmd_sensor_scan),
    SHELL_SUBCMD_SET_END
);

/* Local serial service console only. Credentials are intentionally presented
 * to this physically attached operator, never to the general log or HTTP API. */
static int cmd_setup_open(const struct shell *sh, size_t argc, char **argv)
{
    ARG_UNUSED(argc); ARG_UNUSED(argv);
    int rc = mdp_setup_open(true, 300U);
    if (rc != 0) return rc;
    struct mdp_setup_secrets secrets;
    if (mdp_setup_get_local_secrets(&secrets) != 0) return -EACCES;
    shell_print(sh, "Local setup expires in 300 seconds. AP password: %s", secrets.ap_password);
    shell_print(sh, "Browser authorization code: %s", secrets.bearer);
    volatile uint8_t *p = (volatile uint8_t *)&secrets;
    for (size_t i = 0; i < sizeof(secrets); ++i) p[i] = 0;
    return mdp_setup_runtime_poll();
}
SHELL_STATIC_SUBCMD_SET_CREATE(mdp_subcmds,
    SHELL_CMD(setup_open, NULL, "Open a five-minute local setup session", cmd_setup_open),
    SHELL_CMD(sensor, &mdp_sensor_subcmds, "Sensor discovery and diagnostics", NULL),
    SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(mdp, &mdp_subcmds, "MDP-OS configuration and diagnostics", NULL);
#endif
