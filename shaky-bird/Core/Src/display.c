#include <main.h>
#include <cmsis_os.h>
#include <stdio.h>
#include <stm32l4xx_hal_uart.h>
#include <string.h>
#include <stdint.h>

#include "display.h"
#include "audio.h"
#include "game_logic.h"
#include "stm32l4xx_hal_def.h"
#include "utils.h"

#define SCORE_STR_LEN 16
#define write_score_str(score, score_str, score_str_len, prefix, suffix)       \
    snprintf(score_str, score_str_len, "%s%04u%s", prefix,                     \
             (unsigned int)(score % 10000), suffix)
#define clear_frame(frame)                                                     \
    fill_rect(frame, 0, 0, DISPLAY_ROWS, DISPLAY_COLS, ' ', COLOUR_DEFAULT,    \
              COLOUR_DEFAULT)
#define draw_arena_border()                                                    \
    draw_border(0, 0, DISPLAY_ROWS, DISPLAY_COLS, COLOUR_CYAN,                 \
                COLOUR_TERM_DEFAULT)

static sb_error_t render(void);
static sb_error_t render_cmd(const char *cmd);
static sb_error_t draw_menu(void);
static sb_error_t draw_gameplay(void);
static sb_error_t draw_gameover(void);
static sb_error_t draw_paused(void);
static sb_error_t draw_border(uint16_t row_start, uint16_t col_start,
                              uint16_t height, uint16_t width, colour_t fg,
                              colour_t bg);
static void draw_asset(const char *const *asset, uint16_t rows, uint16_t cols,
                       uint16_t start_row, uint16_t start_col);
static void draw_string(const char *const str, uint16_t len, uint16_t start_row,
                        uint16_t start_col);
static void draw_pipes(void);
static sb_error_t terminal_get_size(void);
static inline uint8_t colour_to_fg_ansi(colour_t c, bool bright);
static inline uint8_t colour_to_bg_ansi(colour_t c, bool bright);
static void fill_rect(cell_t frame[DISPLAY_ROWS][DISPLAY_COLS],
                      uint16_t row_start, uint16_t col_start, uint16_t height,
                      uint16_t width, char ch, colour_t fg, colour_t bg);

// clang-format off
const char *const ASSET_GAME_OVER[ASSET_GAME_OVER_ROWS] = {
    " @@@@@@   @@@@@  @@@    @@@ @@@@@@@       @@@@@@  @@    @@ @@@@@@@ @@@@@@ ",
    "@@       @@   @@ @@@@  @@@@ @@           @@    @@ @@    @@ @@      @@   @@",
    "@@   @@@ @@@@@@@ @@ @@@@ @@ @@@@@        @@    @@ @@    @@ @@@@@   @@@@@@ ",
    "@@     @ @@   @@ @@  @@  @@ @@           @@    @@  @@  @@  @@      @@   @@",
    " @@@@@@@ @@   @@ @@      @@ @@@@@@@       @@@@@@    @@@@   @@@@@@@ @@   @@"
};

const char *const ASSET_SHAKY_BIRD[ASSET_SHAKY_BIRD_ROWS] = {
    " @@@@@@  @@   @@  @@@@@  @@   @@ @@@  @@@      @@@@@@  @@@@@@@@  @@@@@@  @@@@@@ ",
    "@@@      @@   @@ @@   @@ @@  @@   @@  @@       @@   @@    @@     @@   @@ @@   @@",
    " @@@@@@  @@@@@@@ @@@@@@@ @@@@@     @@@@        @@@@@@     @@     @@@@@@  @@   @@",
    "     @@@ @@   @@ @@   @@ @@  @@     @@         @@   @@    @@     @@   @@ @@   @@",
    " @@@@@@  @@   @@ @@   @@ @@   @@    @@         @@@@@@  @@@@@@@@  @@   @@ @@@@@@ "
};

