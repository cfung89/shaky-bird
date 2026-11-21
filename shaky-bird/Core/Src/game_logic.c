#include <main.h>
#include <cmsis_os.h>
#include <string.h>

#include "game_logic.h"
#include "stm32l4xx_hal_gpio.h"

#define PIPE_START_X 110
#define PIPE_WIDTH 6
#define PIPE_GAP_HEIGHT 13
#define FIRST_PIPE_GAP_Y 12

static game_state_t game_state = {0};

static void spawn_pipe(pipe_t *pipe, uint8_t gap_y) {
    if (pipe == NULL) { return; }

    pipe->x = PIPE_START_X;
    pipe->width = PIPE_WIDTH;
    pipe->gap_y = gap_y;
    pipe->gap_height = PIPE_GAP_HEIGHT;
}

static void start_new_game(void) {
    game_state.num_pipes = 0;
    game_state.score = 0;
    game_state.spawn_timer = 0;

    spawn_pipe(&game_state.pipes[0], FIRST_PIPE_GAP_Y);
    game_state.num_pipes = 1;
}

static void move_pipes(void) {
    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        game_state.pipes[i].x--;
    }
}

void game_loop_start(void) {
    bool is_pressed = false;
    for (;;) {
        osDelay(100);

        GPIO_PinState button_status = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
        if (button_status == 0) {
            if (is_pressed == false) {
                is_pressed = true;
                if (game_state.mode == GAME_MODE_MENU ||
                    game_state.mode == GAME_MODE_GAME_OVER) {
                    start_new_game();
                    game_state.mode = GAME_MODE_PLAYING;
                }
            } else {
                continue;

            }
        } else {
            is_pressed = false;
        }

        if (game_state.mode == GAME_MODE_PLAYING) { move_pipes(); }
    }
}

void read_game_state(game_state_t *dest) {
    // mutex lock game state
    // copy global game state into dest
    if (dest != NULL) { memcpy(dest, &game_state, sizeof(game_state)); }
    // mutex unlock games state
}
