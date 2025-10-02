#include "soft_timer.h"
#include "time.h"

void STimer_init(SoftTimer *self, uint32_t period) {
    self->period = period;
    self->last_ts = millis();
}

bool STimer_update(SoftTimer *self) {
    ts_t ts = millis();
    if ((ts - self->last_ts) >= self->period) {
        self->last_ts = ts;
        return 0;
    }
    return -1;
}

void STimer_reset(SoftTimer *self) {
    self->last_ts = millis();
}