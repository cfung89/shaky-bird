#include "audio.h"
#include "cmsis_os.h"
#include "arm_math.h"

#define JUMP_NOTE_FREQUENCY 520
#define PASS_NOTE_FREQUENCY 720
#define FAIL_NOTE_FREQUENCY 520

#define SINE_ARRAY_MAX_LENGTH                                                  \
    50 // considering we want from ranges 1khz to 2khz, 44.1khz sampling rate /
       // 1khz = at max 44

DAC_HandleTypeDef *hdac1_ptr;

float amplitude = UINT8_MAX / 2;
int sine_array_samples = 0;

uint8_t jump_sound_array[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t pass_sound_array[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t fail_sound_array[SINE_ARRAY_MAX_LENGTH] = {0};

// ex for c7, or 2000hz
// need 2/3 of dynamic range, since our DAC is 8-bit we'll take 2/3 of 255 so
// 170 as amplitude sampling rate is 44.1khz, target frequency to play on
// speakers is 2khz this should give y(t) = (170/2) * sin (2pi * 2000hz * t + 0)
// + (170/2) we need 44.1khz / 2khz = about 22 samples per timer interrupt
void generate_soundwave(int frequency, uint8_t *array) {
    sine_array_samples = 44100 / frequency;
    float cpu_period = 1 / (float)44100;
    for (int j = 0; j < sine_array_samples; j++) {
        float phase = 2 * frequency * PI;
        array[j] =
            (uint32_t)(85.0f * arm_sin_f32(phase * j * (cpu_period)) + 85.0f);
    }
}

void init_audio_task(DAC_HandleTypeDef *p_hdac1) {
    hdac1_ptr = p_hdac1;
    generate_soundwave(JUMP_NOTE_FREQUENCY, jump_sound_array);
    generate_soundwave(PASS_NOTE_FREQUENCY, pass_sound_array);
    generate_soundwave(FAIL_NOTE_FREQUENCY, fail_sound_array);
}

void play_sound(enum SOUNDS sound) {
    uint8_t *sound_array;

    switch (sound) {
    case JUMP:
        sound_array = jump_sound_array;
        break;
    case FAIL:
        sound_array = fail_sound_array;
        break;
    case PASS:
        sound_array = pass_sound_array;
        break;
    default:
        break;
    }

    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)sound_array,
                      sine_array_samples, DAC_ALIGN_8B_R);
    osDelay(100);
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
}

void stop_all_sounds() { HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1); }

void audio_main(DAC_HandleTypeDef *hdac1) {
    for (;;) {
        osDelay(1);
    }
}
