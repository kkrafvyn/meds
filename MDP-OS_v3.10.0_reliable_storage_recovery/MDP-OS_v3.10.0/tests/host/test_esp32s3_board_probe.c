#include <assert.h>
#include <stdio.h>

#include <zephyr/device.h>
#include "mdp/mdp_board.h"

struct device test_dt_device = { .ready = true };

int main(void)
{
    struct mdp_board_status status;

    assert(mdp_board_init() == 0);
    assert(mdp_board_get_status(&status) == 0);
    assert(mdp_board_status_is_present(&status, MDP_BOARD_RESOURCE_CONSOLE));
    assert(mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_CONSOLE));
    assert(mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_GPIO0));
    assert(mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_GPIO1));
    assert(mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_I2C0));
    assert(mdp_board_get_status(NULL) != 0);

    puts("Generic Zephyr board-probe host adapter test passed (stubbed Device Tree/devices)");
    return 0;
}
