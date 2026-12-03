#include <arm_math.h>
#include <cmsis_os.h>
#include "stm32l4s5i_iot01_accelero.h"
#include <math.h>

#include "sensor.h"
#include "utils.h"

#define FLICK_THRESHOLD_HIGH 1450
#define FLICK_THRESHOLD_RESET 1100
#define FLICK_COOLDOWN_MS 220
#define is_kstate_finite(kstate)                                              \
    (isfinite(kstate->q) && isfinite(kstate->r) && isfinite(kstate->x) &&      \
     isfinite(kstate->p) && isfinite(kstate->k))

static sb_error_t kalman(kalman_state *self, float measurement);

QueueHandle_t sensor_queue = NULL;

void poll_sensor(void) {
    static int16_t raw_xyz[3];
    sensor_data_t sample;
    while (BSP_ACCELERO_Init() != ACCELERO_OK) {
        osDelay(500);
    }
    osDelay(20);
    BSP_ACCELERO_AccGetXYZ(raw_xyz);

    kalman_state stateX = {.q = 0.1f,
                            .r = 0.1f,
                            .x = raw_xyz[0], // x acceleration
                            .p = 0.1f,
                            .k = 0.0f};
    kalman_state stateY = stateX;
    kalman_state stateZ = stateX;
    stateY.x = raw_xyz[1]; // y acceleration
    stateZ.x = raw_xyz[2]; // z acceleration
    for (;;) {
        osDelay(10);
        BSP_ACCELERO_AccGetXYZ(raw_xyz);
        sample.timestamp = xTaskGetTickCount(); // time of sensor reading

        sb_error_t error_X = kalman(&stateX, raw_xyz[0]);
        sb_error_t error_Y = kalman(&stateY, raw_xyz[1]);
        sb_error_t error_Z = kalman(&stateZ, raw_xyz[2]);
        if (error_X == SB_OK && error_Y == SB_OK && error_Z == SB_OK) {
            sample.x = (int16_t)lroundf(stateX.x); // round float to long
            sample.y = (int16_t)lroundf(stateY.x);
            sample.z = (int16_t)lroundf(stateZ.x);

            xQueueSend(sensor_queue, &sample,
                       0); // queue the sample, 0 means skip if queue is full
        }
    }
}

bool detect_flick(int16_t z) {
    static bool ready = true;
    static uint32_t last_flick_tick = 0;
    uint32_t now = HAL_GetTick();
    if ((now - last_flick_tick) < FLICK_COOLDOWN_MS) { return false; }

    if (ready && (z >= FLICK_THRESHOLD_HIGH)) {
        ready = false;
        last_flick_tick = now;
        return true; // Valid single flick
    }

    if (!ready && (z < FLICK_THRESHOLD_RESET)) { ready = true; }

    return false;
}

sb_error_t sensor_queue_init(void) {
    sensor_queue = xQueueCreate(5, sizeof(sensor_data_t));
    return (sensor_queue != NULL) ? SB_OK : SB_NO_INIT_ERROR;
}

static sb_error_t kalman(kalman_state *self, float measurement) {
    if (!isfinite(measurement) || !is_kstate_finite(self)) {
        return SB_OVERFLOW;
    }
    float new_p = self->p + self->q;
    float denominator = new_p + self->r;
    if (denominator == 0.0f) { return SB_ZERO_DIVISON; }
    float new_k = new_p / denominator;
    float new_x = self->x + new_k * (measurement - self->x);
    new_p = (1 - new_k) * new_p;

    if (!isfinite(new_x) || !isfinite(new_p) || !isfinite(new_k)) {
        return SB_OVERFLOW;
    }
    self->p = new_p;
    self->x = new_x;
    self->k = new_k;
    return SB_OK;
}
