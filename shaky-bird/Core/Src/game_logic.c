#include <cmsis_os.h>

#include "game_logic.h"

void game_loop_start(void) {
    for (;;) {
        osDelay(100);
    }
}

void read_game_state(game_state_t *dest) {
    // mutex lock game state
    // copy global game state into dest
    // mutex unlock games state
}
