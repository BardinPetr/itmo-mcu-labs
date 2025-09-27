#include <stdbool.h>
#include <stdlib.h>
#include <math.h>

#include <soft_timer.h>
#include <debounce.h>
#include <stdio.h>
#include <uart.h>
#include <shell.h>
#include <keyboard.h>
#include <ssd1306.h>
#include <time.h>

#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"

#include "setup.h"
#include "io.h"

typedef enum { ST_RED, ST_GREEN, ST_B_GREEN, ST_YELLOW } SysState;

typedef enum { EVENT_TICK, EVENT_CLICK } SysEvent;

SysState sys_state = ST_RED;
bool b_green_state = 0;

SoftTimer stimer_switch_state;
SoftTimer stimer_blink_green;
Debounce btn_debounce;
UART_Driver uartd;

void sys_run() {
    switch (sys_state) {
        case ST_RED:
            leds(1, 0, 0);
            break;

        case ST_GREEN:
            leds(0, 1, 0);
            break;

        case ST_B_GREEN:
            leds(0, b_green_state, 0);
            if (STimer_update(&stimer_blink_green) == 0)
                b_green_state = !b_green_state;
            break;

        case ST_YELLOW:
            leds(1, 1, 0);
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
    printf("BTN%d pressed\n", id);
    // printf("BTN%d %s\n", id, dir == B_PRESS ? "Pressed" : "Released");
}

bool btn_get_ext(uint8_t id) {
    return kb_get(id);
}

// void on_uart_data(uint32_t cnt) {
//     while (UART_avail(&uartd)) {
//         char c = UART_read(&uartd);
//         UART_putc(&uartd, c);
//     }
// }

void check(uint8_t argc, char *argv[]) {
    printf("*%d\n", argc);
    for (int j = 0; j < argc; j++) {
        printf("<%s>\n", argv[j]);
    }
}

int main(void) {
    config();

    UART_init(&uartd, &huart, UART_MODE_IRQ, NULL);
    shell_init(&uartd);
    shell_register("?", 0, check);
    shell_register("set mode", 0, check);
    shell_register("set timeout", 0, check);
    shell_register("set interrupts", 0, check);

    STimer_init(&stimer_switch_state, 1000);
    STimer_init(&stimer_blink_green, 100);

    Debounce_init(&btn_debounce, btn_handler, btn_get_ext, 50);
    Debounce_connect(&btn_debounce, 17, BTN_GPIO_PORT, BTN_GPIO, true);
    for (int i = 0; i < 12; i++)
        Debounce_connect_ext(&btn_debounce, i);

    screen_init();

    int a = 0;
    int b = 0;
    float q = 0;
    while (true) {
        screen_fill(0);
        screen_rect(a, b, a, b / 2, 1);
        screen_draw_circle_float(a, b, a, 1);
        screen_write();
        sleep(100);

        a += 1;
        b += 1;
        a = a % SSD1306_WIDTH;
        b = b % SSD1306_HEIGHT;
    }


    while (true);

    // HAL_Delay(1000);
    // SSD1306_DrawPixel(10, 10, SSD1306_COLOR_WHITE);
    // SSD1306_DrawPixel(11, 10, SSD1306_COLOR_WHITE);
    // SSD1306_DrawPixel(10, 11, SSD1306_COLOR_WHITE);
    // SSD1306_DrawPixel(11, 11, SSD1306_COLOR_WHITE);


    // int32_t base[] = {16, 18, 20, 21, 24, 27, 30};
    // for (int oct = 0; oct < 9; oct++) {
    //     for (int note = 0; note < 7; note++) {
    //         buzzer(base[note] << oct);
    //         HAL_Delay(500);
    //         buzzer(0);
    //         HAL_Delay(100);
    //     }
    // }

    while (1) {
        Debounce_analyze(&btn_debounce);
        Debounce_run(&btn_debounce);
        UART_update(&uartd);
        shell_update();
        // keyboard_update();

        if (STimer_update(&stimer_switch_state) == 0)
            sys_transition();
        sys_run();
    }
}
