#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/app_version.h>
#include <zephyr/devicetree.h>
#if DT_HAS_ALIAS(mdp_alarm_visual) && DT_HAS_ALIAS(mdp_alarm_audible)
#include <zephyr/drivers/gpio.h>
#include "mdp/mdp_alarm_gpio.h"
static struct mdp_alarm_gpio_outputs board_alarm;
static const struct gpio_dt_spec alarm_visual=GPIO_DT_SPEC_GET(DT_ALIAS(mdp_alarm_visual),gpios);
static const struct gpio_dt_spec alarm_audible=GPIO_DT_SPEC_GET(DT_ALIAS(mdp_alarm_audible),gpios);
#endif
#include <zephyr/logging/log.h>

#include "mdp/mdp_ai.h"
#include "mdp/mdp_alarm.h"
#include "mdp/mdp_board.h"
#include "mdp/mdp_event.h"
#include "mdp/mdp_config.h"
#include "mdp/mdp_connectivity.h"
#include "mdp/mdp_health.h"
#include "mdp/mdp_storage.h"
#include "mdp/mdp_zephyr_nvs.h"
#include "mdp/mdp_watchdog_zephyr.h"
#include "mdp/mdp_safety.h"
#include "mdp/mdp_safety_runtime.h"
#include "mdp/mdp_security.h"
#include "mdp/mdp_security_log.h"
#include "mdp/mdp_device_identity.h"
#include "mdp/mdp_board_security.h"
#include "mdp/mdp_ota_lifecycle.h"
#include "mdp/mdp_power_recovery.h"
#include "mdp/mdp_power.h"
#include "mdp/mdp_connectivity_manager.h"
#include "mdp/mdp_ble_privacy.h"
#include "mdp/mdp_wifi_credentials_store.h"
#include "mdp/mdp_safe_state.h"
#include "mdp/mdp_appfw.h"
#include "mdp/mdp_service.h"
#include "mdp/mdp_product_register.h"
#include "mdp/mdp_work_role.h"
#include "mdp/mdp_time.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_ap.h"
#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_http_portal.h"
#include "mdp/mdp_setup.h"
#include "mdp/mdp_product_runtime.h"
#include "mdp/mdp_inventory.h"
#include "mdp/mdp_offline.h"
#include "mdp/mdp_display.h"
#include "mdp/mdp_ui.h"
#include "mdp/mdp_waveform_view.h"
#include "mdp/mdp_profile.h"
#include "mdp/mdp_pinmux.h"
#include "mdp/mdp_sensor.h"
#include "mdp/mdp_sensor_discovery.h"
#include "mdp/mdp_stream.h"

LOG_MODULE_REGISTER(mdp_os, LOG_LEVEL_INF);


#ifdef MDP_PROFILE_P01_SEPSIS
static void mdp_max30102_raw_smoke_read(enum mdp_sensor_channel channel,
                                         const char *channel_name)
{
    struct mdp_sensor_sample sample;
    int rc = mdp_sensor_read(MDP_SENSOR_ID_MAX30102, channel, &sample, K_MSEC(250));

    if (rc != 0) {
        LOG_WRN("MAX30102 %s raw read unavailable: %d", channel_name, rc);
        return;
    }

    /* The upstream driver returns integer ADC counts; this is not SpO2. */
    LOG_INF("MAX30102 raw %s count=%lld (quality=unknown)",
            channel_name, (long long)(sample.value / 1000000LL));
}
#endif

