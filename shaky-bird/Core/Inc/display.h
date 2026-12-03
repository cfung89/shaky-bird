#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <main.h>
#include <stm32l4xx_hal_uart.h>
#include <stdint.h>

#include "utils.h"

// Period value, in ms, for TIM2.
#define TIMER2_PERIOD 2721

// Max length of data to send through async USART2.
#define MAX_UART_MSG_LEN 50

#define UART_TIMEOUT 50

typedef enum {
    COLOUR_INVALID = -1,
    COLOUR_TERM_DEFAULT = 0,
    COLOUR_BLACK,
    COLOUR_RED,
    COLOUR_GREEN,
    COLOUR_YELLOW,
    COLOUR_BLUE,
    COLOUR_MAGENTA,
    COLOUR_CYAN,
    COLOUR_WHITE,
    COLOUR_DEFAULT,
} colour_t;

typedef struct {
    uint8_t ch;  // Character
    colour_t fg; // foreground
    colour_t bg; // background
} cell_t;

typedef struct {
    UART_HandleTypeDef *bus;

    cell_t previous_frame[DISPLAY_ROWS][DISPLAY_COLS];
    cell_t current_frame[DISPLAY_ROWS][DISPLAY_COLS];

    uint16_t frame_start_row;
    uint16_t frame_start_col;

    // Terminal dimensions
    uint16_t term_rows;
    uint16_t term_cols;
} display_t;

#define LETTER_HEIGHT 5

#define ASSET_GAME_OVER_ROWS LETTER_HEIGHT
#define ASSET_GAME_OVER_COLS 74
extern const char *const ASSET_GAME_OVER[ASSET_GAME_OVER_ROWS];

#define ASSET_SHAKY_BIRD_ROWS LETTER_HEIGHT
#define ASSET_SHAKY_BIRD_COLS 80
extern const char *const ASSET_SHAKY_BIRD[ASSET_SHAKY_BIRD_ROWS];

#define ASSET_BIRD_ROWS BIRD_HEIGHT
#define ASSET_BIRD_COLS BIRD_WIDTH
extern const char *const ASSET_BIRD[ASSET_BIRD_ROWS];

#define ASSET_PAUSED_ROWS LETTER_HEIGHT
#define ASSET_PAUSED_COLS 48
extern const char *const ASSET_PAUSED[ASSET_PAUSED_ROWS];

#define DISPLAY_HIGH_SCORE_STR "HIGH  SCORE"
#define DISPLAY_HIGH_SCORE_LEN 11

#define DISPLAY_FINAL_SCORE_STR "FINAL  SCORE"
#define DISPLAY_FINAL_SCORE_LEN 12

#define DISPLAY_CURRENT_SCORE_STR "CURRENT  SCORE"
#define DISPLAY_CURRENT_SCORE_LEN 14

#define DISPLAY_PLAY_STR ">> PRESS THE BUTTON TO PLAY <<"
#define DISPLAY_PLAY_LEN 30

#define DISPLAY_PLAY_AGAIN_STR ">> PRESS THE BUTTON TO PLAY AGAIN <<"
#define DISPLAY_PLAY_AGAIN_LEN 36

#define DISPLAY_CONTINUE_STR ">> PRESS THE BUTTON TO CONTINUE <<"
#define DISPLAY_CONTINUE_LEN 34

#define DISPLAY_CONTROLS_STR "-- CONTROLS --"
#define DISPLAY_CONTROLS_LEN 14

#define DISPLAY_SHAKE_BOARD_STR "SHAKE BOARD   : FLAP BIRD"
#define DISPLAY_SHAKE_BOARD_LEN 25

#define DISPLAY_NEUTRAL_BOARD_STR "NEUTRAL BOARD : FALL"
#define DISPLAY_NEUTRAL_BOARD_LEN 20

/* ANSI escape codes */
#define DISPLAY_CLEAR "\033[2J\033[H\033[?25l"
#define DISPLAY_GET_TERM_SIZE "\033[999;999H\033[6n"
#define DISPLAY_GET_TERM_SIZE_LEN 20

/* Display functions */
void display_start(UART_HandleTypeDef *huart);

#ifdef __cplusplus
}
#endif
#endif
