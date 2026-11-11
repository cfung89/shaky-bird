#ifndef SHAKYBIRD_H
#define SHAKYBIRD_H

#include <stdint.h>

// CMSIS-DSP
#define ARM_MATH_CM4

// Period value, in ms, for TIM2.
#define TIMER2_PERIOD 100

// Max length of data to send through async USART2.
#define MAX_LEN 50

// Helper for KalmanFilter. Error checking
#define is_kstate_finite(kstate)                                               \
  (isfinite(kstate->q) && isfinite(kstate->r) && isfinite(kstate->x) &&        \
   isfinite(kstate->p) && isfinite(kstate->k))

typedef struct {
  float q;
  float r;
  float x;
  float p;
  float k;
} kalman_state;

// Callback function for button press interrupts. For this project, check
// against GPIO_PIN_13 and GPIOC, since the blue button is PC13
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

// Main function for kalman filter, written in C.
int kalman_c(kalman_state *self, float measurement);

#endif // SHAKYBIRD_H
