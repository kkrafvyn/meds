#include <errno.h>
#include "mdp/mdp_ota_mcuboot.h"
#if defined(CONFIG_BOOTLOADER_MCUBOOT)
#include <zephyr/dfu/mcuboot.h>
int mdp_ota_request_test_upgrade(void) { return boot_request_upgrade(BOOT_UPGRADE_TEST); }
int mdp_ota_confirm_running_image(void) { return boot_write_img_confirmed(); }
bool mdp_ota_running_image_confirmed(void) { return boot_is_img_confirmed(); }
#else
int mdp_ota_request_test_upgrade(void) { return -ENOTSUP; }
int mdp_ota_confirm_running_image(void) { return -ENOTSUP; }
bool mdp_ota_running_image_confirmed(void) { return false; }
#endif
