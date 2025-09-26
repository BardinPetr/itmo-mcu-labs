#include "soft_timer.h"
#include "time.h"

void STimer_init(SoftTimer *self, uint32_t period) {
    self->period = period;
    self->lastCallTime = 0;
}

bool STimer_update(SoftTimer *self) {
    time_t ts = millis();
    if ((ts - self->lastCallTime) >= self->period) {
        self->lastCallTime = ts;
        return 0;
    }
    return -1;
}
