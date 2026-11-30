#include <main.h>
#include <cmsis_os.h>
#include <string.h>
#include <stdbool.h>

#include "display.h"
#include "game_logic.h"
#include "audio.h"
#include "sensor.h"
#include "stm32l4xx_hal_gpio.h"

#define PIPE_START_X 110
#define PIPE_WIDTH 6
#define PIPE_GAP_HEIGHT 13
#define PIPE_GAP_Y_LOW 12
#define PIPE_GAP_Y_HIGH 20
#define PIPE_SPAWN_INTERVAL_TICKS 25
#define BIRD_START_X 20
#define BIRD_START_Y 20
#define BIRD_FALL_SPEED 0.5f
#define BIRD_FLAP_DISTANCE 4

static void _start_new_game(void);
static void _handle_flick(void);
static void _update_pipes(void);
static void _update_bird(void);
static bool _has_collision(void);

static game_state_t game_state = {0};

// TODO: should be in game_state_t, but we should be removing this for
// randomized pipes in the future
static bool use_low_gap = true;

// putting the timer for jumping here instead of gamestate since no other thread
// requires this knowledge
const static int jump_sound_timer = 1;
static int jump_sound_remaining = jump_sound_timer;

// limit to how fast user can make the bird jump
const static int jump_limit = 2; // in frames
static int jump_limit_remaining = jump_limit;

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
                    _start_new_game();
                    game_state.mode = GAME_MODE_PLAYING;
                }
            } else {
                continue;
            }
        } else {
            is_pressed = false;
        }

        if (game_state.mode == GAME_MODE_PLAYING) {
            _handle_flick();
            _update_bird();
            _update_pipes();
            if (_has_collision()) {
                game_state.player.is_alive = false;
                game_state.mode = GAME_MODE_GAME_OVER;
                stop_all_sounds(); // stop playing sound
            }
        }
    }
}

void read_game_state(game_state_t *dest) {
    // TODO: mutex lock game state
    if (dest != NULL) { memcpy(dest, &game_state, sizeof(game_state)); }
    // TODO: mutex unlock games state
}

static uint8_t
next_gap_y(void) { //  alternate between 12 and 20 for pipe height
    uint8_t gap_y = use_low_gap ? PIPE_GAP_Y_LOW : PIPE_GAP_Y_HIGH;
    use_low_gap = !use_low_gap;
    return gap_y;
}

static void spawn_pipe(pipe_t *pipe, uint8_t gap_y) {
    if (pipe == NULL) { return; }

    pipe->x = PIPE_START_X;
    pipe->width = PIPE_WIDTH;
    pipe->gap_y = gap_y;
    pipe->gap_height = PIPE_GAP_HEIGHT;
    pipe->scored = false;
}

static void _start_new_game(void) {
    game_state.num_pipes = 0;
    game_state.score = 0;
    game_state.spawn_timer = 0;
    use_low_gap = true;

    game_state.player.x = BIRD_START_X;
    game_state.player.y = BIRD_START_Y;
    game_state.player.vy =
        BIRD_FALL_SPEED; // TODO: might need to make vy not constant to imitate
                         // better gravity logic
    game_state.player.is_alive = true;

    spawn_pipe(&game_state.pipes[0], next_gap_y());
    game_state.num_pipes = 1;
}

static void _move_pipes(void) {
    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        game_state.pipes[i].x--;
    }
}

static void _update_bird(void) { game_state.player.y += game_state.player.vy; }

static bool _has_collision(void) {
    int16_t bird_x = game_state.player.x;
    int16_t bird_y = (int16_t)game_state.player.y;

    if (bird_y <= 0 || bird_y >= DISPLAY_ROWS - 1) { return true; }

    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        const pipe_t *pipe = &game_state.pipes[i];
        bool within_pipe_width =
            bird_x >= pipe->x && bird_x < pipe->x + pipe->width;
        bool outside_pipe_gap =
            bird_y < pipe->gap_y || bird_y >= pipe->gap_y + pipe->gap_height;

        if (within_pipe_width && outside_pipe_gap) { return true; }
    }

    return false;
}

static void _handle_flick(void) {
    sensor_data_t sample;

    // handling jumping audio
    if (jump_sound_remaining <= 0) {
        jump_sound_remaining = jump_sound_timer;
        stop_all_sounds();
    } else {
        jump_sound_remaining--;
    }

    // check if bird is allowed to jump. if not, return
    if (jump_limit_remaining > 0) {
        jump_limit_remaining--;
        return;
    }

    while (sensor_queue != NULL &&
           xQueueReceive(sensor_queue, &sample, 0) == pdPASS) {
        if (detect_flick(sample.z)) {
            game_state.player.y -= BIRD_FLAP_DISTANCE;
            play_sound(JUMP);                  // play jump sound
            jump_limit_remaining = jump_limit; // start jump limit delay
        }
    }
}

static void _update_pipes(void) {
    _move_pipes();

    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        pipe_t *pipe = &game_state.pipes[i];
        if (!pipe->scored && pipe->x + pipe->width <= game_state.player.x) {
            pipe->scored = true;
            play_sound(PASS);
            game_state.score++;
        }
    }

    game_state.spawn_timer++;
    if (game_state.spawn_timer >= PIPE_SPAWN_INTERVAL_TICKS) {
        game_state.spawn_timer = 0;

        if (game_state.num_pipes < MAX_ACTIVE_PIPES) {
            spawn_pipe(&game_state.pipes[game_state.num_pipes], next_gap_y());
            game_state.num_pipes++;
        }
    }
}
