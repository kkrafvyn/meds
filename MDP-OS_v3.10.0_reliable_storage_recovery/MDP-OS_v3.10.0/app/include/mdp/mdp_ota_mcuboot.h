#ifndef MDP_OTA_MCUBOOT_H_
#define MDP_OTA_MCUBOOT_H_
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
/* These APIs only request/confirm MCUboot transitions. Image signature checks,
 * rollback counters, flash layout and transport are configured in the boot chain. */
int mdp_ota_request_test_upgrade(void);
int mdp_ota_confirm_running_image(void);
bool mdp_ota_running_image_confirmed(void);
#ifdef __cplusplus
}
#endif
#endif
