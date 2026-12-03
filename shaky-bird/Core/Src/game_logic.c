#include <main.h>
#include <cmsis_os.h>
#include <stm32l4xx_hal_gpio.h>
#include "task.h"

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#include "game_logic.h"
#include "audio.h"
#include "sensor.h"
#include "utils.h"

#define PIPE_START_X 110
#define PIPE_WIDTH 8
#define PIPE_GAP_HEIGHT_MIN 10
#define PIPE_GAP_HEIGHT_MAX 15
#define PIPE_GAP_Y_MIN 12
#define PIPE_GAP_Y_MAX 20
#define PIPE_SPAWN_INTERVAL_TICKS 35

#define BIRD_START_X 20
#define BIRD_START_Y 20
#define BIRD_FALL_SPEED 0.8f
#define BIRD_FLAP_VELOCITY -20.0f
#define BIRD_GRAVITY_UP 50.0f
#define BIRD_GRAVITY_DOWN 38.0f
#define BIRD_MAX_FALL_SPEED 20.0f

#define ARENA_TOP_MARGIN 2 // Rows below top border
#define ARENA_BOTTOM_MARGIN 2

#define MILLISECONDS_PER_FRAME 16

static void start_new_game(void);
static void handle_flick(void);
static void update_pipes(void);
static void update_bird(void);
static bool has_collision(void);
static void move_pipes(void);
static uint8_t get_random(uint8_t min, uint8_t max);
static void spawn_pipe(pipe_t *pipe);

static game_state_t game_state = {0};

// framerate and physics tick separation
float delta_time = 0.0f;
float last_frame = 0.0f;
float accumulator = 0.0f;
const float dt = 0.08f;

void game_loop_start(void) {
    for (;;) {
        osDelay(MILLISECONDS_PER_FRAME);

        // non blocking check
        if (ulTaskNotifyTake(pdTRUE, 0) > 0) {
            if (osMutexWait(game_state_mutexHandle, 100) != osOK) { continue; }
            switch (game_state.mode) {
            case GAME_MODE_MENU:
            case GAME_MODE_GAME_OVER:
                start_new_game();
                game_state.mode = GAME_MODE_PLAYING;
                break;
            case GAME_MODE_PLAYING:
                game_state.mode = GAME_MODE_PAUSED;
                break;
            case GAME_MODE_PAUSED:
                game_state.mode = GAME_MODE_PLAYING;
                break;
            default:
                error_callback(SB_ERROR);
                game_state.mode = GAME_MODE_MENU;
            }
            osMutexRelease(game_state_mutexHandle);
        }

        if (game_state.mode == GAME_MODE_PLAYING) {
            float current_frame = HAL_GetTick() / 1000.0f;
            delta_time = current_frame - last_frame;
            last_frame = current_frame;
            if (delta_time > 0.25f) { delta_time = 0.25f; }
            accumulator += delta_time;

            // main physics update
            while (accumulator >= dt) {
                handle_flick();
                if (osMutexWait(game_state_mutexHandle, 100) != osOK) {
                    continue;
                }
                update_bird();
                update_pipes();
                if (has_collision()) {
                    game_state.player.is_alive = false;
                    game_state.mode = GAME_MODE_GAME_OVER;
                }
                accumulator -= dt;
                osMutexRelease(game_state_mutexHandle);
            }
        }
    }
}

void read_game_state(game_state_t *dest) {
    osMutexWait(game_state_mutexHandle, 100);
    if (dest != NULL) { memcpy(dest, &game_state, sizeof(game_state)); }
    osMutexRelease(game_state_mutexHandle);
}

static uint8_t get_random(uint8_t min, uint8_t max) {
    return min + (rand() % (max - min + 1U));
}

static void spawn_pipe(pipe_t *pipe) {
    if (pipe == NULL) { return; }

    pipe->x = PIPE_START_X;
    pipe->width = PIPE_WIDTH;
    pipe->scored = false;

    pipe->gap_height = get_random(PIPE_GAP_HEIGHT_MIN, PIPE_GAP_HEIGHT_MAX);

    // Max allowable gap_y so opening never clips past the floor
    uint8_t max_gap_y =
        (DISPLAY_ROWS - 1) - pipe->gap_height - ARENA_BOTTOM_MARGIN;
    uint8_t min_gap_y = ARENA_TOP_MARGIN + 1;
    pipe->gap_y = get_random(min_gap_y, max_gap_y);
}

