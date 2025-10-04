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

#include "board.h"
#include "tone.h"
#include "trafficlight.h"

#if BOARD == 0
#include "board_setup.h"
#else
#include "board_setup_prod.h"
#endif

SoftTimer st_screen_timer;
Debounce btn_debounce;
UART_Driver uartd;

bool btn_debug = 0;
bool sys_tl = 0;
bool sys_bzr = 1;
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
        UART_mode(&uartd, UART_MODE_INT);
        return 0;
    }
    if (strcmp(argv[0], "off") == 0) {
        UART_mode(&uartd, UART_MODE_POLL);
        return 0;
    }

err:
    printf("Usage: set i on/off -- UART driver mode: interrupts(on) / polling(off)\n");
    return -1;
}

ts_t last_screen = 0;
ts_t last_screen_fps = 0;

void draw_screen() {
    screen_draw_begin();
    if (sys_bzr) {
        buzzer_display();
    } else if (sys_tl) {
        trafficlight_display();
    } else {
        screen_cursor(0, 0);
        screen_put_str("Hello!", 1, F16);
    }
    char msg[20];
    sprintf(msg, "%lufps", last_screen_fps);
    screen_cursor(80, 50);
    screen_put_str(msg, 1, F7);
    screen_draw_end();
}

/*
void on_uart_data(uint32_t cnt) {
    while (UART_avail(&uartd)) {
        char c = UART_read(&uartd);
        UART_putc(&uartd, c + ('A' - 'a'));
    }
}
*/

typedef enum {
    SI_IDLE, SI_KB, SI_KB_WAIT, SI_OLED, SI_OLED_WAIT
} I2CScheduleState;

I2CScheduleState i2c_state = SI_IDLE;

void schedule_tick() {
    switch (i2c_state) {
        case SI_IDLE:
            i2c_state = SI_KB;
            break;
        case SI_KB_WAIT:
            i2c_state = SI_OLED;
            break;
        case SI_OLED_WAIT:
            if (screen_i2c_free()) i2c_state = SI_IDLE;
            break;
        default: break;
    }
}

void i2c_update() {
    switch (i2c_state) {
        case SI_KB:
            if (need_kb()) keyboard_update();
            i2c_state = SI_KB_WAIT;
            break;
        case SI_OLED:
            screen_update();
            i2c_state = SI_OLED_WAIT;
            last_screen_fps = 1000 / (millis() - last_screen);
            last_screen = millis();
            break;
        default: break;
    }
}

void schedule_draw() {
    if (STimer_update(&st_screen_timer) == 0)
        draw_screen();
}

int main(void) {
    config();

    UART_init(&uartd, &huart, UART_MODE_INT, NULL);
    // UART_init(&uartd, &huart, UART_MODE_POLL, NULL);
    // UART_init(&uartd, &huart, UART_MODE_INT, on_uart_data);

    shell_init(&uartd);
    shell_register("sys", "sys bzr/tl - toggle subsystem state", cmd_sys);
    shell_register("set i", "set i on/off - toggle UART interrupts", cmd_set_int);

    Debounce_init(&btn_debounce, btn_handler, btn_get_ext, 50);
    Debounce_connect(&btn_debounce, BTN_INTERNAL_ID, BTN_GPIO_PORT, BTN_GPIO, true);
    for (int i = 0; i < 12; i++) Debounce_connect_ext(&btn_debounce, i);

    STimer_init(&st_screen_timer, 200);
    screen_init();

    keyboard_init();
    buzzer_init();
    buzzer_enable(sys_bzr);
    trafficlight_init();
    trafficlight_enable(sys_tl);

    while (1) {
        Debounce_analyze(&btn_debounce);
        UART_update(&uartd);
        shell_update();
        i2c_update();
        buzzer_update();
        trafficlight_update();
        schedule_draw();
    }
}
