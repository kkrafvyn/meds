#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "mdp/mdp_board.h"

static void test_empty_status_fails_core_check(void)
{
    struct mdp_board_status status;

    mdp_board_status_reset(&status);
    assert(status.present_mask == 0U);
    assert(status.ready_mask == 0U);
    assert(mdp_board_status_validate_core(&status) == -ENODEV);
}

static void test_console_is_required_but_gpio_is_optional(void)
{
    struct mdp_board_status status;

    mdp_board_status_reset(&status);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_GPIO0, true, true);
    assert(mdp_board_status_validate_core(&status) == -ENODEV);

    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_CONSOLE, true, false);
    assert(mdp_board_status_validate_core(&status) == -EIO);

    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_CONSOLE, true, true);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_GPIO0, true, false);
    assert(mdp_board_status_is_present(&status, MDP_BOARD_RESOURCE_GPIO0));
    assert(!mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_GPIO0));
    assert(mdp_board_status_validate_core(&status) == 0);
}

static void test_optional_i2c_does_not_block_core(void)
{
    struct mdp_board_status status;

    mdp_board_status_reset(&status);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_CONSOLE, true, true);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_GPIO0, true, true);

    assert(mdp_board_status_validate_core(&status) == 0);
    assert(!mdp_board_status_is_present(&status, MDP_BOARD_RESOURCE_I2C0));

    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_I2C0, true, true);
    assert(mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_I2C0));
}

static void test_absent_resource_clears_readiness(void)
{
    struct mdp_board_status status;

    mdp_board_status_reset(&status);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_I2C0, true, true);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_I2C0, false, false);

    assert(!mdp_board_status_is_present(&status, MDP_BOARD_RESOURCE_I2C0));
    assert(!mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_I2C0));
}

static void test_null_and_invalid_inputs_are_safe(void)
{
    struct mdp_board_status status;

    mdp_board_status_reset(NULL);
    assert(mdp_board_status_validate_core(NULL) == -EINVAL);
    assert(!mdp_board_status_is_ready(NULL, MDP_BOARD_RESOURCE_GPIO0));

    mdp_board_status_reset(&status);
    mdp_board_status_set(&status, MDP_BOARD_RESOURCE_COUNT, true, true);
    assert(status.present_mask == 0U);
    assert(!mdp_board_status_is_ready(&status, MDP_BOARD_RESOURCE_COUNT));
    assert(mdp_board_resource_name(MDP_BOARD_RESOURCE_I2C0)[0] == 'i');
    assert(mdp_board_resource_name(MDP_BOARD_RESOURCE_COUNT)[0] == 'u');
}

int main(void)
{
    test_empty_status_fails_core_check();
    test_console_is_required_but_gpio_is_optional();
    test_optional_i2c_does_not_block_core();
    test_absent_resource_clears_readiness();
    test_null_and_invalid_inputs_are_safe();

    puts("Board status tests passed");
    return 0;
}
