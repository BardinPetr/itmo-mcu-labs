#ifndef SETUP_H
#define SETUP_H

#include <string.h>

#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"

#include "io.h"

UART_HandleTypeDef huart;
TIM_HandleTypeDef htim5;
I2C_HandleTypeDef hi2c;
DMA_HandleTypeDef hi2c_dma_tx;

void Error_Handler(void) {
    __disable_irq();
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_G, 1);
    while (1) {
    }
}

void SystemClock_Config(void) {
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 8;
    osc.PLL.PLLN = 180;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_HCLK
                    | RCC_CLOCKTYPE_SYSCLK
                    | RCC_CLOCKTYPE_PCLK1
                    | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK)
        Error_Handler();

    HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 1000);
}

void SysTick_Handler(void) {
    HAL_IncTick();
    HAL_SYSTICK_IRQHandler();
}

void UART_Init(void) {
    huart.Instance = USART2;
    huart.Init.BaudRate = 57600;
    huart.Init.WordLength = UART_WORDLENGTH_8B;
    huart.Init.StopBits = UART_STOPBITS_1;
    huart.Init.Parity = UART_PARITY_NONE;
    huart.Init.Mode = UART_MODE_TX_RX;
    huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart.Init.OverSampling = UART_OVERSAMPLING_16;

    __HAL_RCC_USART2_CLK_ENABLE();
    while (HAL_UART_Init(&huart) != HAL_OK);

    HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void) {
    HAL_UART_IRQHandler(&huart);
}

void Configure_GPIO(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    // LED / BTN
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_R, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_G, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_B, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(BTN_GPIO_PORT, BTN_GPIO, LL_GPIO_MODE_INPUT);

    // USART2 (PA2/TX & PA2/RX)
    GPIO_InitTypeDef ginit = {0};
    ginit.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    ginit.Mode = GPIO_MODE_AF_PP;
    ginit.Alternate = GPIO_AF7_USART2;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOA, &ginit);

    // TIM5 CH1 PA0 PWM
    ginit.Pin = GPIO_PIN_0;
    ginit.Mode = GPIO_MODE_AF_PP;
    ginit.Alternate = GPIO_AF2_TIM5;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &ginit);

    // I2C1 PB8/SCL PB9/SDA
    ginit.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    ginit.Mode = GPIO_MODE_AF_OD;
    ginit.Alternate = GPIO_AF4_I2C1;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOB, &ginit);
}


void Configure_TIM(void) {
    __HAL_RCC_TIM5_CLK_ENABLE();

    htim5.Instance = TIM5;
    htim5.Init.Prescaler = 0;
    htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim5.Init.Period = 0;
    htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim5.Init.RepetitionCounter = 0;
    if (HAL_TIM_PWM_Init(&htim5) != HAL_OK) Error_Handler();

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim5, &oc, TIM_CHANNEL_1) != HAL_OK) Error_Handler();

    HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_1);
}

void Configure_I2C_DMA(void) {
    __HAL_RCC_DMA1_CLK_ENABLE();

    hi2c_dma_tx.Instance = DMA1_Stream6;
    hi2c_dma_tx.Init.Channel = DMA_CHANNEL_1;
    hi2c_dma_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hi2c_dma_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hi2c_dma_tx.Init.MemInc = DMA_MINC_ENABLE; // mem inc mode
    hi2c_dma_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hi2c_dma_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hi2c_dma_tx.Init.Mode = DMA_NORMAL;
    hi2c_dma_tx.Init.Priority = DMA_PRIORITY_LOW;
    hi2c_dma_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hi2c_dma_tx) != HAL_OK) Error_Handler();

    __HAL_LINKDMA(&hi2c, hdmatx, hi2c_dma_tx);

    HAL_NVIC_SetPriority(I2C1_EV_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(I2C1_EV_IRQn);
    HAL_NVIC_SetPriority(I2C1_ER_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(I2C1_ER_IRQn);
    HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);
}

void Configure_I2C(void) {
    __HAL_RCC_I2C1_CLK_ENABLE();

    hi2c.Instance = I2C1;
    hi2c.Init.ClockSpeed = 400000;
    hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c.Init.OwnAddress1 = 0;
    hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c.Init.OwnAddress2 = 0;
    hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c) != HAL_OK) Error_Handler();
    Configure_I2C_DMA();
}

void config() {
    HAL_Init();

    SystemClock_Config();
    Configure_GPIO();
    Configure_TIM();
    Configure_I2C();
    UART_Init();
}

#endif
