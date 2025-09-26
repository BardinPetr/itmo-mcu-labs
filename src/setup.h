#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"

#include "io.h"

static UART_HandleTypeDef huart;


void Error_Handler(void) {
    __disable_irq();
    while (1) {
    }
}

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    // LED / BTN
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_R, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_G, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(LED_GPIO_PORT, LED_GPIO_B, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(BTN_GPIO_PORT, BTN_GPIO, LL_GPIO_MODE_INPUT);

    // USART2 (PA2/TX & PA2/RX)
    GPIO_InitTypeDef ginit = {0};
    ginit.Mode = GPIO_MODE_AF_PP;
    ginit.Pull = GPIO_NOPULL;
    ginit.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    ginit.Alternate = GPIO_AF7_USART2;

    ginit.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOA, &ginit);
    ginit.Pin = GPIO_PIN_3;
    HAL_GPIO_Init(GPIOA, &ginit);
}

void config() {
    HAL_Init();

    SystemClock_Config();
    Configure_GPIO();
    UART_Init();
}
