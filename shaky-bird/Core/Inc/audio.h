#ifndef AUDIO_H
#define AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l4xx_hal_dac.h"

#define AUDIO_SAMPLE_RATE_HZ 48000U

void audio_main(DAC_HandleTypeDef *hdac1);
void init_audio_task(DAC_HandleTypeDef *hdac1);
void start_dma();
void stop_dma();
void generate_soundwave(int frequency);

#ifdef __cplusplus
}
#endif

#endif
