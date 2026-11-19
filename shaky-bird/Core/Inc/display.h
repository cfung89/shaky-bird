#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "utils.h"

// Period value, in ms, for TIM2.
#define TIMER2_PERIOD 100

// Max length of data to send through async USART2.
#define MAX_UART_MSG_LEN 50

/* ANSI escape codes */
#define DISPLAY_CLEAR "\033[2J"
#define DISPLAY_CURSOR_TL "\033[H"
#define DISPLAY_CURSOR_XY(line, col) "\033[" line ";" col "H"

/* Display functions*/
void display_start(void);
sb_error_t _display_menu();
sb_error_t _display_gameplay();
sb_error_t _display_gameover();
sb_error_t _display_string(const char*str, uint16_t len, uint16_t position);
sb_error_t _display_char(char c, uint16_t position);

#ifdef __cplusplus
}
#endif
#endif
