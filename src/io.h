#ifndef IO_H
#define IO_H

#include <stdbool.h>
#include <stdio.h>
#include "stm32f4xx_ll_bus.h"

void pin_write(GPIO_TypeDef *GPIOx, uint32_t pin_mask, bool value);

void leds(bool r, bool g, bool y);

void buzzer(uint32_t freq);

HAL_StatusTypeDef pcf_write(uint8_t data);

HAL_StatusTypeDef pcf_read(uint8_t *data);

HAL_StatusTypeDef i2c_read(uint8_t addr, uint8_t *data, uint16_t size);

HAL_StatusTypeDef i2c_write(uint8_t addr, uint8_t *data, uint16_t size);

HAL_StatusTypeDef i2c_write_dma(uint8_t addr, uint8_t *data, uint16_t size);

#endif
