#include "trafficlight.h"
#include "time.h"
#include "shell.h"
#include "soft_timer.h"
#include <io.h>
#include <errno.h>
#include <memory.h>
#include <stdlib.h>

static TlSysState sys_state = ST_RED;
static bool b_green_state = 0;
static ts_t switch_period_default = 2000;
static ts_t switch_period_red = 2000;
static SoftTimer stimer_switch_state;
static SoftTimer stimer_blink_green;
static uint8_t poll_mode = B_MOD_POLL;
static bool btn_mode = 0;
static bool running = false;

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


int8_t cmd_info(uint8_t argc, char *argv[]) {
    printf("Trafficlight State:\n");
    printf("STATE: %s\n", state_names[sys_state]);
    printf("| PERIOD MS | RED PERIOD MS | BTN MODE | INT MODE |\n");
    printf("| %-9lu | %-13lu | %-8d | %-8s |\n",
           switch_period_default,
           switch_period_red,
           btn_mode + 1,
           poll_mode == B_MOD_IRQ ? "INT" : "POLL");
    return 0;
}

int8_t cmd_set_btn_mode(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "1") == 0) {
        btn_mode = 0;
        return 0;
    }
    if (strcmp(argv[0], "2") == 0) {
        btn_mode = 1;
        return 0;
    }

err:
    printf("Usage: set mode 1/2\n");
    return -1;
}

int8_t cmd_set_period(uint8_t argc, char *argv[]) {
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
    switch_period_default = new_period;
    return 0;
}

int8_t cmd_set_irq(uint8_t argc, char *argv[]) {
    if (argc != 1) goto err;

    if (strcmp(argv[0], "on") == 0) {
        poll_mode = B_MOD_IRQ;
        return 0;
    }
    if (strcmp(argv[0], "off") == 0) {
        poll_mode = B_MOD_POLL;
        return 0;
    }

err:
    printf("Usage: set interrupts on/off\n");
    return -1;
}

void trafficlight_init() {
    STimer_init(&stimer_switch_state, 1000);
    STimer_init(&stimer_blink_green, 100);

    shell_register("?", 0, cmd_info);
    shell_register("set mode", 1, cmd_set_btn_mode);
    shell_register("set timeout", 1, cmd_set_period);
    shell_register("set interrupts", 1, cmd_set_irq);
}

void trafficlight_update() {
    if (running != 0) {
        sys_run();
        if (STimer_update(&stimer_switch_state) == 0)
            sys_transition();
    }
}

void trafficlight_enable(bool state) {
    running = state;
    if (!state)
        leds(0, 0, 0);
}
