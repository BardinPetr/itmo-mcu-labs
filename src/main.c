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
#include <errno.h>

#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"

#include "setup.h"
#include "io.h"
#include "tone.h"

typedef enum { ST_RED, ST_GREEN, ST_B_GREEN, ST_YELLOW } TlSysState;

typedef enum { B_MOD_POLL, B_MOD_IRQ } BtnMode;

static const char *tl_state_names[] = {
    [ST_RED] = "red",
    [ST_GREEN] = "green",
    [ST_B_GREEN] = "blinking green",
    [ST_YELLOW] = "yellow"
};

TlSysState tl_sys_state = ST_RED;
bool tl_b_green_state = 0;
ts_t tl_switch_period_default = 2000;
ts_t tl_switch_period_red = 2000;
uint8_t tl_poll_mode = B_MOD_POLL;
bool tl_btn_mode = 0;

SoftTimer stimer_switch_state;
SoftTimer stimer_blink_green;
Debounce btn_debounce;
UART_Driver uartd;

void sys_run() {
    switch (tl_sys_state) {
        case ST_RED:
            leds(1, 0, 0);
            break;

        case ST_GREEN:
            leds(0, 1, 0);
            break;

        case ST_B_GREEN:
            leds(0, tl_b_green_state, 0);
            if (STimer_update(&stimer_blink_green) == 0)
                tl_b_green_state = !tl_b_green_state;
            break;

        case ST_YELLOW:
            leds(1, 1, 0);
            break;
    }
}

void sys_transition() {
    switch (tl_sys_state) {
        case ST_RED:
            tl_sys_state = ST_GREEN;
            break;
        case ST_GREEN:
            tl_sys_state = ST_B_GREEN;
            break;
        case ST_B_GREEN:
            tl_sys_state = ST_YELLOW;
            break;
        case ST_YELLOW:
            tl_sys_state = ST_RED;
            break;
    }
}

void btn_handler(uint8_t id, ButtonTransition dir) {
    if (dir != B_PRESS) return;
    // printf("BTN%d pressed\n", id);
    switch (id) {
        case BTN_INTERNAL_ID:
            printf("INT BTN pressed\n");
            break;
        case 9: // 1
            buzzer_play_one(0);
            break;
        case 10: // 2
            buzzer_play_one(1);
            break;
        case 11: // 3
            buzzer_play_one(2);
            break;
        case 6: // 4
            buzzer_play_one(3);
            break;
        case 7: // 5
            buzzer_play_one(4);
            break;
        case 8: // 6
            buzzer_play_one(5);
            break;
        case 3: // 7
            buzzer_play_one(6);
            break;
        case 4: // 8
            buzzer_ch_octave(1);
            break;
        case 5: // 9
            buzzer_ch_time(1);
            break;
        case 0: // *
            buzzer_play_all();
            break;
        case 1: // 0
            buzzer_ch_octave(0);
            break;
        case 2: // #
            buzzer_ch_time(0);
            break;
    }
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

int8_t cmd_tl_info(uint8_t argc, char *argv[]) {
    printf("Trafficlight State:\n");
    printf("STATE: %s\n", tl_state_names[tl_sys_state]);
    printf("| PERIOD MS | RED PERIOD MS | BTN MODE | INT MODE |\n");
    printf("| %-9d | %-13d | %-8d | %-8s |\n",
           tl_switch_period_default,
           tl_switch_period_red,
           tl_btn_mode + 1,
           tl_poll_mode == B_MOD_IRQ ? "INT" : "POLL");
    return 0;
}

int8_t cmd_tl_set_btn_mode(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "1") == 0) {
        tl_btn_mode = 0;
        return 0;
    }
    if (strcmp(argv[0], "2") == 0) {
        tl_btn_mode = 1;
        return 0;
    }

err:
    printf("Usage: set mode 1/2\n");
    return -1;
}

int8_t cmd_tl_set_period(uint8_t argc, char *argv[]) {
    if (argc != 1) {
        printf("Usage: set timeout 1000\n");
        return -1;
    }

    errno = 0;
    ts_t new_period = strtol(argv[0], NULL, 10);
    if (errno != 0 || new_period < 100 || new_period > 100 * 1000) {
        printf("Invalid period. Enter integer value in milliseconds (range: 100ms-100s)\n");
        return -2;
    }
    tl_switch_period_default = new_period;
    return 0;
}

int8_t cmd_tl_set_irq(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "on") == 0) {
        tl_poll_mode = B_MOD_IRQ;
        return 0;
    }
    if (strcmp(argv[0], "off") == 0) {
        tl_poll_mode = B_MOD_POLL;
        return 0;
    }

err:
    printf("Usage: set interrupts on/off\n");
    return -1;
}


int main(void) {
    config();

    UART_init(&uartd, &huart, UART_MODE_IRQ, NULL);
    shell_init(&uartd);
    shell_register("?", 0, cmd_tl_info);
    shell_register("set mode", 1, cmd_tl_set_btn_mode);
    shell_register("set timeout", 1, cmd_tl_set_period);
    shell_register("set interrupts", 1, cmd_tl_set_irq);
    shell_register("t", 1, cmd_tone);

    STimer_init(&stimer_switch_state, 1000);
    STimer_init(&stimer_blink_green, 100);

    Debounce_init(&btn_debounce, btn_handler, btn_get_ext, 50);
    Debounce_connect(&btn_debounce, BTN_INTERNAL_ID, BTN_GPIO_PORT, BTN_GPIO, true);
    for (int i = 0; i < 12; i++) Debounce_connect_ext(&btn_debounce, i);

    // screen_init();

    while (1) {
        Debounce_analyze(&btn_debounce);
        Debounce_run(&btn_debounce);
        UART_update(&uartd);
        shell_update();
        keyboard_update();
        // screen_write();
        buzzer_update();

        if (STimer_update(&stimer_switch_state) == 0)
            sys_transition();
        sys_run();
    }
}
