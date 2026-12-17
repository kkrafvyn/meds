#ifndef MDP_PRODUCT_RUNTIME_H_
#define MDP_PRODUCT_RUNTIME_H_
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "mdp/mdp_profile.h"
#include "mdp/mdp_ui.h"
#define MDP_PRODUCT_CONTRACT_SCHEMA 1U
#define MDP_PRODUCT_MAX_CAPABILITIES 32U
struct mdp_capability_requirement {
 const char *role; const char *unit; const char *driver_id;
 uint32_t minimum_rate_hz; uint32_t maximum_age_ms; uint16_t channels;
 bool calibration_required;
};
struct mdp_product_manifest {
 uint32_t schema; const char *id; const char *name; const char *revision; const char *board_id; const char *pipeline_id;
 enum mdp_intended_use_class use_class; enum mdp_ui_product_layout layout;
 const struct mdp_capability_requirement *requirements; size_t requirement_count;
 const struct mdp_sensor_requirement *legacy_requirements;
 const struct mdp_device_profile *profile;
 uint32_t minimum_ram_bytes; bool specifications_complete; bool independent_protection_required;
};
struct mdp_module_capability {
 char instance[32]; char role[48]; char unit[16]; char driver_id[32];
 uint32_t rate_hz; uint32_t age_ms; uint16_t channels;
 bool recognized; bool driver_ready; bool calibration_valid; bool simulated;
};
struct mdp_product_hardware {
 const char *board_id; uint32_t available_ram_bytes; bool resource_budget_verified;
 bool independent_protection_ready; bool alarm_outputs_ready; bool watchdog_ready; const struct mdp_module_capability *capabilities; size_t count;
};
enum mdp_product_block {
 MDP_PRODUCT_BLOCK_NONE=0, MDP_PRODUCT_BLOCK_SPECIFICATIONS=1U<<0,
 MDP_PRODUCT_BLOCK_BOARD=1U<<1, MDP_PRODUCT_BLOCK_MISSING=1U<<2,
 MDP_PRODUCT_BLOCK_DATA_CONTRACT=1U<<3, MDP_PRODUCT_BLOCK_CALIBRATION=1U<<4,
 MDP_PRODUCT_BLOCK_RESOURCES=1U<<5, MDP_PRODUCT_BLOCK_PROTECTION=1U<<6,
 MDP_PRODUCT_BLOCK_PIPELINE=1U<<7, MDP_PRODUCT_BLOCK_HEALTH=1U<<8,
 MDP_PRODUCT_BLOCK_RELEASE_EVIDENCE=1U<<9
};
struct mdp_product_resolution { uint32_t blocks; uint32_t missing_count; uint32_t matched_count; };
/* Thread-context lifecycle hooks. prepare must not enable acquisition/therapy;
 * hooks may not reenter the manager. abort must leave outputs quiescent. */
struct mdp_product_pipeline {
 int (*prepare)(const struct mdp_product_manifest *manifest);
 int (*commit)(const struct mdp_product_manifest *manifest);
 void (*abort)(void);
};
size_t mdp_product_manifest_count(void);
const struct mdp_product_manifest *mdp_product_manifest_at(size_t index);
const struct mdp_product_manifest *mdp_product_manifest_find(const char *id);
int mdp_product_resolve(const struct mdp_product_manifest *manifest,
 const struct mdp_product_hardware *hardware,struct mdp_product_resolution *result);
int mdp_product_bind_hardware(const char *board_id,uint32_t available_ram,bool measured,bool independent_protection);
int mdp_product_set_runtime_health(bool alarm_outputs_ready, bool watchdog_ready);
int mdp_product_publish_capability(const struct mdp_module_capability *capability);
int mdp_product_remove_capability(const char *instance);
int mdp_product_register_pipeline(const struct mdp_product_pipeline *pipeline);
int mdp_product_preview(const char *id,struct mdp_product_resolution *result);
int mdp_product_activate(const char *id,bool local_authorized);
/* Restore selected expectations only; never resume acquisition or therapy. */
int mdp_product_restore_selection(const char *id);
const struct mdp_device_profile *mdp_product_selected_profile(void);
const struct mdp_sensor_requirement *mdp_product_selected_requirements(size_t *count);
const struct mdp_product_manifest *mdp_product_selected_manifest(void);
bool mdp_product_engineering_ready(void);
int mdp_product_set_session_active(bool active);
void mdp_product_runtime_reset(void);
#if defined(MDP_TEST_PRODUCTS)
int mdp_product_test_add_manifest(const struct mdp_product_manifest *manifest);
#endif
#endif
