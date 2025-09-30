#include <time.h>
#include "tone.h"
#include "io.h"

static uint8_t octave_num = 0;
static ts_t tone_play_time = 100;

int8_t buzzer_play_one(uint8_t note) {
    printf("Playing note %s of octave %d for %ld ms", NOTE_NAMES[note], octave_num + 1, tone_play_time);
    return 0;
}

int8_t buzzer_play_all() {
    printf("Playing all notes of octave %d", octave_num + 1);
    return 0;
}

int8_t buzzer_ch_octave(bool is_add) {
    uint8_t new_oct = octave_num + (is_add == 0 ? -1 : 1);
    if (new_oct > 6 || new_oct < 0) {
        printf("Error: Octave out of range 1-7\n");
        return -1;
    }
    octave_num = new_oct;
    printf("Buzzer new octave: %d\n", octave_num + 1);
    return 0;
}

int8_t buzzer_ch_time(bool is_add) {
    ts_t new_t = tone_play_time + (is_add == 0 ? -BZR_TIME_DIFF : BZR_TIME_DIFF);
    if (new_t < BZR_TIME_MIN || new_t > BZR_TIME_MAX) {
        printf("Error: Play time out of range [100;5000]ms\n");
        return -1;
    }
    tone_play_time = new_t;
    printf("Buzzer new play time: %ld\n", tone_play_time);
    return 0;
}

int8_t cmd_tone(uint8_t argc, char *argv[]) {
    if (argc == 0) {
        return buzzer_play_all();
    }
    if (argc == 1) {
        char cmd = argv[0][0];

        if (cmd >= '1' && cmd <= '7')
            return buzzer_play_one(cmd - '1');

        switch (cmd) {
            case '+':
                return buzzer_ch_octave(1);
            case '-':
                return buzzer_ch_octave(0);
            case 'A':
                return buzzer_ch_time(1);
            case 'a':
                return buzzer_ch_time(0);
        }
    }

    printf("Usage: t [cmd]\n");
    printf("       t +/-    -- adjust octave number\n");
    printf("       t A/a    -- adjust play time (A - inc by 100ms, a - dec by 100ms)\n");
    printf("       t 1-7    -- play one note (1 - Do, 7 - Si)\n");
    printf("       t        -- play notes from current octave\n");
    return -1;
}

void buzzer_update() {
}

