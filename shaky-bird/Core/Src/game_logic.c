#include <main.h>
#include <cmsis_os.h>
#include <string.h>

#include "game_logic.h"
#include "stm32l4xx_hal_gpio.h"

static game_state_t game_state = {0};

void game_loop_start(void) {
    bool is_pressed = 0;
    for (;;) {
        osDelay(100);

        GPIO_PinState button_status = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
        if (button_status == 0) {
            if (is_pressed == 0) {
                is_pressed = 1;
                game_state.mode =
                    (game_state.mode >= 2) ? 0 : game_state.mode + 1;
            } else {
                continue;
            }
        } else {
            is_pressed = 0;
        }
    }
}

void read_game_state(game_state_t *dest) {
    // mutex lock game state
    // copy global game state into dest
    memcpy(dest, &game_state, sizeof(game_state));
    // mutex unlock games state
}
