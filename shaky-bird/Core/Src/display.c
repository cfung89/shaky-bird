#include <main.h>
#include <cmsis_os.h>
#include <stm32l4xx_hal_uart.h>
#include <string.h>
#include <stdint.h>

#include "display.h"
#include "game_logic.h"
#include "utils.h"

static display_t display = {0};
static game_state_t gs = {0};

void display_start(UART_HandleTypeDef *huart) {
    display.bus = huart;
    game_mode_t prev_mode = (game_mode_t)-1;
    sb_error_t err = SB_OK;

    read_game_state(&gs);
    _draw(DISPLAY_FULL_CLEAR);
    _display_menu();
    prev_mode = gs.mode;

    for (;;) {
        if (gs.mode == GAME_MODE_PLAYING) {
            osDelay(16);
        } else {
            osDelay(100);
        }

        read_game_state(&gs);

        bool mode_changed = (gs.mode != prev_mode);
        if (!mode_changed && gs.mode != GAME_MODE_PLAYING) { continue; }
        if (mode_changed) { _draw(DISPLAY_FULL_CLEAR); }

        switch (gs.mode) {
        case GAME_MODE_MENU:
            err = _display_menu();
            break;
        case GAME_MODE_PLAYING:
            err = _display_gameplay();
            break;
        case GAME_MODE_GAME_OVER:
            err = _display_gameover();
            break;
        default:
            err = SB_DISPLAY_ERROR;
            break;
        }

        if (err != SB_OK) {
            error_callback(err);
            err = SB_OK;
        }
        prev_mode = gs.mode;
    }
}

sb_error_t _display_menu();
sb_error_t _display_gameplay();
sb_error_t _display_gameover();
sb_error_t _display_string(const char *str, uint16_t len, uint16_t position);
sb_error_t _display_char(char c, uint16_t position);

sb_error_t _draw(const char *cmd) {
    if (cmd == NULL) { return SB_DISPLAY_ERROR; }

    uint16_t len = (uint16_t)strnlen(cmd, MAX_UART_MSG_LEN);
    if (len == 0) { return SB_OK; }

    HAL_StatusTypeDef status =
        HAL_UART_Transmit(display.bus, (const uint8_t *)cmd, len, 50);

    return (status == HAL_OK) ? SB_OK : SB_DISPLAY_ERROR;
}
