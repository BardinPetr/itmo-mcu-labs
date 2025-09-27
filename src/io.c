#include <stdio.h>
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_dma.h"
#include "io.h"

extern TIM_HandleTypeDef htim5;
extern I2C_HandleTypeDef hi2c;
extern DMA_HandleTypeDef hi2c_dma_tx;

void leds(bool r, bool g, bool b) {
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_R, r);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_G, g);
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_B, b);
}

void buzzer(uint32_t freq) {
    if (freq == 0) {
        htim5.Instance->CCR1 = 0;
        return;
    }

    uint32_t APB1_timer_freq = 2 * HAL_RCC_GetPCLK1Freq();
    uint32_t period = APB1_timer_freq / freq;
    // printf("freq: %d  period: %u\n", freq, period);
    htim5.Instance->ARR = period;
    htim5.Instance->CCR1 = period / 2;
}

HAL_StatusTypeDef pcf_write(uint8_t data) {
    return HAL_I2C_Master_Transmit(&hi2c, PCF8574_ADDRESS, &data, 1, 100);
}

HAL_StatusTypeDef pcf_read(uint8_t *data) {
    return HAL_I2C_Master_Receive(&hi2c, PCF8574_ADDRESS, data, 1, 100);
}

HAL_StatusTypeDef i2c_write(uint8_t addr, uint8_t *data, uint16_t size) {
    return HAL_I2C_Master_Transmit(&hi2c, addr, data, size, 100);
}

HAL_StatusTypeDef i2c_write_dma(uint8_t addr, uint8_t *data, uint16_t size) {
    return HAL_I2C_Master_Transmit_DMA(&hi2c, addr, data, size);
}

HAL_StatusTypeDef i2c_read(uint8_t addr, uint8_t *data, uint16_t size) {
    return HAL_I2C_Master_Receive(&hi2c, addr, data, size, 100);
}

void DMA1_Stream6_IRQHandler(void) {
    HAL_DMA_IRQHandler(&hi2c_dma_tx);
}

void I2C1_EV_IRQHandler(void) {
    HAL_I2C_EV_IRQHandler(&hi2c);
}

void I2C1_ER_IRQHandler(void) {
    HAL_I2C_ER_IRQHandler(&hi2c);
}