const char *const ASSET_PAUSED[ASSET_PAUSED_ROWS] = {
    "@@@@@@   @@@@@  @@   @@  @@@@@@  @@@@@@@ @@@@@@ ",
    "@@   @@ @@   @@ @@   @@ @@@      @@      @@   @@",
    "@@@@@@  @@@@@@@ @@   @@  @@@@@@  @@@@@   @@   @@",
    "@@      @@   @@ @@   @@      @@@ @@      @@   @@",
    "@@      @@   @@  @@@@@   @@@@@@  @@@@@@@ @@@@@@ "
};

const char *const ASSET_BIRD[ASSET_BIRD_ROWS] = {
    " (o>",
    "_())",
};
// clang-format on

/* Global variable declarations */
static display_t display = {0};
static game_state_t game_state = {0};

void display_start(UART_HandleTypeDef *huart) {
    display.bus = huart;
    game_mode_t prev_mode = (game_mode_t)-1;
    sb_error_t err = SB_OK;

    sb_error_t term_err = terminal_get_size();
    if (term_err != SB_OK) { error_callback(term_err); }
    if (display.term_rows < DISPLAY_ROWS || display.term_cols < DISPLAY_COLS) {
        error_callback(SB_DISPLAY_ERROR);
        return;
    }
    display.frame_start_row =
        (uint16_t)((display.term_rows - DISPLAY_ROWS) / 2);
    display.frame_start_col =
        (uint16_t)((display.term_cols - DISPLAY_COLS) / 2);

    // Clear screen
    clear_frame(display.previous_frame);
    clear_frame(display.current_frame);
    render_cmd(DISPLAY_CLEAR);

    for (;;) {
        osDelay(1);

        read_game_state(&game_state);

        bool mode_changed = (game_state.mode != prev_mode);
        if (!mode_changed && game_state.mode != GAME_MODE_PLAYING) { continue; }
        if (mode_changed) {
            if (game_state.mode == GAME_MODE_GAME_OVER) {
                err = draw_gameplay();
                if (err != SB_OK) {
                    error_callback(err);
                    err = SB_OK;
                }

                err = render();
                if (err != SB_OK) {
                    error_callback(err);
                    err = SB_OK;
                }

                play_sound(AUDIO_FAIL);
            }
            render_cmd(DISPLAY_CLEAR);
            clear_frame(display.previous_frame);
        }

        switch (game_state.mode) {
        case GAME_MODE_MENU:
            err = draw_menu();
            break;
        case GAME_MODE_PLAYING:
            err = draw_gameplay();
            break;
        case GAME_MODE_PAUSED:
            err = draw_paused();
            break;
        case GAME_MODE_GAME_OVER:
            err = draw_gameover();
            break;
        default:
            err = SB_DISPLAY_ERROR;
            break;
        }
        render();
        if (err != SB_OK) {
            error_callback(err);
            err = SB_OK;
        }
        prev_mode = game_state.mode;
    }
}

