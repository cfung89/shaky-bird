#ifndef SHAKYBIRD_H
#define SHAKYBIRD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

// CMSIS-DSP
#define ARM_MATH_CM4

// Callback function for button press interrupts. For this project, check
// against GPIO_PIN_13 and GPIOC, since the blue button is PC13
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

typedef enum error_t {
  ERROR = -1, // generic error
  OK,
  ERROR_NO_INIT, // Cannot initialize
} error_t;

void error_callback(error_t err);

#ifdef __cplusplus
}
#endif
#endif // SHAKYBIRD_H
