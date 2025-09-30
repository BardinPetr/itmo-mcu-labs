#ifndef IO_H
#define IO_H

#define min(a,b) (((a)<(b))?(a):(b))
#define max(a,b) (((a)>(b))?(a):(b))

#define LED_GPIO_PORT       GPIOA
#define LED_GPIO_R          LL_GPIO_PIN_7
#define LED_GPIO_G          LL_GPIO_PIN_5
#define LED_GPIO_B          LL_GPIO_PIN_6

#define BTN_GPIO_PORT       GPIOC
#define BTN_GPIO            LL_GPIO_PIN_13

#define BTN_INTERNAL_ID          17

#define PCF8574_ADDRESS     (0x20 << 1)

#define SSD1306_I2C_ADDR    (0x3C << 1)

#include <stdbool.h>
#include <stdio.h>
#include "stm32f4xx_ll_bus.h"


void leds(bool r, bool g, bool b);

void buzzer(uint32_t freq);

HAL_StatusTypeDef pcf_write(uint8_t data);

HAL_StatusTypeDef pcf_read(uint8_t *data);

HAL_StatusTypeDef i2c_read(uint8_t addr, uint8_t *data, uint16_t size);

HAL_StatusTypeDef i2c_write(uint8_t addr, uint8_t *data, uint16_t size);

HAL_StatusTypeDef i2c_write_dma(uint8_t addr, uint8_t *data, uint16_t size);

#endif