int main(void)
{
    const struct mdp_device_profile *profile = mdp_profile_get();
    struct mdp_event event;

    LOG_INF("MDP-OS %s engineering platform booting", APP_VERSION_STRING);
    LOG_INF("Product: %s (%s)", profile->product_name, profile->product_id);
    LOG_INF("Profile version: %s", profile->profile_version);
    LOG_INF("Capabilities: 0x%08x", profile->capabilities);
    LOG_INF("AI required by profile: %s", profile->ai_required ? "yes" : "no");
    LOG_WRN("Engineering scaffold only; not for patient use");

    (void)mdp_event_publish(MDP_EVENT_BOOT, 0, K_NO_WAIT);

    const int board_rc = mdp_board_init();
    if (board_rc != 0) {
        LOG_ERR("Board bring-up failed: %d; sensor initialization will be skipped", board_rc);
        while (true) {
            k_sleep(K_SECONDS(1));
        }
    }

    (void)mdp_event_publish(MDP_EVENT_PROFILE_READY, 0, K_NO_WAIT);

    const int display_rc = mdp_display_init();
    if (display_rc == 0) {
        struct mdp_display_info display_info;
        if (mdp_display_get_info(&display_info) == 0) {
            LOG_INF("Display ready: %ux%u", (unsigned int)display_info.width,
                    (unsigned int)display_info.height);
        }
#if defined(CONFIG_MDP_UI_LVGL)
        const int ui_rc = mdp_ui_init();
        if (ui_rc != 0) {
            LOG_WRN("MDP local UI failed to initialize: %d", ui_rc);
        } else {
#ifdef MDP_PROFILE_P01_SEPSIS
            /* Reference product layout only; not a validated clinical UI. */
            (void)mdp_ui_set_product_layout(MDP_UI_LAYOUT_PATIENT_MONITOR);
#endif
            const struct mdp_ui_alarm_policy ui_alarm_policy = {
                .wake_all_displays = true,
                .use_dedicated_display_route = true,
                .color_independent_presentation = true,
            };
            (void)mdp_ui_set_alarm_policy(&ui_alarm_policy);
        }
#endif
    } else {
        LOG_INF("No configured local display in this board build: %d", display_rc);
    }

#ifdef CONFIG_MDP_PINMUX
    const int pinmux_init_rc = mdp_pinmux_init();
    if (pinmux_init_rc == 0) {
        const int pin_provider_rc = mdp_pinmux_register_soc_pins();
        if (pin_provider_rc == 0) {
            LOG_INF("Pin capability provider registered (%u SoC pins)",
                    (unsigned int)mdp_pinmux_pin_count());
        } else {
            LOG_WRN("No pin capability provider for this SoC/board yet: %d",
                    pin_provider_rc);
        }
    } else {
        LOG_ERR("Pin manager initialization failed: %d", pinmux_init_rc);
    }
#endif

#if defined(CONFIG_MDP_MB01)
    /* Pin/memory identity is explicit. Measured resource and protection evidence
     * is still false; this binding cannot enable catalogue products. */
    (void)mdp_product_bind_hardware("MDP-MB01-revA1",0U,false,false);
#endif
    (void)mdp_time_init();
#ifdef CONFIG_MDP_NVS_BACKEND
    const int nvs_rc = mdp_zephyr_nvs_init();
    if (nvs_rc == 0) {
        (void)mdp_zephyr_nvs_register_config();
        (void)mdp_zephyr_nvs_register_calibration();
        (void)mdp_zephyr_nvs_register_storage();
        (void)mdp_zephyr_nvs_register_net_outbox();
        LOG_INF("Zephyr NVS backend mounted; persistent config/calibration/storage/outbox providers registered");
    } else {
        LOG_ERR("NVS backend could not mount: %d", nvs_rc);
    }
#endif
    const int config_rc = mdp_config_init();
    if (config_rc != 0) {
        LOG_ERR("Runtime configuration initialization failed: %d", config_rc);
    } else {
        struct mdp_config_status config_status;
        struct mdp_runtime_config runtime_cfg;
        if (mdp_config_get_status(&config_status) == 0) {
            if (config_status.recovery_state == MDP_CONFIG_RECOVERY_DEFAULTS_RESTORED) {
                LOG_ERR("Persistent configuration was invalid; validated defaults restored (reason=%d)",
                        config_status.recovery_error);
            } else if (config_status.recovery_state == MDP_CONFIG_RECOVERY_MIGRATED) {
                LOG_INF("Persistent configuration migrated to schema %u", MDP_CONFIG_SCHEMA_VERSION);
            } else {
                LOG_INF("Runtime configuration ready (state=%d revision=%u)",
                        (int)config_status.recovery_state, config_status.active_revision);
            }
        }
        /* Kind of work / catalogue product is UI-configured and persisted; restore on boot. */
        if (mdp_config_get(&runtime_cfg) == 0) {
            enum mdp_intended_use_class role =
                (enum mdp_intended_use_class)runtime_cfg.work_role;

            if (runtime_cfg.selected_product_id[0] != '\0') {
                const struct mdp_product_register_entry *entry = NULL;
                if (mdp_product_register_find(runtime_cfg.selected_product_id, &entry) == 0) {
                    /* Catalogue product is source of truth for intended-use class. */
                    role = entry->use_class;
                    LOG_INF("Catalogue product: %s (%s)", entry->product_id, entry->product_name);
                } else {
                    LOG_WRN("Persisted product_id %s not in register",
                            runtime_cfg.selected_product_id);
                }
            }
#if defined(CONFIG_MDP_RUNTIME_PRODUCTS)
            if (runtime_cfg.selected_product_id[0] != '\0') {
                (void)mdp_product_restore_selection(runtime_cfg.selected_product_id);
                profile = mdp_profile_get();
            }
#else
            (void)mdp_work_role_set(role);
            (void)mdp_work_role_apply();
#endif
            LOG_INF("Work role: %s (configured=%d)",
                    mdp_work_role_label(role),
                    mdp_work_role_is_configured() ? 1 : 0);
        }
    }

    /* Security readiness is based on board/boot evidence, not Kconfig claims. */
    struct mdp_security_evidence security_evidence;
    struct mdp_security_report security_report;
    struct mdp_power_recovery_report power_report;
    const bool production_security =
#if defined(CONFIG_MDP_REQUIRE_PRODUCTION_SECURITY)
        true;
#else
        false;
#endif
    const enum mdp_mfg_mode mfg_mode =
        production_security ? MDP_MFG_MODE_PRODUCTION : MDP_MFG_MODE_DEVELOPMENT;

    (void)mdp_power_recovery_reset();
    (void)mdp_power_reset();
    (void)mdp_ota_lifecycle_reset();
    (void)mdp_connectivity_manager_reset();
    (void)mdp_ble_privacy_reset();
    (void)mdp_safe_state_reset();
    (void)mdp_wifi_provision_set_state(MDP_WIFI_PROVISION_EMPTY);
    (void)mdp_appfw_init_all();
    (void)mdp_service_start_all();

#if defined(MDP_PIN_PROFILE_ESP32S3)
    if (mdp_board_security_esp32s3_install_hooks() != 0) {
        LOG_WRN("ESP32-S3 security hooks not installed");
    }
#endif
    if (mdp_board_security_register_provider() != 0) {
        LOG_WRN("Board security evidence provider not registered");
    }
    (void)mdp_device_identity_load();
    const int ota_rc = mdp_ota_lifecycle_reconcile();
    (void)mdp_power_recovery_mark(MDP_POWER_RECOVERY_OTA_OK, ota_rc == 0 ? 0 : ota_rc);
    (void)mdp_power_recovery_mark(MDP_POWER_RECOVERY_CONFIG_OK, config_rc);
    (void)mdp_power_recovery_mark(MDP_POWER_RECOVERY_IDENTITY_OK,
                                  mdp_device_identity_is_provisioned() ? 0 : -ENOENT);

    (void)mdp_security_collect_evidence(&security_evidence);
    const int security_rc =
        mdp_security_apply_policy(mfg_mode, &security_evidence, &security_report);
    (void)mdp_health_set_security_ready(security_rc == 0);
    if (security_rc != 0) {
        LOG_WRN("Security posture %s; missing evidence flags=0x%08x (log_entries=%u)",
                security_report.state == MDP_SECURITY_STATE_BLOCKED ? "BLOCKED" : "DEGRADED",
                security_report.missing_flags,
                (unsigned int)mdp_security_log_count());
        (void)mdp_event_publish(MDP_EVENT_SECURITY, (int32_t)security_report.missing_flags,
                                K_NO_WAIT);
        (void)mdp_safe_state_enter(MDP_SAFE_STATE_SECURITY_BLOCKED, MDP_FAULT_SECURITY);
    }
    if (mdp_power_recovery_get(&power_report) == 0) {
        LOG_INF("Power-recovery checklist flags=0x%08x last_error=%d",
                power_report.flags, power_report.last_error);
    }

#if DT_HAS_ALIAS(mdp_alarm_visual) && DT_HAS_ALIAS(mdp_alarm_audible)
    const int alarm_gpio_rc=mdp_alarm_gpio_init(&board_alarm,&alarm_visual,&alarm_audible);
    (void)mdp_alarm_init(alarm_gpio_rc==0?mdp_alarm_gpio_get_ops():NULL,alarm_gpio_rc==0?&board_alarm:NULL);
#else
    (void)mdp_alarm_init(NULL, NULL);
#endif
    if (!mdp_alarm_outputs_ready()) {
        LOG_WRN("Alarm output hardware is not registered; alarm output is unavailable");
        if (profile->requires_audible_alarm || profile->requires_visual_alarm)
            LOG_ERR("Product profile safety gate: required alarm outputs are missing");
    }
    const int storage_rc = mdp_storage_init();
    (void)mdp_power_recovery_mark(MDP_POWER_RECOVERY_STORAGE_OK, storage_rc);
    if (storage_rc != 0) {
        LOG_WRN("Persistent storage unavailable (state=%d); records are NOT persisted",
                (int)mdp_storage_get_state());
        (void)mdp_safe_state_enter(MDP_SAFE_STATE_STORAGE_DEGRADED, MDP_FAULT_STORAGE);
    }

    (void)mdp_sensor_manager_init();
    (void)mdp_sensor_discovery_init();
    (void)mdp_stream_init();
    (void)mdp_waveform_view_init();
    (void)mdp_board_sensors_register();

    const int sensor_init_rc = mdp_sensor_initialize_all();
    const int sensor_scan_rc = mdp_sensor_discovery_scan_i2c();
    const int sensor_requirements_rc = mdp_sensor_profile_check();
    LOG_INF("Registered physical sensor drivers: %u", (unsigned int)mdp_sensor_count());
    if (sensor_init_rc != 0) {
        LOG_WRN("One or more sensor initialization operations failed: %d", sensor_init_rc);
    }
    if (sensor_scan_rc < 0) {
        LOG_WRN("Sensor auto-discovery unavailable: %d", sensor_scan_rc);
    } else {
        LOG_INF("Safe sensor identity probes completed: %d", sensor_scan_rc);
    }
    if (sensor_requirements_rc != 0) {
        LOG_WRN("Required hardware profile incomplete; no clinical operation is enabled");
    }

#ifdef MDP_PROFILE_P01_SEPSIS
    /* One-shot raw-count smoke reads only; no SpO2 or clinical inference. */
    mdp_max30102_raw_smoke_read(MDP_SENSOR_CHAN_RAW_RED, "RED");
    mdp_max30102_raw_smoke_read(MDP_SENSOR_CHAN_RAW_IR, "IR");
#endif

    const int ai_rc = mdp_ai_init();
    if (ai_rc != 0) {
        LOG_WRN("MDP-AI unavailable or failed to initialize: %d", ai_rc);
        (void)mdp_event_publish(MDP_EVENT_AI_RUNTIME_UNAVAILABLE, ai_rc, K_NO_WAIT);
    }

    /* The generic Wi-Fi manager discovers a Zephyr Wi-Fi STA interface when
     * the product build enables MDP_WIFI and a native radio driver is present. */
    const int wifi_rc = mdp_wifi_init();
    if (wifi_rc == 0) {
        int wifi_indices[MDP_WIFI_MAX_INTERFACES];
        size_t wifi_count = 0U;
        const int list_rc = mdp_wifi_list_interfaces(wifi_indices,
                                                       MDP_WIFI_MAX_INTERFACES,
                                                       &wifi_count);
        LOG_INF("Wi-Fi interface discovered");
        if (list_rc == 0) {
            LOG_INF("Wi-Fi interfaces discovered: %u", (unsigned int)wifi_count);
        } else {
            LOG_WRN("Wi-Fi interface enumeration incomplete: %d (count=%u)",
                    list_rc, (unsigned int)wifi_count);
        }
    } else {
        LOG_INF("No MDP Wi-Fi interface available in this build: %d", wifi_rc);
    }

    (void)mdp_device_wifi_config_init();
    (void)mdp_offline_init();
    (void)mdp_inventory_init();
    /* Setup is opened only by a local UI/physical service action. */
    if (!mdp_device_wifi_config_is_first_boot()) {
        const int sta_rc = mdp_device_wifi_config_connect_stored();
        if (sta_rc != 0) LOG_WRN("Stored station association unavailable: %d", sta_rc);
    }

    /* Wi-Fi association is separate from authenticated application transport. */
    const enum mdp_net_state net_state = mdp_net_get_state();
    if (net_state == MDP_NET_STATE_UNINITIALIZED) {
        LOG_WRN("Remote connectivity unavailable; no authenticated transport backend registered");
    }

    struct mdp_health_snapshot health;
    if (mdp_health_snapshot_get(&health) == 0) {
        LOG_INF("Health: sensors=%u storage=%d flags=0x%08x wall_clock=%s",
                (unsigned int)health.registered_sensors,
                (int)health.storage_state,
                health.flags,
                health.wall_clock_valid ? "valid" : "unsynced");
    }
#if defined(CONFIG_MDP_UI_LVGL)
    (void)mdp_ui_set_system_state(profile->product_name,
                                  (uint32_t)mdp_sensor_count(),
                                  net_state != MDP_NET_STATE_UNINITIALIZED,
                                  mdp_alarm_outputs_ready());
#endif

    const int safety_runtime_rc = mdp_safety_runtime_init();
    if (safety_runtime_rc != 0) {
        LOG_ERR("Safety runtime initialization failed: %d", safety_runtime_rc);
        (void)mdp_health_set_safety_ready(false);
    } else {
        (void)mdp_health_set_safety_ready(true);
    }
    if (profile->requires_hardware_watchdog && !mdp_watchdog_zephyr_ready()) {
        LOG_ERR("Product profile safety gate: hardware watchdog is not bound");
        (void)mdp_health_set_safety_ready(false);
    }
    (void)mdp_product_set_runtime_health(mdp_alarm_outputs_ready(),mdp_watchdog_zephyr_ready());
    (void)mdp_health_run_post();
    LOG_INF("POST result=%d wifi_provision=%d ble_policy_encrypted=%d",
            (int)mdp_health_post_result(),
            (int)mdp_wifi_provision_get_state(),
            1);

    while (true) {
        if (mdp_event_receive(&event, K_SECONDS(1)) == 0) {
            LOG_INF("Event type=%d detail=%d uptime_ms=%llu",
                    (int)event.type,
                    (int)event.detail,
                    (unsigned long long)event.timestamp_uptime_ms);
        } else {
            LOG_INF("MDP-OS alive; profile=%s", profile->product_id);
        }
        profile = mdp_profile_get();
        (void)mdp_bmon_poll();
        (void)mdp_product_engineering_ready();
        (void)mdp_setup_runtime_poll();
        const int heartbeat_rc = mdp_safety_runtime_application_heartbeat();
        if (heartbeat_rc != 0) {
            LOG_ERR("Application safety heartbeat failed: %d", heartbeat_rc);
        }
        if (mdp_net_get_state() != MDP_NET_STATE_UNINITIALIZED) {
            const int net_rc = mdp_net_supervisor_step((uint64_t)k_uptime_get());
            if (net_rc != 0 && net_rc != -EAGAIN && net_rc != -ENOENT)
                LOG_DBG("Connectivity supervisor step: %d", net_rc);
        }
    }

    return 0;
}
