#ifndef TRAFFICLIGHT_H
#define TRAFFICLIGHT_H
#include <stdbool.h>

typedef enum { B_MOD_POLL, B_MOD_IRQ } BtnMode;

typedef enum { ST_RED, ST_GREEN, ST_B_GREEN, ST_YELLOW } TlSysState;

static const char *state_names[] = {
    [ST_RED] = "red",
    [ST_GREEN] = "green",
    [ST_B_GREEN] = "blinking green",
    [ST_YELLOW] = "yellow"
};


void trafficlight_init(void);

void trafficlight_update(void);

void trafficlight_enable(bool state);

#endif //TRAFFICLIGHT_H
