#ifndef TONE_H
#define TONE_H

#define BZR_TIME_MIN   100
#define BZR_TIME_MAX   5000
#define BZR_TIME_DIFF  100
#include <stdbool.h>

typedef enum {
    BS_IDLE, BS_OFF, BS_SINGLE, BS_MULTI
} BuzzerState;

static const uint32_t TONES[][7] = {
    {16, 18, 20, 21, 24, 27, 30},
    {32, 36, 41, 43, 49, 55, 61},
    {65, 73, 82, 87, 98, 110, 123},
    {130, 146, 164, 174, 196, 220, 246},
    {261, 293, 329, 349, 392, 440, 493},
    {523, 587, 659, 698, 784, 880, 987},
    {1046, 1174, 1318, 1396, 1568, 1760, 1975},
    {2093, 2349, 2637, 2793, 3136, 3520, 3951},
    {4186, 4698, 5274, 5587, 6272, 7040, 7902}
};

static const char *NOTE_NAMES[] = {"do", "re", "mi", "fa", "sol", "la", "ti"};

void buzzer_update();

void buzzer_display();

void buzzer_init();

void buzzer_enable(bool state);

int8_t cmd_tone(uint8_t argc, char *argv[]);

int8_t buzzer_play_one(uint8_t note);

int8_t buzzer_play_all();

int8_t buzzer_ch_octave(bool is_add);

int8_t buzzer_ch_time(bool is_add);

void buzzer_handle_keyboard(uint8_t id);

#endif
