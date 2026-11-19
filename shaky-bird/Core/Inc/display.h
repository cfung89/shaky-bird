#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stm32l4xx_hal_uart.h>
#include <stdint.h>

#include "utils.h"

// Period value, in ms, for TIM2.
#define TIMER2_PERIOD 100

// Max length of data to send through async USART2.
#define MAX_UART_MSG_LEN 50

typedef struct {
    UART_HandleTypeDef *bus;

    // Terminal dimensions
    uint16_t rows;
    uint16_t cols;
} display_t;

/* ANSI escape codes */
#define _DISPLAY_PREFIX "\033"

// Built-in
#define DISPLAY_CLEAR _DISPLAY_PREFIX "[2J"
#define DISPLAY_CURSOR_TL _DISPLAY_PREFIX "[H"
#define DISPLAY_CURSOR_XY(line, col) _DISPLAY_PREFIX "[" line ";" col "H"
#define DISPLAY_CURSOR_UP(num_lines) _DISPLAY_PREFIX "[" num_lines "A"

// Shortcuts
#define DISPLAY_FULL_CLEAR DISPLAY_CLEAR DISPLAY_CURSOR_TL

/* Display functions*/
void display_start(UART_HandleTypeDef *huart);
sb_error_t _display_menu();
sb_error_t _display_gameplay();
sb_error_t _display_gameover();
sb_error_t _display_string(const char *str, uint16_t len, uint16_t position);
sb_error_t _display_char(char c, uint16_t position);
sb_error_t _draw(const char *cmd);

#ifdef __cplusplus
}
#endif
#endif
