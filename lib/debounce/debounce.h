#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#define DEBOUNCE_BTN_MAX 32
#define DEBOUNCE_BTN_UNDEF 255

#include <stdint.h>
#include <stdbool.h>
#include <stm32f4xx_ll_gpio.h>

typedef enum {
    B_PRESS, B_RELEASE, NONE
} ButtonTransition;

typedef void (*DebounceCallback)(uint8_t btn_id, ButtonTransition dir);

typedef bool (*DebounceBtnStateSource)(uint8_t);

typedef struct {
    uint8_t btn_id;
    GPIO_TypeDef *port;
    uint16_t pin;
    uint32_t last_state;
    uint32_t current_state;
    uint32_t last_debounce_time;
    bool invert;
} DebounceButton;

typedef struct {
    DebounceCallback callback;
    DebounceBtnStateSource ext_source;
    DebounceButton buttons[DEBOUNCE_BTN_MAX];
    uint8_t buttons_cnt;
    uint32_t debounce_delay;
} Debounce;


void Debounce_init(Debounce *self, DebounceCallback callback, DebounceBtnStateSource src, uint32_t debounce_delay);

void Debounce_connect(Debounce *self, uint8_t btn_id, GPIO_TypeDef *port, uint16_t pin, bool invert);

void Debounce_connect_ext(Debounce *self, uint8_t btn_id);

void Debounce_analyze(Debounce *self);

void Debounce_run(Debounce *self);

#endif //DEBOUNCE_H
