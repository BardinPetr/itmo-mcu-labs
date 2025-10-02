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
#include "trafficlight.h"

SoftTimer st_i2c_timer;
Debounce btn_debounce;
UART_Driver uartd;

bool btn_debug = 0;
bool sys_tl = 0;
bool sys_bzr = 0;
bool sys_time = 0;

bool need_kb() {
    return btn_debug || sys_bzr;
}

void btn_handler(uint8_t id, ButtonTransition dir) {
    if (dir == B_PRESS && id == BTN_INTERNAL_ID && sys_tl == 0) {
        btn_debug = !btn_debug;
        printf("KB debug mode: %s\n", btn_debug ? "on" : "off");
    }
    if (btn_debug) {
        printf("BTN%d %s\n", id, dir == B_PRESS ? "pressed" : "released");
        return;
    }
    if (dir != B_PRESS) return;
    if (sys_bzr)
        buzzer_handle_keyboard(id);
    if (sys_tl && id == BTN_INTERNAL_ID)
        tl_handle_button();
}

bool btn_get_ext(uint8_t id) {
    return kb_get(id);
}

int8_t cmd_sys(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "bzr") == 0) {
        sys_bzr = !sys_bzr;
        buzzer_enable(sys_bzr);
        return 0;
    }
    if (strcmp(argv[0], "tl") == 0) {
        sys_tl = !sys_tl;
        trafficlight_enable(sys_tl);
        return 0;
    }

err:
    printf("Usage: sys bzr/tl - toggle system state\n");
    printf("CURRENT: bzr=%d tl=%d\n", sys_bzr, sys_tl);
    return -1;
}

int8_t cmd_set_int(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "on") == 0) {
        UART_mode(&uartd, UART_MODE_IRQ);
        return 0;
    }
    if (strcmp(argv[0], "off") == 0) {
        UART_mode(&uartd, UART_MODE_POLLING);
        return 0;
    }

err:
    printf("Usage: set i on/off -- UART driver mode: interrupts(on) / polling(off)\n");
    return -1;
}

int8_t cmd_measure(uint8_t argc, char *argv[]) {
    sys_time = !sys_time;
    return 0;
}

int main(void) {
    config();

    UART_init(&uartd, &huart, UART_MODE_POLLING, NULL);
    // UART_init(&uartd, &huart, UART_MODE_POLLING, on_uart_data);
    shell_init(&uartd);
    shell_register("sys", 1, cmd_sys);
    shell_register("set i", 1, cmd_set_int);
    shell_register("measure", 0, cmd_measure);

    Debounce_init(&btn_debounce, btn_handler, btn_get_ext, 50);
    Debounce_connect(&btn_debounce, BTN_INTERNAL_ID, BTN_GPIO_PORT, BTN_GPIO, true);
    for (int i = 0; i < 12; i++) Debounce_connect_ext(&btn_debounce, i);

    // screen_init();
    buzzer_init();
    buzzer_enable(sys_bzr);
    trafficlight_init();
    trafficlight_enable(sys_tl);

    ts_t ltime = millis();
    while (1) {
        if (sys_time) {
            printf("T%lu\n", millis() - ltime);
            ltime = millis();
        }
        Debounce_analyze(&btn_debounce);
        UART_update(&uartd);
        shell_update();
        if (need_kb() != 0)
            keyboard_update();
        // screen_write();
        buzzer_update();
        trafficlight_update();
    }
}