static sb_error_t render(void) {
    sb_error_t err = SB_OK;
    char buf[512];
    uint16_t len = 0;

    colour_t active_fg = COLOUR_INVALID;
    colour_t active_bg = COLOUR_INVALID;

    for (uint16_t r = 0; r < DISPLAY_ROWS; r++) {
        for (uint16_t c = 0; c < DISPLAY_COLS; c++) {
            cell_t *curr = &display.current_frame[r][c];
            cell_t *prev = &display.previous_frame[r][c];

            // Skip identical cells
            if (curr->ch == prev->ch && curr->fg == prev->fg &&
                curr->bg == prev->bg) {
                continue;
            }

            // Flush buf
            if (len >= sizeof(buf) - 64) {
                if (HAL_UART_Transmit(display.bus, (const uint8_t *)buf, len,
                                      UART_TIMEOUT) != HAL_OK) {
                    err = SB_DISPLAY_ERROR;
                }
                len = 0;
            }

            // Update cursor
            int n = snprintf(&buf[len], sizeof(buf) - len, "\033[%u;%uH",
                             (unsigned int)(r + 1 + display.frame_start_row),
                             (unsigned int)(c + 1 + display.frame_start_col));
            if (n > 0) { len += (uint16_t)n; }

            // Stream all contiguous modified cells on this row
            while (c < DISPLAY_COLS) {
                curr = &display.current_frame[r][c];
                prev = &display.previous_frame[r][c];

                if (curr->ch == prev->ch && curr->fg == prev->fg &&
                    curr->bg == prev->bg) {
                    break;
                }

                // Flush buffer early if running low on space
                if (len >= sizeof(buf) - 32) {
                    if (HAL_UART_Transmit(display.bus, (const uint8_t *)buf,
                                          len, UART_TIMEOUT) != HAL_OK) {
                        err = SB_DISPLAY_ERROR;
                    }
                    len = 0;
                }

                // Update foreground colour if changed
                if (curr->fg != active_fg) {
                    active_fg = curr->fg;
                    n = snprintf(&buf[len], sizeof(buf) - len, "\033[%um",
                                 colour_to_fg_ansi(active_fg, false));
                    if (n > 0) { len += (uint16_t)n; }
                }

                // Update background color if changed
                if (curr->bg != active_bg) {
                    active_bg = curr->bg;
                    n = snprintf(&buf[len], sizeof(buf) - len, "\033[%um",
                                 colour_to_bg_ansi(active_bg, false));
                    if (n > 0) { len += (uint16_t)n; }
                }

                // Write character glyph
                buf[len++] = curr->ch;
                c++;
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

static sb_error_t render_cmd(const char *cmd) {
    if (cmd == NULL) { return SB_DISPLAY_ERROR; }

    uint16_t len = (uint16_t)strnlen(cmd, MAX_UART_MSG_LEN);
    if (len == 0) { return SB_OK; }

    HAL_StatusTypeDef status =
        HAL_UART_Transmit(display.bus, (const uint8_t *)cmd, len, UART_TIMEOUT);

    return (status == HAL_OK) ? SB_OK : SB_DISPLAY_ERROR;
}

static sb_error_t draw_menu(void) {
    sb_error_t err = SB_OK;

    char score_str[SCORE_STR_LEN];
    int len = write_score_str(game_state.high_score, score_str, SCORE_STR_LEN,
                              "[ ", " ]");
    if (len <= 0) { err = SB_DISPLAY_ERROR; }

    clear_frame(display.current_frame);
    draw_arena_border();
    draw_asset(ASSET_SHAKY_BIRD, ASSET_SHAKY_BIRD_ROWS, ASSET_SHAKY_BIRD_COLS,
               13, 20);
    draw_string(DISPLAY_HIGH_SCORE_STR, DISPLAY_HIGH_SCORE_LEN, 24, 55);
    draw_string(score_str, len, 25, 56);
    draw_string(DISPLAY_PLAY_STR, DISPLAY_PLAY_LEN, 30, 45);
    draw_string(DISPLAY_CONTROLS_STR, DISPLAY_CONTROLS_LEN, 33, 53);
    draw_string(DISPLAY_SHAKE_BOARD_STR, DISPLAY_SHAKE_BOARD_LEN, 34, 48);
    draw_string(DISPLAY_NEUTRAL_BOARD_STR, DISPLAY_NEUTRAL_BOARD_LEN, 35, 48);
    return err;
}

static sb_error_t draw_gameplay(void) {
    clear_frame(display.current_frame);
    draw_arena_border();
    draw_pipes();
    draw_asset(ASSET_BIRD, ASSET_BIRD_ROWS, ASSET_BIRD_COLS,
               (int16_t)game_state.player.y, game_state.player.x);

    char score_str[SCORE_STR_LEN];
    int score_len = write_score_str(game_state.score, score_str, SCORE_STR_LEN,
                                    "SCORE: ", "");
    if (score_len <= 0) { return SB_DISPLAY_ERROR; }
    draw_border(0, 0, 3, 15, COLOUR_CYAN, COLOUR_TERM_DEFAULT);
    draw_string(score_str, score_len, 1, 2);
    return SB_OK;
}

static sb_error_t draw_paused(void) {
    sb_error_t err = SB_OK;

    char current_score_str[SCORE_STR_LEN];
    int current_score_len = write_score_str(game_state.score, current_score_str,
                                            SCORE_STR_LEN, "[ ", " ]");
    if (current_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    char high_score_str[SCORE_STR_LEN];
    int high_score_len = write_score_str(game_state.high_score, high_score_str,
                                         SCORE_STR_LEN, "[ ", " ]");
    if (high_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    fill_rect(display.current_frame, 8, 29, 24, 60, ' ', COLOUR_TERM_DEFAULT,
              COLOUR_TERM_DEFAULT);
    draw_border(8, 29, 24, 62, COLOUR_CYAN, COLOUR_TERM_DEFAULT);
    draw_asset(ASSET_PAUSED, ASSET_PAUSED_ROWS, ASSET_PAUSED_COLS, 11, 36);
    draw_string(DISPLAY_CURRENT_SCORE_STR, DISPLAY_CURRENT_SCORE_LEN, 19, 53);
    draw_string(current_score_str, current_score_len, 20, 56);
    draw_string(DISPLAY_HIGH_SCORE_STR, DISPLAY_HIGH_SCORE_LEN, 22, 55);
    draw_string(high_score_str, high_score_len, 23, 56);
    draw_string(DISPLAY_CONTINUE_STR, DISPLAY_CONTINUE_LEN, 28, 43);
    return err;
}

static sb_error_t draw_gameover(void) {
    sb_error_t err = SB_OK;

    char final_score_str[SCORE_STR_LEN];
    int final_score_len = write_score_str(game_state.score, final_score_str,
                                          SCORE_STR_LEN, "[ ", " ]");
    if (final_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    char high_score_str[SCORE_STR_LEN];
    int high_score_len = write_score_str(game_state.high_score, high_score_str,
                                         SCORE_STR_LEN, "[ ", " ]");
    if (high_score_len <= 0) { err = SB_DISPLAY_ERROR; }

    clear_frame(display.current_frame);
    draw_arena_border();
    draw_asset(ASSET_GAME_OVER, ASSET_GAME_OVER_ROWS, ASSET_GAME_OVER_COLS, 13,
               23);
    draw_string(DISPLAY_FINAL_SCORE_STR, DISPLAY_FINAL_SCORE_LEN, 21, 54);
    draw_string(final_score_str, final_score_len, 22, 56);
    draw_string(DISPLAY_HIGH_SCORE_STR, DISPLAY_HIGH_SCORE_LEN, 24, 55);
    draw_string(high_score_str, high_score_len, 25, 56);
    draw_string(DISPLAY_PLAY_AGAIN_STR, DISPLAY_PLAY_AGAIN_LEN, 30, 42);
    return err;
}

static sb_error_t draw_border(uint16_t row_start, uint16_t col_start,
                              uint16_t height, uint16_t width, colour_t fg,
                              colour_t bg) {
    if (height < 2 || width < 2) { return SB_DISPLAY_ERROR; }
    if (row_start + height > DISPLAY_ROWS || col_start + width > DISPLAY_COLS) {
        return SB_DISPLAY_ERROR;
    }

    uint16_t row_end = row_start + height - 1;
    uint16_t col_end = col_start + width - 1;

    // Horizontal edges
    for (uint16_t c = col_start + 1; c < col_end; ++c) {
        display.current_frame[row_start][c].ch = '-';
        display.current_frame[row_start][c].fg = fg;
        display.current_frame[row_start][c].bg = bg;

        display.current_frame[row_end][c].ch = '-';
        display.current_frame[row_end][c].fg = fg;
        display.current_frame[row_end][c].bg = bg;
    }

    // Vertical edges
    for (uint16_t r = row_start + 1; r < row_end; ++r) {
        display.current_frame[r][col_start].ch = '|';
        display.current_frame[r][col_start].fg = fg;
        display.current_frame[r][col_start].bg = bg;

        display.current_frame[r][col_end].ch = '|';
        display.current_frame[r][col_end].fg = fg;
        display.current_frame[r][col_end].bg = bg;
    }

    // Four corners
    display.current_frame[row_start][col_start].ch = '+';
    display.current_frame[row_start][col_start].fg = fg;
    display.current_frame[row_start][col_start].bg = bg;

    display.current_frame[row_start][col_end].ch = '+';
    display.current_frame[row_start][col_end].fg = fg;
    display.current_frame[row_start][col_end].bg = bg;

    display.current_frame[row_end][col_start].ch = '+';
    display.current_frame[row_end][col_start].fg = fg;
    display.current_frame[row_end][col_start].bg = bg;

    display.current_frame[row_end][col_end].ch = '+';
    display.current_frame[row_end][col_end].fg = fg;
    display.current_frame[row_end][col_end].bg = bg;

    return SB_OK;
}

static void draw_asset(const char *const *asset, uint16_t rows, uint16_t cols,
                       uint16_t start_row, uint16_t start_col) {
    if (asset == NULL) { return; }
    if (start_row >= DISPLAY_ROWS || start_col >= DISPLAY_COLS) { return; }

    for (uint16_t r = 0; r < rows; r++) {
        uint16_t y = start_row + r;
        if (y >= DISPLAY_ROWS - 1) { break; }
        for (uint16_t c = 0; c < cols; c++) {
            uint16_t x = start_col + c;
            if (x >= DISPLAY_COLS - 1) { break; }
            char ch = asset[r][c];
            if (ch == '\0') { break; }
            if (ch != ' ') {
                display.current_frame[y][x].ch = ch;
                display.current_frame[y][x].fg = COLOUR_TERM_DEFAULT;
                display.current_frame[y][x].bg = COLOUR_TERM_DEFAULT;
            }
        }
    }
}

static void draw_string(const char *const str, uint16_t len, uint16_t start_row,
                        uint16_t start_col) {
    if (start_row < 0 || start_row > DISPLAY_ROWS - 1 || start_col < 0 ||
        start_col > DISPLAY_COLS - 1) {
        return;
    }
    for (uint16_t c = 0; c < len; c++) {
        uint16_t x = start_col + c;
        if (x >= DISPLAY_COLS - 1) break;
        display.current_frame[start_row][x].ch = str[c];
        display.current_frame[start_row][x].fg = COLOUR_TERM_DEFAULT;
        display.current_frame[start_row][x].bg = COLOUR_TERM_DEFAULT;
    }
}

static void draw_pipes(void) {
    const pipe_t *pipes = game_state.pipes;

    const cell_t c_lip_bracket = {
        .ch = '[', .fg = COLOUR_WHITE, .bg = COLOUR_GREEN};
    const cell_t c_lip_close = {
        .ch = ']', .fg = COLOUR_WHITE, .bg = COLOUR_GREEN};
    const cell_t c_lip_fill = {
        .ch = '@', .fg = COLOUR_GREEN, .bg = COLOUR_GREEN};

    const cell_t c_shaft_edge = {
        .ch = '|', .fg = COLOUR_GREEN, .bg = COLOUR_DEFAULT};
    const cell_t c_shaft_fill = {
        .ch = '@', .fg = COLOUR_GREEN, .bg = COLOUR_DEFAULT};
    const cell_t c_empty = {
        .ch = ' ', .fg = COLOUR_DEFAULT, .bg = COLOUR_DEFAULT};

    for (uint8_t p = 0; p < game_state.num_pipes; p++) {
        int16_t px = pipes[p].x;
        int16_t gap_y = pipes[p].gap_y;
        int16_t gap_h = pipes[p].gap_height;
        uint8_t width = pipes[p].width;

        if (px + width <= 0 || px >= DISPLAY_COLS) { continue; }

        for (int16_t row = 1; row < DISPLAY_ROWS - 1; row++) {
            if (row >= gap_y && row < gap_y + gap_h) { continue; }

            // Fallback for pipes whose width is less than 4
            if (width < 4) {
                for (int16_t col = px; col < px + width; col++) {
                    if (col >= 0 && col < DISPLAY_COLS) {
                        display.current_frame[row][col] = c_shaft_fill;
                    }
                }
                continue;
            }

            bool is_pipe_lip = row == gap_y - 1 || row == gap_y + gap_h;

            if (px >= 0 && px < DISPLAY_COLS) {
                display.current_frame[row][px] =
                    is_pipe_lip ? c_lip_bracket : c_empty;
            }
            if (px + 1 >= 0 && px + 1 < DISPLAY_COLS) {
                display.current_frame[row][px + 1] =
                    is_pipe_lip ? c_lip_fill : c_shaft_edge;
            }
            if (px + width - 2 >= 0 && px + width - 2 < DISPLAY_COLS) {
                display.current_frame[row][px + width - 2] =
                    is_pipe_lip ? c_lip_fill : c_shaft_edge;
            }
            if (px + width - 1 >= 0 && px + width - 1 < DISPLAY_COLS) {
                display.current_frame[row][px + width - 1] =
                    is_pipe_lip ? c_lip_close : c_empty;
            }

            for (int16_t col = px + 2; col < px + width - 2; col++) {
                if (col >= 0 && col < DISPLAY_COLS) {
                    display.current_frame[row][col] =
                        is_pipe_lip ? c_lip_fill : c_shaft_fill;
                }
            }
        }
    }
}

static sb_error_t terminal_get_size(void) {
    for (;;) {
        // Flush bytes in UART RX
        uint8_t dummy;
        while (HAL_UART_Receive(display.bus, &dummy, 1, 0) == HAL_OK) {}

        HAL_StatusTypeDef status = HAL_UART_Transmit(
            display.bus, (const uint8_t *)DISPLAY_GET_TERM_SIZE,
            DISPLAY_GET_TERM_SIZE_LEN, UART_TIMEOUT);
        if (status != HAL_OK) {
            osDelay(100);
            continue;
        }

        uint8_t rx_buf[32] = {0};
        uint8_t idx = 0;
        uint32_t start_tick = HAL_GetTick();
        while ((HAL_GetTick() - start_tick) < 200 && idx < sizeof(rx_buf) - 1) {
            uint8_t ch;
            if (HAL_UART_Receive(display.bus, &ch, 1, 10) == HAL_OK) {
                rx_buf[idx++] = ch;
                if (ch == 'R') { break; }
            }
        }
        rx_buf[idx] = '\0';

        char *esc = strchr((char *)rx_buf, '\033');
        if (esc != NULL) {
            unsigned int r = 0, c = 0;
            if (sscanf(esc, "\033[%u;%uR", &r, &c) == 2 && r > 0 && c > 0) {
                display.term_rows = (uint16_t)r;
                display.term_cols = (uint16_t)c;
                return SB_OK;
            }
        }

        osDelay(100);
    }
}

static inline uint8_t colour_to_fg_ansi(colour_t c, bool bright) {
    if (c == COLOUR_TERM_DEFAULT) return 39; // \033[39m
    return (bright ? 90 : 30) + (uint8_t)c - 1;
}

static inline uint8_t colour_to_bg_ansi(colour_t c, bool bright) {
    if (c == COLOUR_TERM_DEFAULT) return 49; // \033[49m
    return (bright ? 100 : 40) + (uint8_t)c - 1;
}

static void fill_rect(cell_t frame[DISPLAY_ROWS][DISPLAY_COLS],
                      uint16_t row_start, uint16_t col_start, uint16_t height,
                      uint16_t width, char ch, colour_t fg, colour_t bg) {
    if (row_start >= DISPLAY_ROWS || col_start >= DISPLAY_COLS) return;

    uint16_t r_end = (row_start + height > DISPLAY_ROWS) ? DISPLAY_ROWS
                                                         : (row_start + height);
    uint16_t c_end =
        (col_start + width > DISPLAY_COLS) ? DISPLAY_COLS : (col_start + width);

    cell_t cell = {.ch = ch, .fg = fg, .bg = bg};

    for (uint16_t r = row_start; r < r_end; r++) {
        for (uint16_t c = col_start; c < c_end; c++) {
            frame[r][c] = cell;
        }
    }
}
