#ifndef SOFT_TIMER_H
#define SOFT_TIMER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t lastCallTime;
    uint32_t period;
} SoftTimer;

void STimer_init(SoftTimer *self, uint32_t period);

bool STimer_update(SoftTimer *self);

void STimer_reset(SoftTimer *self);

#endif // SOFT_TIMER_H