static void start_new_game(void) {
    srand(HAL_GetTick());
    osMutexWait(game_state_mutexHandle, 100);
    game_state.num_pipes = 0;
    game_state.score = 0;
    game_state.spawn_timer = 0;

    game_state.player.x = BIRD_START_X;
    game_state.player.y = BIRD_START_Y;
    game_state.player.vy = BIRD_FALL_SPEED;
    game_state.player.is_alive = true;

    spawn_pipe(&game_state.pipes[0]);
    game_state.num_pipes = 1;
    osMutexRelease(game_state_mutexHandle);

    last_frame = HAL_GetTick() / 1000.0f;
    accumulator = 0.0;
}

static void update_bird(void) {
    float active_gravity =
        (game_state.player.vy < 0.0f) ? BIRD_GRAVITY_UP : BIRD_GRAVITY_DOWN;
    game_state.player.vy += active_gravity * dt;
    if (game_state.player.vy > BIRD_MAX_FALL_SPEED) {
        game_state.player.vy = BIRD_MAX_FALL_SPEED;
    }
    game_state.player.y += game_state.player.vy * (float)dt;
}

static bool has_collision(void) {
    int16_t bird_x_left = game_state.player.x + 1; // tail is not in hitbox
    int16_t bird_x_right = bird_x_left + (BIRD_WIDTH - 1) - 1;

    int16_t bird_y_top = (int16_t)game_state.player.y;
    int16_t bird_y_bottom = bird_y_top + BIRD_HEIGHT - 1;

    if (bird_y_top <= 0 || bird_y_bottom >= DISPLAY_ROWS - 1) { return true; }

    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        const pipe_t *pipe = &game_state.pipes[i];
        int16_t pipe_x_left = pipe->x;
        int16_t pipe_x_right = pipe->x + pipe->width - 1;

        bool horizontal_overlap =
            (bird_x_right >= pipe_x_left) && (bird_x_left <= pipe_x_right);
        if (!horizontal_overlap) { continue; }

        bool hit_top = (bird_y_top < pipe->gap_y);
        bool hit_bottom = (bird_y_bottom >= pipe->gap_y + pipe->gap_height);

        if (hit_top || hit_bottom) { return true; }
    }
    return false;
}

static void handle_flick(void) {
    sensor_data_t sample;
    bool flapped = false;

    while (sensor_queue != NULL &&
           xQueueReceive(sensor_queue, &sample, 0) == pdPASS) {
        // Disallow multiple flaps
        if (!flapped && detect_flick(sample.z)) { flapped = true; }
    }
    if (flapped) {
        play_sound(AUDIO_JUMP); // play jump sound
        osMutexWait(game_state_mutexHandle, 100);
        game_state.player.vy = BIRD_FLAP_VELOCITY;
        osMutexRelease(game_state_mutexHandle);
    }
}

static void move_pipes(void) {
    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        game_state.pipes[i].x--;
    }
}

static void update_pipes() {
    move_pipes();

    if (game_state.num_pipes > 0 &&
        (game_state.pipes[0].x + game_state.pipes[0].width <= 0)) {
        for (uint8_t i = 0; i < game_state.num_pipes - 1; i++) {
            game_state.pipes[i] = game_state.pipes[i + 1];
        }
        game_state.num_pipes--;
    }

    for (uint8_t i = 0; i < game_state.num_pipes; i++) {
        pipe_t *pipe = &game_state.pipes[i];
        if (!pipe->scored && pipe->x + pipe->width <= game_state.player.x) {
            play_sound(AUDIO_PASS);
            pipe->scored = true;
            game_state.score++;
            if (game_state.score > game_state.high_score) {
                game_state.high_score = game_state.score;
            }
        }
    }

    game_state.spawn_timer++;
    if (game_state.spawn_timer >= PIPE_SPAWN_INTERVAL_TICKS) {
        game_state.spawn_timer = 0;

        if (game_state.num_pipes < MAX_ACTIVE_PIPES) {
            spawn_pipe(&game_state.pipes[game_state.num_pipes]);
            game_state.num_pipes++;
        }
    }
}
