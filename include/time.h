#ifndef TIME_H
#define TIME_H

#include "stm32f4xx_hal.h"

typedef uint32_t ts_t;

inline ts_t millis(void) {
    return HAL_GetTick();
}

#endif //TIME_H
