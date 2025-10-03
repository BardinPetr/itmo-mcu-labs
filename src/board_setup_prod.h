#ifndef SETUP_H
#define SETUP_H

#include <string.h>

#include "stm32f4xx_ll_rcc.h"

#include "board.h"
#include "io.h"

UART_HandleTypeDef huart;
TIM_HandleTypeDef htim;
TIM_HandleTypeDef htim_sw;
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
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSIState = RCC_HSI_OFF;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 15;
    osc.PLL.PLLN = 144;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 4;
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
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_3) != HAL_OK)
        Error_Handler();

    HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 1000);
    HAL_RCC_EnableCSS();
}

void SysTick_Handler(void) {
    HAL_IncTick();
    HAL_SYSTICK_IRQHandler();
}

void gpio_mode(GPIO_TypeDef *GPIOx, uint32_t pin_mask, bool is_output) {
    uint32_t mask_pos = POSITION_VAL(pin_mask) * 2;
    GPIOx->MODER &= ~(0b11 << mask_pos);
    GPIOx->MODER |= (is_output ? 0b01 : 0b00) << mask_pos;
}

void Configure_GPIO(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN |
            RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOHEN;

    gpio_mode(LED_GPIO_PORT, LED_GPIO_R, true);
    gpio_mode(LED_GPIO_PORT, LED_GPIO_G, true);
    gpio_mode(LED_GPIO_PORT, LED_GPIO_Y, true);
    gpio_mode(BTN_GPIO_PORT, BTN_GPIO, false);
}

void Configure_Alt(void) {
    GPIO_InitTypeDef ginit = {0};
    ginit.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    ginit.Mode = GPIO_MODE_AF_PP;
    ginit.Alternate = GPIO_AF8_USART6;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOC, &ginit);

    ginit.Pin = BZR_GPIO;
    ginit.Mode = GPIO_MODE_AF_PP;
    ginit.Alternate = BZR_AF;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BZR_GPIO_PORT, &ginit);

    // I2C1 PB8/SCL PB9/SDA
    ginit.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    ginit.Mode = GPIO_MODE_AF_OD;
    ginit.Alternate = GPIO_AF4_I2C1;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOB, &ginit);
}

void Configure_UART(void) {
    huart.Instance = BRD_UART;
    huart.Init.BaudRate = 57600;
    huart.Init.WordLength = UART_WORDLENGTH_8B;
    huart.Init.StopBits = UART_STOPBITS_1;
    huart.Init.Parity = UART_PARITY_NONE;
    huart.Init.Mode = UART_MODE_TX_RX;
    huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart.Init.OverSampling = UART_OVERSAMPLING_8;

    BRD_UART_EN();
    while (HAL_UART_Init(&huart) != HAL_OK);

    HAL_NVIC_SetPriority(BRD_UART_IRQ, 0, 0);
}

void USART6_IRQHandler(void) {
    HAL_UART_IRQHandler(&huart);
}

void Configure_TIM(void) {
    // pwm timer
    BZR_TIM_EN();

    htim.Instance = BZR_TIM;
    htim.Init.Prescaler = 0;
    htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim.Init.Period = 0;
    htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim.Init.RepetitionCounter = 0;
    if (HAL_TIM_PWM_Init(&htim) != HAL_OK) Error_Handler();

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim, &oc, BZR_TIM_CH) != HAL_OK) Error_Handler();

    HAL_TIM_PWM_Start(&htim, BZR_TIM_CH);

    // software int timer
    __HAL_RCC_TIM7_CLK_ENABLE();

    uint32_t tim_clk_khz = HAL_RCC_GetPCLK1Freq() * 2 / 1000; // 60 kHz
    htim_sw.Instance = TIM7;
    htim_sw.Init.Prescaler = tim_clk_khz; // tick each ms
    htim_sw.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim_sw.Init.Period = 50; // ms
    if (HAL_TIM_Base_Init(&htim_sw) != HAL_OK) Error_Handler();
    if (HAL_TIM_Base_Start_IT(&htim_sw) != HAL_OK) Error_Handler();

    TIM_MasterConfigTypeDef htim7_mc = {0};
    htim7_mc.MasterOutputTrigger = TIM_TRGO_UPDATE;
    htim7_mc.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim_sw, &htim7_mc) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(TIM7_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM7_IRQn);
}

void schedule_tick();

void TIM7_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim_sw);
    schedule_tick();
}

void Configure_I2C_DMA(void) {
    __HAL_RCC_DMA1_CLK_ENABLE();

    hi2c_dma_tx.Instance = DMA1_Stream6;
    hi2c_dma_tx.Init.Channel = DMA_CHANNEL_1;
    hi2c_dma_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hi2c_dma_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hi2c_dma_tx.Init.MemInc = DMA_MINC_ENABLE;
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

    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c, I2C_ANALOGFILTER_ENABLE) != HAL_OK) Error_Handler();
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c, 0) != HAL_OK) Error_Handler();

    HAL_RCC_EnableCSS();
    Configure_I2C_DMA();
}

void config() {
    HAL_Init();

    SystemClock_Config();
    Configure_GPIO();
    Configure_Alt();
    Configure_TIM();
    Configure_I2C();
    Configure_UART();
}

#endif
