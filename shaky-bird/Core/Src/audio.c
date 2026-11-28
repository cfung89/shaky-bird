#include <main.h>
#include <cmsis_os.h>
#include <stm32l4xx_hal_uart.h>
#include <stdint.h>

#include "arm_math.h"
#include "stm32l4xx_hal_dac.h"

#define SINE_ARRAY_MAX_LENGTH                                                  \
    50 // considering we want from ranges 1khz to 2khz, 44.1khz sampling rate /
       // 1khz = at max 44

DAC_HandleTypeDef *hdac1_ptr;

float amplitude = UINT8_MAX / 2;
uint32_t sine_array[SINE_ARRAY_MAX_LENGTH] = {0};

int sine_array_samples = 0;

void generate_soundwave(int frequency) {
    sine_array_samples = 44100 / frequency;
    float cpu_period = 1 / (float)44100;
    for (int j = 0; j < sine_array_samples; j++) {
        float phase = 2 * frequency * PI;
        sine_array[j] =
            (uint32_t)(85.0f * arm_sin_f32(phase * j * (cpu_period)) + 85.0f);
    }
}

void init_audio_task(DAC_HandleTypeDef *p_hdac1) { hdac1_ptr = p_hdac1; }

void start_dma() {
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, sine_array, sine_array_samples,
                      DAC_ALIGN_8B_R);
}

void stop_dma() { HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1); }

void audio_main(DAC_HandleTypeDef *hdac1) {
    for (;;) {
        osDelay(100);
    }
}
