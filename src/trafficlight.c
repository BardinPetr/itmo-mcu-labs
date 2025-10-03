#include "trafficlight.h"
#include "time.h"
#include "shell.h"
#include "soft_timer.h"
#include <io.h>
#include <errno.h>
#include <memory.h>
#include <ssd1306.h>
#include <stdlib.h>

static TlSysState sys_state = ST_RED;
static bool b_green_state = 0;
static SoftTimer stimer_switch_default;
static SoftTimer stimer_switch_red;
static SoftTimer stimer_blink_green;
static ts_t default_red_time;
static bool btn_enabled = 1;
static bool running = false;
static bool next_short = false;
extern UART_Driver uartd;

static void tl_transition() {
    switch (sys_state) {
        case ST_RED:
            sys_state = ST_GREEN;
            if (next_short) {
                stimer_switch_red.period = default_red_time;
                next_short = false;
            }
            break;
        case ST_GREEN:
            sys_state = ST_B_GREEN;
            break;
        case ST_B_GREEN:
            sys_state = ST_YELLOW;
            break;
        case ST_YELLOW:
            sys_state = ST_RED;
            STimer_reset(&stimer_switch_red);
            break;
    }
    if (sys_state != ST_RED)
        STimer_reset(&stimer_switch_default);
}

void trafficlight_update() {
    if (running == 0) return;
    switch (sys_state) {
        case ST_RED:
            leds(1, 0, 0);
            if (STimer_update(&stimer_switch_red) == 0)
                tl_transition();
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
            leds(0, 0, 1);
            break;
    }

    if (sys_state != ST_RED && STimer_update(&stimer_switch_default) == 0)
        tl_transition();
}

void trafficlight_display() {
    char str[64];
    screen_cursor(0, 0);
    screen_put_str("trafficlight mode", 1, F7);

    screen_cursor(0, 20);
    screen_put_str(state_names[sys_state], 1, F7);

    ts_t period = sys_state == ST_RED ? stimer_switch_red.period : stimer_switch_default.period;
    ts_t last = sys_state == ST_RED ? stimer_switch_red.last_ts : stimer_switch_default.last_ts;
    sprintf(str, "%-5lu / %-5lu ms", millis() - last, period);
    screen_cursor(0, 30);
    screen_put_str(str, 1, F7);

    if (next_short) {
        screen_cursor(0, 40);
        screen_put_str("SHORT RED", 1, F7);
    }
}

int8_t cmd_info(uint8_t argc, char *argv[]) {
    printf("Trafficlight State:\n");
    printf("STATE: %s\n", state_names[sys_state]);
    printf("| PERIOD MS | RED PERIOD MS | BTN MODE | UART MODE |\n");
    printf("| %-9lu | %-13lu | %-8d | %-9s |\n",
           stimer_switch_default.period,
           default_red_time,
           btn_enabled + 1,
           uartd.mode == UART_MODE_INT ? "INT" : "POLL");
    return 0;
}

int8_t cmd_set_btn_mode(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "1") == 0) {
        btn_enabled = 1;
        return 0;
    }
    if (strcmp(argv[0], "2") == 0) {
        btn_enabled = 0;
        return 0;
    }

err:
    printf("Usage: set mode 1/2 -- button enable(1), disable(2)\n");
    return -1;
}

int8_t cmd_set_period(uint8_t argc, char *argv[]) {
    if (argc != 1) {
        printf("Usage: set t def 100 -- set default light time in seconds\n");
        return -1;
    }

    errno = 0;
    ts_t new_period = strtol(argv[0], NULL, 10);
    if (errno != 0 || new_period < 1 || new_period > 100) {
        printf("Invalid period. Enter integer value in seconds (range: 1s-100s)\n");
        return -2;
    }
    stimer_switch_default.period = new_period * 1000;
    return 0;
}

int8_t cmd_set_rperiod(uint8_t argc, char *argv[]) {
    if (argc != 1) {
        printf("Usage: set t red 100 -- set default red light time in seconds\n");
        return -1;
    }

    errno = 0;
    ts_t new_period = strtol(argv[0], NULL, 10);
    if (errno != 0 || new_period < 1 || new_period > 100) {
        printf("Invalid period. Enter integer value in seconds (range: 1s-100s)\n");
        return -2;
    }
    default_red_time = new_period * 1000;
    stimer_switch_red.period = default_red_time;
    return 0;
}

void trafficlight_init() {
    STimer_init(&stimer_switch_default, DEFAULT_PERIOD);
    default_red_time = DEFAULT_PERIOD * 4;
    STimer_init(&stimer_switch_red, default_red_time);
    STimer_init(&stimer_blink_green, 100);

    shell_register("?", "Get trafficlight current state", cmd_info);
    shell_register("set mode", "set mode 1/2 - enable trafficlight button", cmd_set_btn_mode);
    shell_register("set t red", "set t red 1 - set trafficlight RED default time", cmd_set_rperiod);
    shell_register("set t def", "set t def 1 - set trafficlight default time", cmd_set_period);
}

void trafficlight_enable(bool state) {
    running = state;
    if (!state)
        leds(0, 0, 0);
}

void tl_handle_button(void) {
    if (!btn_enabled ||
        next_short ||
        sys_state == ST_RED && (millis() - stimer_switch_red.last_ts) < stimer_switch_red.period / 4)
        return;
    next_short = 1;
    stimer_switch_red.period = stimer_switch_red.period / 4;
    printf("\nNext red time would be %lu instead of %lu\n", stimer_switch_red.period, default_red_time);
}
