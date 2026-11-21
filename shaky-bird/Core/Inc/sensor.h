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

// Helper for KalmanFilter. Error checking
#define _is_kstate_finite(kstate)                                              \
    (isfinite(kstate->q) && isfinite(kstate->r) && isfinite(kstate->x) &&      \
     isfinite(kstate->p) && isfinite(kstate->k))

typedef struct {
    float q;
    float r;
    float x;
    float p;
    float k;
} _kalman_state;

// Main function for kalman filter.
sb_error_t _kalman(_kalman_state *self, float measurement);

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
    uint32_t timestamp;
} sensor_data_t;

void poll_sensor(void);
bool detect_flick(int16_t z);

extern QueueHandle_t sensor_queue;
sb_error_t sensor_queue_init(void);

#ifdef __cplusplus
}
#endif
#endif
