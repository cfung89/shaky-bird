#ifndef SENSOR_H
#define SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <FreeRTOS.h>
#include <queue.h>
#include <stdint.h>
#include <stdbool.h>

#include "utils.h"

typedef struct {
    float q;
    float r;
    float x;
    float p;
    float k;
} kalman_state;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
    uint32_t timestamp;
} sensor_data_t;

extern QueueHandle_t sensor_queue;
sb_error_t sensor_queue_init(void);

void poll_sensor(void);
bool detect_flick(int16_t z);

#ifdef __cplusplus
}
#endif
#endif
