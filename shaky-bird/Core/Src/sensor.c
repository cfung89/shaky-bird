#include <arm_math.h>
#include <cmsis_os.h>

#include "sensor.h"
#include "shakybird.h"

QueueHandle_t sensor_queue = NULL;

void poll_sensor(void) {
    for (;;) {
        osDelay(100);
    }
}

sb_error_t sensor_queue_init(void) {
    sensor_queue = xQueueCreate(5, sizeof(sensor_data_t));
    return (sensor_queue != NULL) ? SB_OK : SB_NO_INIT_ERROR;
}

sb_error_t _kalman(_kalman_state *self, float measurement) {
    if (!isfinite(measurement) || !_is_kstate_finite(self)) {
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
