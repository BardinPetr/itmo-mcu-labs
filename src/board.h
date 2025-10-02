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

#define BTN_GPIO_PORT       GPIOC
#define BTN_GPIO            LL_GPIO_PIN_13

#define KB_I2C_ADDRESS      (0x20 << 1)
#define SSD1306_I2C_ADDR    (0x3C << 1)

#define BRD_UART            USART2
#define BRD_UART_EN         __HAL_RCC_USART2_CLK_ENABLE
#define BRD_UART_IRQ        USART2_IRQn

#endif


/* REAL BOARD SECTION */
#if BOARD == 1

#define LED_GPIO_PORT       GPIOD
#define LED_GPIO_R          LL_GPIO_PIN_7 // TODO
#define LED_GPIO_G          LL_GPIO_PIN_13

// TODO
#define BTN_GPIO_PORT       GPIOC
#define BTN_GPIO            LL_GPIO_PIN_13

// TODO
#define KB_I2C_ADDRESS     (0x20 << 1)
#define SSD1306_I2C_ADDR    (0x3C << 1)

// TODO
#define BRD_UART            USART2
#define BRD_UART_EN         __HAL_RCC_USART2_CLK_ENABLE
#define BRD_UART_IRQ        USART2_IRQn

#endif

#endif //BOARD_H
