#ifndef LOGIC_H
#define LOGIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#define MAX_ACTIVE_PIPES 40

typedef enum {
    GAME_MODE_MENU = 0,
    GAME_MODE_PLAYING,
    GAME_MODE_PAUSED,
    GAME_MODE_GAME_OVER
} game_mode_t;

// Pair of bottom and top pipe
typedef struct {
    int16_t x;
    uint8_t gap_y;      // top row of the gap
    uint8_t gap_height; // height of the gap between the two pipes
    uint8_t width;
    bool scored;
} pipe_t;

typedef struct {
    uint8_t x; // fixed x position
    float y;
    float vy; // y velocity

    // hitbox dimensions
    uint8_t width;
    uint8_t height;

    bool is_alive;
} player_t;

typedef struct {
    game_mode_t mode;

    // game objects
    player_t player;
    pipe_t pipes[MAX_ACTIVE_PIPES];
    uint8_t num_pipes;

    uint16_t score;
    uint16_t high_score;

    uint32_t spawn_timer; // Ticks elapsed since last pipe spawn
} game_state_t;

void game_loop_start(void);
void read_game_state(game_state_t *dest);

#ifdef __cplusplus
}
#endif
#endif
