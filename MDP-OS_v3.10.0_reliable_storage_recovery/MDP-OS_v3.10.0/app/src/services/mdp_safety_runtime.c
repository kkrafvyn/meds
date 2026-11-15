#include <errno.h>
#include <stdbool.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#if DT_HAS_ALIAS(mdp_fallback_alarm)
#include <zephyr/drivers/gpio.h>
#include "mdp/mdp_alarm_supervisor_gpio.h"
#endif

#include "mdp/mdp_alarm.h"
#include "mdp/mdp_alarm_supervisor.h"
#include "mdp/mdp_safety.h"
#include "mdp/mdp_safety_runtime.h"
#include "mdp/mdp_watchdog_zephyr.h"

LOG_MODULE_REGISTER(mdp_safety_runtime, LOG_LEVEL_INF);

#define MDP_SAFETY_MAIN_TASK_ID       1U
#define MDP_SAFETY_MAIN_TASK_DEADLINE_MS CONFIG_MDP_SAFETY_MAIN_HEARTBEAT_MS
#define MDP_SAFETY_SUPERVISOR_TIMEOUT_MS CONFIG_MDP_SAFETY_MAIN_HEARTBEAT_MS
#define MDP_SAFETY_POLL_INTERVAL_MS   CONFIG_MDP_SAFETY_RUNTIME_POLL_MS
#define MDP_SAFETY_WATCHDOG_TIMEOUT_MS CONFIG_MDP_SAFETY_WATCHDOG_TIMEOUT_MS
#define MDP_SAFETY_THREAD_STACK_SIZE  2048U
#define MDP_SAFETY_THREAD_PRIORITY   K_PRIO_PREEMPT(4)

K_THREAD_STACK_DEFINE(safety_runtime_stack, MDP_SAFETY_THREAD_STACK_SIZE);
static struct k_thread safety_runtime_thread;
static bool runtime_initialized;
static bool alarm_supervisor_ready;

#if DT_HAS_ALIAS(mdp_fallback_alarm)
static struct mdp_alarm_supervisor_gpio fallback_gpio;
static const struct gpio_dt_spec fallback_output =
    GPIO_DT_SPEC_GET(DT_ALIAS(mdp_fallback_alarm), gpios);
#if DT_HAS_ALIAS(mdp_alarm_feedback)
static const struct gpio_dt_spec feedback_input =
    GPIO_DT_SPEC_GET(DT_ALIAS(mdp_alarm_feedback), gpios);
#define MDP_HAS_ALARM_FEEDBACK 1
#else
#define MDP_HAS_ALARM_FEEDBACK 0
#endif
#endif

#if DT_HAS_ALIAS(watchdog0)
static const struct device *const watchdog_device =
    DEVICE_DT_GET(DT_ALIAS(watchdog0));
#define MDP_HAS_WATCHDOG_ALIAS 1
#else
#define MDP_HAS_WATCHDOG_ALIAS 0
#endif

static void safety_runtime_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    while (true) {
        const uint64_t now_ms = (uint64_t)k_uptime_get();
        (void)mdp_alarm_poll(now_ms);

        if (alarm_supervisor_ready) {
            const int alarm_rc = mdp_alarm_supervisor_poll(
                now_ms, mdp_alarm_output_error_get());
            if (alarm_rc != 0 && alarm_rc != -EALREADY && alarm_rc != -EHOSTDOWN) {
                LOG_ERR("Alarm supervisor poll failed: %d", alarm_rc);
            }
        }

        if (mdp_watchdog_zephyr_ready()) {
            const int feed_rc = mdp_safety_check_and_feed_watchdog(now_ms);
            if (feed_rc != 0 && feed_rc != -ETIMEDOUT) {
                LOG_ERR("Watchdog feed withheld/failed: %d", feed_rc);
            }
        }
        k_msleep(MDP_SAFETY_POLL_INTERVAL_MS);
    }
}

int mdp_safety_runtime_application_heartbeat(void)
{
    const uint64_t now_ms = (uint64_t)k_uptime_get();
    const int safety_rc = mdp_safety_heartbeat(MDP_SAFETY_MAIN_TASK_ID, now_ms);
    if (safety_rc != 0) return safety_rc;
    if (alarm_supervisor_ready) {
        return mdp_alarm_supervisor_heartbeat(now_ms);
    }
    return 0;
}

int mdp_safety_runtime_init(void)
{
    int rc;
    const struct mdp_safety_task_definition main_task = {
        .id = MDP_SAFETY_MAIN_TASK_ID,
        .name = "application-main-loop",
        .heartbeat_deadline_ms = MDP_SAFETY_MAIN_TASK_DEADLINE_MS,
        .required = true,
    };

    if (runtime_initialized) return -EALREADY;

    rc = mdp_safety_init();
    if (rc != 0) return rc;
    rc = mdp_safety_register_task(&main_task);
    if (rc != 0) return rc;

#if DT_HAS_ALIAS(mdp_fallback_alarm)
#if MDP_HAS_ALARM_FEEDBACK
    rc = mdp_alarm_supervisor_gpio_init(&fallback_gpio, &fallback_output,
                                        &feedback_input);
#else
    rc = mdp_alarm_supervisor_gpio_init(&fallback_gpio, &fallback_output, NULL);
#endif
    if (rc == 0) {
        rc = mdp_alarm_supervisor_init(mdp_alarm_supervisor_gpio_get_ops(),
                                       &fallback_gpio,
                                       MDP_SAFETY_SUPERVISOR_TIMEOUT_MS);
        if (rc == 0) {
            alarm_supervisor_ready = true;
            LOG_INF("Fallback alarm supervisor initialized from Devicetree alias");
        }
    }
    if (rc != 0) {
        LOG_ERR("Fallback alarm path unavailable: %d", rc);
    }
#else
    LOG_WRN("No mdp-fallback-alarm Devicetree alias; secondary alarm supervisor disabled");
#endif

#if MDP_HAS_WATCHDOG_ALIAS
    rc = mdp_watchdog_zephyr_start(watchdog_device,
                                   MDP_SAFETY_WATCHDOG_TIMEOUT_MS);
    if (rc == 0) {
        LOG_INF("Hardware watchdog started; feeding requires healthy main-loop heartbeat");
    } else {
        LOG_ERR("Hardware watchdog could not start: %d", rc);
    }
#else
    LOG_WRN("No watchdog0 Devicetree alias; hardware watchdog is not bound");
#endif

    rc = mdp_safety_runtime_application_heartbeat();
    if (rc != 0) return rc;

    k_thread_create(&safety_runtime_thread, safety_runtime_stack,
                    K_THREAD_STACK_SIZEOF(safety_runtime_stack),
                    safety_runtime_entry, NULL, NULL, NULL,
                    MDP_SAFETY_THREAD_PRIORITY, 0, K_NO_WAIT);
    (void)k_thread_name_set(&safety_runtime_thread, "mdp-safety-supervisor");
    runtime_initialized = true;
    return 0;
}
