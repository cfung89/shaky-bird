#include <cmsis_os.h>

#include "display.h"
#include "game_logic.h"
#include "utils.h"

void display_start(void) {
    game_state_t gs = {0};
    read_game_state(&gs);
    game_mode_t prev_mode = gs.mode;
    sb_error_t err = SB_OK;
    for (;;) {
        prev_mode = gs.mode;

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
        }
        if (err != SB_OK) {
            error_callback(SB_DISPLAY_ERROR);
            err = SB_OK;
        }
        osDelay(100);
        read_game_state(&gs);
    }
}
