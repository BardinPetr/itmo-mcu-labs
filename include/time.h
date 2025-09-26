#ifndef TIME_H
#define TIME_H

#include "stm32f4xx_hal.h"

typedef uint32_t time_t;

inline time_t millis(void) {
    return HAL_GetTick();
}

#endif //TIME_H
