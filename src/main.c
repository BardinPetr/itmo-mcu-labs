#include <gpio.h>
#include <soft_timer.h>
#include <debounce.h>
#include <stdbool.h>
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"


typedef enum { ST_RED, ST_GREEN, ST_B_GREEN, ST_YELLOW } SysState;

SysState sys_state = ST_RED;

typedef enum { EVENT_TICK, EVENT_CLICK } SysEvent;

static SoftTimer stimer_switch_state;
static SoftTimer stimer_blink_green;
static Debounce btn_debounce;

static bool b_green_state = 0;

void SystemClock_Config(void) {
    HAL_Init();
    LL_RCC_HSE_EnableBypass();
    LL_RCC_HSE_Enable();
    while (LL_RCC_HSE_IsReady() != 1);

    LL_FLASH_SetLatency(LL_FLASH_LATENCY_3);

    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_8, 400, LL_RCC_PLLP_DIV_4);
    LL_RCC_PLL_Enable();
    while (LL_RCC_PLL_IsReady() != 1);

    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL);

    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

    HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 100);
}

void SysTick_Handler(void) {
    HAL_IncTick();
    HAL_SYSTICK_IRQHandler();
}

void sys_run() {
    switch (sys_state) {
        case ST_RED:
            LED_set(1, 0, 0);
            break;

        case ST_GREEN:
            LED_set(0, 1, 0);
            break;

        case ST_B_GREEN:
            LED_set(0, b_green_state, 0);
            if (STimer_update(&stimer_blink_green) == 0)
                b_green_state = !b_green_state;
            break;

        case ST_YELLOW:
            LED_set(1, 1, 0);
            break;
    }
}

void sys_transition() {
    switch (sys_state) {
        case ST_RED:
            sys_state = ST_GREEN;
            break;
        case ST_GREEN:
            sys_state = ST_B_GREEN;
            break;
        case ST_B_GREEN:
            sys_state = ST_YELLOW;
            break;
        case ST_YELLOW:
            sys_state = ST_RED;
            break;
    }
}

void btn_handler(uint8_t id, ButtonTransition dir) {
    if (dir != B_PRESS) return;
}

bool btn_get_ext(uint8_t id) {
    return false;
}

int main(void) {
    SystemClock_Config();
    Configure_GPIO();

    STimer_init(&stimer_switch_state, 1000);
    STimer_init(&stimer_blink_green, 100);

    Debounce_init(&btn_debounce, btn_handler, btn_get_ext, 50);
    Debounce_connect(&btn_debounce, 0, BTN_GPIO_PORT, BTN_GPIO);

    while (1) {
        Debounce_analyze(&btn_debounce);
        Debounce_run(&btn_debounce);

        if (STimer_update(&stimer_switch_state) == 0)
            sys_transition();

        sys_run();
    }
}
