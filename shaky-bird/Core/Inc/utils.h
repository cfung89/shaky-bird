#ifndef UTILS_H
#define UTILS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "stm32l4xx_hal_gpio.h"

// CMSIS-DSP
#define ARM_MATH_CM4

// Callback function for button press interrupts. For this project, check
// against GPIO_PIN_13 and GPIOC, since the blue button is PC13
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

typedef enum sb_error_t {
    SB_ERROR = -1, // generic error
    SB_OK,
    SB_NO_INIT_ERROR, // cannot initialize
    SB_ZERO_DIVISON,
    SB_OVERFLOW,
    SB_DISPLAY_ERROR,
} sb_error_t;

void error_callback(sb_error_t err);

#define BUTTON_PIN GPIO_PIN_13
#define LED_PIN GPIO_PIN_14

#define DISPLAY_COLS 120
#define DISPLAY_ROWS 40

#define BIRD_HEIGHT 2
#define BIRD_WIDTH 4

#ifdef __cplusplus
}
#endif
#endif
