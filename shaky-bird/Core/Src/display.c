#include <main.h>
#include <cmsis_os.h>
#include <stdio.h>
#include <stm32l4xx_hal_uart.h>
#include <string.h>
#include <stdint.h>

#include "display.h"
#include "game_logic.h"
#include "stm32l4xx_hal_def.h"
#include "utils.h"

static sb_error_t _render();
static sb_error_t _render_cmd(const char *cmd);
static sb_error_t _draw_menu(void);
static sb_error_t _draw_gameplay(void);
static sb_error_t _draw_gameover(void);
static void _draw_border(void);
static void _draw_asset(const char *const *asset, uint16_t rows, uint16_t cols,
                        uint16_t start_row, uint16_t start_col);
static void _draw_string(const char *const str, uint16_t len,
                         uint16_t start_row, uint16_t start_col);
// static sb_error_t _terminal_get_size(uint16_t *rows_out, uint16_t *cols_out);

/* Global variable declarations */
static display_t display = {0};
static game_state_t game_state = {0};

// clang-format off
const char *const ASSET_GAME_OVER[ASSET_GAME_OVER_ROWS] = {
    " ######   #####  ###    ### #######       ######  ##    ## ####### ###### ",
    "##       ##   ## ####  #### ##           ##    ## ##    ## ##      ##   ##",
    "##   ### ####### ## #### ## #####        ##    ## ##    ## #####   ###### ",
    "##     # ##   ## ##  ##  ## ##           ##    ##  ##  ##  ##      ##   ##",
    " ####### ##   ## ##      ## #######       ######    ####   ####### ##   ##"
};

const char *const ASSET_SHAKY_BIRD[ASSET_SHAKY_BIRD_ROWS] = {
    " ######  ##   ##  #####  ##   ## ###  ###      ######  ########  ######  ###### ",
    "###      ##   ## ##   ## ##  ##   ##  ##       ##   ##    ##     ##   ## ##   ##",
    " ######  ####### ####### #####     ####        ######     ##     ######  ##   ##",
    "     ### ##   ## ##   ## ##  ##     ##         ##   ##    ##     ##   ## ##   ##",
    " ######  ##   ## ##   ## ##   ##    ##         ######  ########  ##   ## ###### "
};

const char *const ASSET_BIRD[ASSET_BIRD_ROWS] = {
    " (o>",
    "_())",
};
// clang-format on

void display_start(UART_HandleTypeDef *huart) {
    display.bus = huart;
    game_mode_t prev_mode = (game_mode_t)-1;
    sb_error_t err = SB_OK;

    // Clear screen
    memset(display.previous_frame, ' ', sizeof(display.previous_frame));
    memset(display.current_frame, ' ', sizeof(display.current_frame));
    _render_cmd(DISPLAY_CLEAR);

    for (;;) {
        if (game_state.mode == GAME_MODE_PLAYING) {
            osDelay(10);
        } else {
            osDelay(100);
        }

        read_game_state(&game_state);

        bool mode_changed = (game_state.mode != prev_mode);
        if (!mode_changed && game_state.mode != GAME_MODE_PLAYING) { continue; }
        if (mode_changed) {
            _render_cmd(DISPLAY_CLEAR);
            memset(display.previous_frame, ' ', sizeof(display.previous_frame));
        }

        switch (game_state.mode) {
        case GAME_MODE_MENU:
            err = _draw_menu();
            break;
        case GAME_MODE_PLAYING:
            err = _draw_gameplay();
            break;
        case GAME_MODE_GAME_OVER:
            err = _draw_gameover();
            break;
        default:
            err = SB_DISPLAY_ERROR;
            break;
        }
        _render();
        if (err != SB_OK) {
            error_callback(err);
            err = SB_OK;
        }
        prev_mode = game_state.mode;
    }
}

