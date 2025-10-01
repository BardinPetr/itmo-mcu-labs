#include "soft_timer.h"
#include "time.h"

void STimer_init(SoftTimer *self, uint32_t period) {
    self->period = period;
    self->lastCallTime = millis();
}

bool STimer_update(SoftTimer *self) {
    ts_t ts = millis();
    if ((ts - self->lastCallTime) >= self->period) {
        self->lastCallTime = ts;
        return 0;
    }
    return -1;
}

void STimer_reset(SoftTimer *self) {
    self->lastCallTime = millis();
}