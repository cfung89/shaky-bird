#include "arm_math.h"
#include "cmsis_os.h"

#include "audio.h"

#define JUMP_NOTE_FREQUENCY 520
#define PASS_NOTE_FREQUENCY 660

#define FAIL_NOTE1_FREQUENCY 466
#define FAIL_NOTE2_FREQUENCY 440
#define FAIL_NOTE3_FREQUENCY 415
#define FAIL_NOTE4_FREQUENCY 392

// considering we want from ranges 1khz to 2khz, 44.1khz sampling rate 1khz = at
// max 44
#define SINE_ARRAY_MAX_LENGTH 60

// private functions
static void play_failure();
static void generate_soundwave(int frequency, uint8_t array[]);

DAC_HandleTypeDef *hdac1_ptr;

float amplitude = UINT8_MAX / 2;

uint8_t jump_sound_array[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t pass_sound_array[SINE_ARRAY_MAX_LENGTH] = {0};

uint8_t fail_sound_array_1[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t fail_sound_array_2[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t fail_sound_array_3[SINE_ARRAY_MAX_LENGTH] = {0};
uint8_t fail_sound_array_4[SINE_ARRAY_MAX_LENGTH] = {0};

// start audio task by generating the required soundwaves
void init_audio_task(DAC_HandleTypeDef *p_hdac1) {
    hdac1_ptr = p_hdac1;
    generate_soundwave(JUMP_NOTE_FREQUENCY, jump_sound_array);
    generate_soundwave(PASS_NOTE_FREQUENCY, pass_sound_array);

    // fail tune
    generate_soundwave(FAIL_NOTE1_FREQUENCY, fail_sound_array_1);
    generate_soundwave(FAIL_NOTE2_FREQUENCY, fail_sound_array_2);
    generate_soundwave(FAIL_NOTE3_FREQUENCY, fail_sound_array_3);
    generate_soundwave(FAIL_NOTE4_FREQUENCY, fail_sound_array_4);
}

// plays the requested sound. stops DMA at the start,
// re-enables it to play the sound, and stops it again
void play_sound(SOUND sound) {
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
    switch (sound) {
    case AUDIO_JUMP:
        HAL_DAC_Start_DMA(
            hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&jump_sound_array,
            jump_sound_array[SINE_ARRAY_MAX_LENGTH - 1], DAC_ALIGN_8B_R);
        break;
    case AUDIO_FAIL:
        play_failure();
        return;
    case AUDIO_PASS:
        HAL_DAC_Start_DMA(
            hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&pass_sound_array,
            pass_sound_array[SINE_ARRAY_MAX_LENGTH - 1], DAC_ALIGN_8B_R);
        break;
    default:
        break;
    }
    osDelay(100);
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
}

void stop_all_sounds() { HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1); }

void audio_main(DAC_HandleTypeDef *hdac1) {
    for (;;) {
        osDelay(1);
    }
}

// ex for c7, or 2000hz
// need 2/3 of dynamic range, since our DAC is 8-bit we'll take 2/3 of 255 so
// 170 as amplitude sampling rate is 44.1khz, target frequency to play on
// speakers is 2khz this should give y(t) = (170/2) * sin (2pi * 2000hz * t + 0)
// + (170/2) we need 44.1khz / 2khz = about 22 samples per timer interrupt
static void generate_soundwave(int frequency, uint8_t array[]) {
    int sine_array_samples = 0;
    sine_array_samples = 44100 / frequency;
    float cpu_period = 1 / (float)44100;
    for (int j = 0; j < sine_array_samples; j++) {
        float phase = 2 * frequency * PI;
        array[j] =
            (uint8_t)(85.0f * arm_sin_f32(phase * j * (cpu_period)) + 85.0f);
    }

    // encode sine_array_samples value into the sound array itself, for
    // convenience it should not be possible for a generated soundwave to
    // overwrite the entire frequency values array,
    array[SINE_ARRAY_MAX_LENGTH - 1] = sine_array_samples;
}


// Plays a 4 note tune representing the player failing (the bird hit a pipe)
// when play_failure() is called, DAC should already be stopped
static void play_failure() {
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&fail_sound_array_1,
                      fail_sound_array_1[SINE_ARRAY_MAX_LENGTH - 1],
                      DAC_ALIGN_8B_R);
    osDelay(250);
    // stop and change tune
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&fail_sound_array_2,
                      fail_sound_array_2[SINE_ARRAY_MAX_LENGTH - 1],
                      DAC_ALIGN_8B_R);
    osDelay(250);
    // stop and change tune
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&fail_sound_array_3,
                      fail_sound_array_3[SINE_ARRAY_MAX_LENGTH - 1],
                      DAC_ALIGN_8B_R);
    osDelay(250);
    // stop and change tune
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
    HAL_DAC_Start_DMA(hdac1_ptr, DAC_CHANNEL_1, (uint32_t *)&fail_sound_array_4,
                      fail_sound_array_4[SINE_ARRAY_MAX_LENGTH - 1],
                      DAC_ALIGN_8B_R);
    osDelay(250);
    HAL_DAC_Stop_DMA(hdac1_ptr, DAC_CHANNEL_1);
}