static sb_error_t _render() {
    sb_error_t err = SB_OK;
    char buf[512];
    uint16_t len = 0;

    for (uint16_t r = 0; r < DISPLAY_ROWS; r++) {
        for (uint16_t c = 0; c < DISPLAY_COLS; c++) {
            if (display.current_frame[r][c] == display.previous_frame[r][c]) {
                continue;
            }

            // Update cursor
            int n = snprintf(&buf[len], sizeof(buf) - len, "\033[%u;%uH",
                             (unsigned int)(r + 1), (unsigned int)(c + 1));
            if (n > 0) { len += (uint16_t)n; }

            // While the next characters are different, change all of them at
            // once.
            while (c < DISPLAY_COLS && display.current_frame[r][c] !=
                                           display.previous_frame[r][c]) {
                buf[len++] = display.current_frame[r][c];
                c++;

                if (len >= sizeof(buf) - 32) {
                    HAL_StatusTypeDef status = HAL_UART_Transmit(
                        display.bus, (const uint8_t *)buf, len, UART_TIMEOUT);
                    err = (status == HAL_OK) ? err : SB_DISPLAY_ERROR;
                    len = 0;
                }
            }
            c--;
        }
    }

    // Flush remaining buffered bytes
    if (len > 0) {
        HAL_StatusTypeDef status = HAL_UART_Transmit(
            display.bus, (const uint8_t *)buf, len, UART_TIMEOUT);
        err = (status == HAL_OK) ? err : SB_DISPLAY_ERROR;
    }
    if (err == SB_OK) {
        memcpy(display.previous_frame, display.current_frame,
               sizeof(display.previous_frame));
    }
    return err;
}

static sb_error_t _render_cmd(const char *cmd) {
    if (cmd == NULL) { return SB_DISPLAY_ERROR; }

    uint16_t len = (uint16_t)strnlen(cmd, MAX_UART_MSG_LEN);
    if (len == 0) { return SB_OK; }

    HAL_StatusTypeDef status =
        HAL_UART_Transmit(display.bus, (const uint8_t *)cmd, len, UART_TIMEOUT);

    return (status == HAL_OK) ? SB_OK : SB_DISPLAY_ERROR;
}

static sb_error_t _draw_menu(void) {
    sb_error_t err = SB_OK;

    char score_str[16];
    int len = snprintf(score_str, sizeof(score_str), "[ %03u ]",
                       (unsigned int)(game_state.high_score % 1000));
    if (len <= 0) { err = SB_DISPLAY_ERROR; }

    memset(display.current_frame, ' ', sizeof(display.current_frame));
    _draw_border();
    _draw_asset(ASSET_SHAKY_BIRD, ASSET_SHAKY_BIRD_ROWS, ASSET_SHAKY_BIRD_COLS,
                14, 21);
    _draw_string(DISPLAY_HIGH_SCORE_STR, DISPLAY_HIGH_SCORE_LEN, 25, 56);
    _draw_string(score_str, len, 26, 58);
    _draw_string(DISPLAY_PLAY_STR, DISPLAY_PLAY_LEN, 31, 46);
    _draw_string(DISPLAY_CONTROLS_STR, DISPLAY_CONTROLS_LEN, 34, 54);
    _draw_string(DISPLAY_SHAKE_BOARD_STR, DISPLAY_SHAKE_BOARD_LEN, 35, 49);
    _draw_string(DISPLAY_NEUTRAL_BOARD_STR, DISPLAY_NEUTRAL_BOARD_LEN, 36, 49);
    return err;
}

