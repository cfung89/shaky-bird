#ifndef __LOGIC_H
#define __LOGIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define MAX_PIPES

typedef struct {
    int16_t x;
    int16_t y;
} game_position_t;

typedef struct {
    game_position_t position;
} game_object_t;

typedef struct {
} pipe_t;

typedef struct {

} game_state_t;

void game_loop_start(void);

#ifdef __cplusplus
}
#endif
#endif
