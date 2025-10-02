#ifndef TRAFFICLIGHT_H
#define TRAFFICLIGHT_H
#include <stdbool.h>

#define DEFAULT_PERIOD 1000

typedef enum { ST_RED, ST_GREEN, ST_B_GREEN, ST_YELLOW } TlSysState;

static const char *state_names[] = {
    [ST_RED] = "red",
    [ST_GREEN] = "green",
    [ST_B_GREEN] = "blinking green",
    [ST_YELLOW] = "yellow"
};


void trafficlight_init(void);

void trafficlight_update(void);

void trafficlight_display(void);

void trafficlight_enable(bool state);

void tl_handle_button(void);

#endif //TRAFFICLIGHT_H
