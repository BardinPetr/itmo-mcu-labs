#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>


#define LED_GPIO_PORT   GPIOA
#define LED_GPIO_R      LL_GPIO_PIN_7
#define LED_GPIO_G      LL_GPIO_PIN_5
#define LED_GPIO_B      LL_GPIO_PIN_6

#define BTN_GPIO_PORT   GPIOC
#define BTN_GPIO        LL_GPIO_PIN_13

void Configure_GPIO(void);

void LED_set(bool r, bool g, bool b);

#endif //GPIO_H
