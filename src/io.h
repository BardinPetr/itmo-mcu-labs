#define LED_GPIO_PORT   GPIOA
#define LED_GPIO_R      LL_GPIO_PIN_7
#define LED_GPIO_G      LL_GPIO_PIN_5
#define LED_GPIO_B      LL_GPIO_PIN_6

#define BTN_GPIO_PORT   GPIOC
#define BTN_GPIO        LL_GPIO_PIN_13

#include <stdbool.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>

void LED_set(bool r, bool g, bool b) {
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_R, r);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_G, g);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_B, b);
}