static sb_error_t _draw_gameplay(void) {
    memset(display.current_frame, ' ', sizeof(display.current_frame));
    _draw_border();
    const pipe_t *pipes = game_state.pipes;
    for (uint8_t p = 0; p < game_state.num_pipes; p++) {
        int16_t px = pipes[p].x;
        int16_t gap_y = pipes[p].gap_y;
        int16_t gap_h = pipes[p].gap_height;

        // Draw pipes vertically
        for (int16_t w = 0; w < pipes[p].width; w++) {
            int16_t col = px + w;
            if (col <= 0 || col >= DISPLAY_COLS - 1) { continue; }

            // Top pipe segment
            for (int16_t row = 1; row < gap_y; row++) {
                if (row < DISPLAY_ROWS - 1) {
                    display.current_frame[row][col] = '#';
                }
            }

            // Bottom pipe segment
            for (int16_t row = gap_y + gap_h; row < DISPLAY_ROWS - 1; row++) {
                if (row >= 1) { display.current_frame[row][col] = '#'; }
            }
        }
    }

    // Coordinates of bird
    int16_t bird_row = (int16_t)game_state.player.y - 1;
    int16_t bird_col = game_state.player.x - 2;
    if (bird_row > 0 && bird_row < DISPLAY_ROWS - 1 && bird_col > 0 &&
        bird_col < DISPLAY_COLS - 1) {
        _draw_asset(ASSET_BIRD, ASSET_BIRD_ROWS, ASSET_BIRD_COLS, bird_row,
                    bird_col);
    }

    char score[13];
    int score_len = snprintf(score, sizeof(score), "SCORE: %u",
                             (unsigned int)game_state.score);
    if (score_len <= 0) { return SB_DISPLAY_ERROR; }
    _draw_string(score, score_len, 1, 2);
    return SB_OK;
}

static sb_error_t _draw_gameover(void) {
    sb_error_t err = SB_OK;

    char final_score_str[16];
    int final_score_len =
        snprintf(final_score_str, sizeof(final_score_str), "[ %03u ]",
                 (unsigned int)(game_state.score % 1000));
    if (final_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    char high_score_str[16];
    int high_score_len =
        snprintf(high_score_str, sizeof(high_score_str), "[ %03u ]",
                 (unsigned int)(game_state.high_score % 1000));
    if (high_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    memset(display.current_frame, ' ', sizeof(display.current_frame));
    _draw_border();
    _draw_asset(ASSET_GAME_OVER, ASSET_GAME_OVER_ROWS, ASSET_GAME_OVER_COLS, 14,
                24);
    _draw_string(DISPLAY_FINAL_SCORE_STR, DISPLAY_FINAL_SCORE_LEN, 22, 55);
    _draw_string(final_score_str, final_score_len, 23, 58);
    _draw_string(DISPLAY_HIGH_SCORE_STR, DISPLAY_HIGH_SCORE_LEN, 25, 56);
    _draw_string(high_score_str, high_score_len, 26, 58);
    _draw_string(DISPLAY_PLAY_AGAIN_STR, DISPLAY_PLAY_AGAIN_LEN, 31, 46);
    return err;
}

static void _draw_border(void) {
    for (uint16_t c = 1; c < DISPLAY_COLS - 1; ++c) {
        display.current_frame[0][c] = '-';
        display.current_frame[DISPLAY_ROWS - 1][c] = '-';
    }
    for (uint16_t r = 1; r < DISPLAY_ROWS - 1; ++r) {
        display.current_frame[r][0] = '|';
        display.current_frame[r][DISPLAY_COLS - 1] = '|';
    }
    display.current_frame[0][0] = '+';
    display.current_frame[0][DISPLAY_COLS - 1] = '+';
    display.current_frame[DISPLAY_ROWS - 1][0] = '+';
    display.current_frame[DISPLAY_ROWS - 1][DISPLAY_COLS - 1] = '+';
}

static void _draw_asset(const char *const *asset, uint16_t rows, uint16_t cols,
                        uint16_t start_row, uint16_t start_col) {
    for (uint16_t r = 0; r < rows; r++) {
        uint16_t y = start_row + r;
        if (y >= DISPLAY_ROWS - 1) break;
        for (uint16_t c = 0; c < cols; c++) {
            uint16_t x = start_col + c;
            if (x >= DISPLAY_COLS - 1) break;
            if (asset[r][c] != ' ') {
                display.current_frame[y][x] = asset[r][c];
            }
        }
    }
}

static void _draw_string(const char *const str, uint16_t len,
                         uint16_t start_row, uint16_t start_col) {
    for (uint16_t c = 0; c < len; c++) {
        uint16_t x = start_col + c;
        if (x >= DISPLAY_COLS - 1) break;
        display.current_frame[start_row][x] = str[c];
    }
}
