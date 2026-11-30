#ifndef AUDIO_H
#define AUDIO_H

#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_dac.h"

enum SOUNDS { JUMP, PASS, FAIL };

void audio_main(DAC_HandleTypeDef *hdac1);
void init_audio_task(DAC_HandleTypeDef *hdac1);
void play_sound(enum SOUNDS sound);
void stop_all_sounds();

#endif // AUDIO_H
