#include "debounce.h"

#include <stdio.h>
#include <time.h>

void Debounce_init(Debounce *self, DebounceCallback callback, DebounceBtnStateSource src, uint32_t debounce_delay) {
    self->callback = callback;
    self->buttons_cnt = 0;
    self->debounce_delay = debounce_delay;
    self->ext_source = src;

    for (uint8_t i = 0; i < DEBOUNCE_BTN_MAX; i++) {
        self->buttons[i].btn_id = DEBOUNCE_BTN_UNDEF;
        self->buttons[i].last_state = 0;
        self->buttons[i].current_state = 0;
        self->buttons[i].last_debounce_time = 0;
    }
}

void Debounce_connect(Debounce *self, uint8_t btn_id, GPIO_TypeDef *port, uint16_t pin, bool invert) {
    if (self->buttons_cnt >= DEBOUNCE_BTN_MAX) return;

    DebounceButton *btn = &self->buttons[self->buttons_cnt];
    if (btn->btn_id != DEBOUNCE_BTN_UNDEF) return;

    self->buttons_cnt++;
    btn->btn_id = btn_id;
    btn->port = port;
    btn->pin = pin;
    btn->invert = invert;
    btn->last_state = invert;
}

void Debounce_connect_ext(Debounce *self, uint8_t btn_id) {
    Debounce_connect(self, btn_id, NULL, -1, false);
}

static bool gpio_read(GPIO_TypeDef *port, uint16_t pin) {
    return HAL_GPIO_ReadPin(port, pin);
}

static void update_state(Debounce *self, uint8_t pos) {
    DebounceButton *btn = &self->buttons[pos];
    if (btn->btn_id == -1) return;

    bool state = false;
    if (btn->port == NULL && self->ext_source != NULL)
        state = self->ext_source(btn->btn_id);
    else if (btn->port != NULL)
        state = gpio_read(btn->port, btn->pin);

    btn->current_state = state;
}

void Debounce_analyze(Debounce *self) {
    ts_t ts = millis();

    for (uint8_t i = 0; i < self->buttons_cnt; i++) {
        DebounceButton *btn = &self->buttons[i];
        update_state(self, i);

        if (btn->current_state != btn->last_state) {
            if ((ts - btn->last_debounce_time) >= self->debounce_delay) {
                btn->last_state = btn->current_state;
                bool state = btn->current_state ^ btn->invert;
                self->callback(btn->btn_id, state ? B_PRESS : B_RELEASE);
            }
            btn->last_debounce_time = ts;
        }
    }
}

void Debounce_run(Debounce *self) {
}
