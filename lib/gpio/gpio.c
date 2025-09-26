#include "gpio.h"

#include <stdbool.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>

void Configure_GPIO(void) {
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_R, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_G, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_B, LL_GPIO_MODE_OUTPUT);

    LL_GPIO_SetPinMode(BTN_GPIO_PORT, BTN_GPIO, LL_GPIO_MODE_INPUT);
}

void LED_set(bool r, bool g, bool b) {
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_R, r);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_G, g);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_B, b);
}
