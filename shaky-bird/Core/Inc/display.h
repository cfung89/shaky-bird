#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <main.h>
#include <stm32l4xx_hal_uart.h>
#include <stdint.h>

// Period value, in ms, for TIM2.
#define TIMER2_PERIOD 100

// Max length of data to send through async USART2.
#define MAX_UART_MSG_LEN 50

#define UART_TIMEOUT 50

#define DISPLAY_COLS 120
#define DISPLAY_ROWS 40

typedef struct {
    UART_HandleTypeDef *bus;

    uint8_t previous_frame[DISPLAY_ROWS][DISPLAY_COLS];
    uint8_t current_frame[DISPLAY_ROWS][DISPLAY_COLS];

    // Terminal dimensions
    uint16_t term_rows;
    uint16_t term_cols;
} display_t;

#define ASSET_GAME_OVER_ROWS 5
#define ASSET_GAME_OVER_COLS 74
extern const char *const ASSET_GAME_OVER[ASSET_GAME_OVER_ROWS];

#define ASSET_SHAKY_BIRD_ROWS 5
#define ASSET_SHAKY_BIRD_COLS 80
extern const char *const ASSET_SHAKY_BIRD[ASSET_SHAKY_BIRD_ROWS];

#define ASSET_BIRD_ROWS 2
#define ASSET_BIRD_COLS 4
extern const char *const ASSET_BIRD[ASSET_BIRD_ROWS];

#define DISPLAY_HIGH_SCORE_STR "HIGH  SCORE"
#define DISPLAY_HIGH_SCORE_LEN 11

#define DISPLAY_FINAL_SCORE_STR "FINAL  SCORE"
#define DISPLAY_FINAL_SCORE_LEN 12

#define DISPLAY_PLAY_STR ">> PRESS THE BUTTON TO PLAY <<"
#define DISPLAY_PLAY_LEN 30

#define DISPLAY_PLAY_AGAIN_STR ">> PRESS THE BUTTON TO PLAY AGAIN <<"
#define DISPLAY_PLAY_AGAIN_LEN 36

#define DISPLAY_CONTROLS_STR "-- CONTROLS --"
#define DISPLAY_CONTROLS_LEN 14

#define DISPLAY_SHAKE_BOARD_STR "SHAKE BOARD   : FLAP BIRD"
#define DISPLAY_SHAKE_BOARD_LEN 25

#define DISPLAY_NEUTRAL_BOARD_STR "NEUTRAL BOARD : FALL"
#define DISPLAY_NEUTRAL_BOARD_LEN 20

/* ANSI escape codes */
#define DISPLAY_CLEAR "\033[2J\033[H\033[?25l"

/* Display functions */
void display_start(UART_HandleTypeDef * huart);

#ifdef __cplusplus
}
#endif
#endif
