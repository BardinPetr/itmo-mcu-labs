#ifndef TONE_H
#define TONE_H

#define BZR_TIME_MIN   100
#define BZR_TIME_MAX   5000
#define BZR_TIME_DIFF  100
#include <stdbool.h>

static const float BASE_TONE[] = {16.352f, 18.354f, 20.602f, 21.827f, 24.500f, 27.500f, 30.868f};

static const char *NOTE_NAMES[] = {"do", "re", "mi", "fa", "sol", "la", "ti"};

void buzzer_update();

int8_t cmd_tone(uint8_t argc, char *argv[]);

int8_t buzzer_play_one(uint8_t note);

int8_t buzzer_play_all();

int8_t buzzer_ch_octave(bool is_add);

int8_t buzzer_ch_time(bool is_add);

#endif
