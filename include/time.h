#ifndef TIME_H
#define TIME_H

#include "stm32f4xx_hal.h"

typedef uint32_t ts_t;

inline ts_t millis(void) {
    return HAL_GetTick();
}

inline void sleep(uint32_t millis) {
    HAL_Delay(millis);
}

#endif //TIME_H
