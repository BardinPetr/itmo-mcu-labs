#ifndef BOARD_H
#define BOARD_H

// #define BOARD 0 // DEV
#define BOARD 1 // PROD


/* FIXED CONSTANTS */
#define BTN_INTERNAL_ID     17


/* DEV BOARD SECTION */
#if BOARD == 0

#define LED_GPIO_PORT       GPIOA
#define LED_GPIO_R          LL_GPIO_PIN_7
#define LED_GPIO_G          LL_GPIO_PIN_5
#define LED_GPIO_Y          LL_GPIO_PIN_6

#define BTN_GPIO_PORT       GPIOC
#define BTN_GPIO            LL_GPIO_PIN_13

#define KB_I2C_ADDRESS      (0x20 << 1)
#define SSD1306_I2C_ADDR    (0x3C << 1)

#define BRD_UART            USART2
#define BRD_UART_EN         __HAL_RCC_USART2_CLK_ENABLE
#define BRD_UART_IRQ        USART2_IRQn

#define BZR_GPIO            GPIO_PIN_0
#define BZR_GPIO_PORT       GPIOA
#define BZR_AF              GPIO_AF2_TIM5
#define BZR_TIM             TIM5
#define BZR_TIM_CH          TIM_CHANNEL_1
#define BZR_TIM_EN          __HAL_RCC_TIM5_CLK_ENABLE
#endif


/* SDKM BOARD SECTION */
#if BOARD == 1

#define LED_GPIO_PORT       GPIOD
#define LED_GPIO_R          GPIO_PIN_15
#define LED_GPIO_Y          GPIO_PIN_14
#define LED_GPIO_G          GPIO_PIN_13

#define BTN_GPIO_PORT       GPIOC
#define BTN_GPIO            GPIO_PIN_15

#define BZR_GPIO            GPIO_PIN_5
#define BZR_GPIO_PORT       GPIOA
#define BZR_AF              GPIO_AF1_TIM2
#define BZR_TIM             TIM2
#define BZR_TIM_EN          __HAL_RCC_TIM2_CLK_ENABLE
#define BZR_TIM_CH          TIM_CHANNEL_1

#define EXP_I2C_ADDRESS     0xE0
#define KB_I2C_ADDRESS      0xE2
#define SSD1306_I2C_ADDR    0x78

#define BRD_UART            USART6
#define BRD_UART_EN         __HAL_RCC_USART6_CLK_ENABLE
#define BRD_UART_IRQ        USART6_IRQn

#endif

#endif //BOARD_H
