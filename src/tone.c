#include <soft_timer.h>
#include <time.h>
#include "tone.h"

#include <shell.h>
#include <ssd1306.h>

#include "io.h"

static BuzzerState state = BS_IDLE;
static uint8_t current_note = 0;
static uint8_t octave_num = 5;
static bool running = false;

static SoftTimer stimer_note;

static void set_freq() {
    uint32_t tone = TONES[octave_num][current_note];
    printf("Playing note %s [%luHz] of octave %d for %lu ms\n",
           NOTE_NAMES[current_note], tone, octave_num + 1, stimer_note.period);
    buzzer(tone);
}

static int8_t assert_off() {
    if (state == BS_IDLE) return 0;
    printf("Error: Buzzer already on\n");
    return -1;
}

int8_t buzzer_play_one(uint8_t note) {
    if (assert_off() != 0) return -1;
    STimer_reset(&stimer_note);
    current_note = note;
    state = BS_SINGLE;
    set_freq();
    return 0;
}

int8_t buzzer_play_all() {
    if (assert_off() != 0) return -1;
    STimer_reset(&stimer_note);
    current_note = 0;
    state = BS_MULTI;
    set_freq();
    printf("Playing all notes of octave %d\n", octave_num + 1);
    return 0;
}

int8_t buzzer_ch_octave(bool is_add) {
    if (assert_off() != 0) return -1;
    uint8_t new_oct = octave_num + (is_add == 0 ? -1 : 1);
    if (new_oct > 8 || new_oct < 0) {
        printf("Error: Octave out of range 1-7\n");
        return -1;
    }
    octave_num = new_oct;
    printf("Buzzer new octave: %d\n", octave_num + 1);
    return 0;
}

int8_t buzzer_ch_time(bool is_add) {
    if (assert_off() != 0) return -1;
    ts_t new_t = stimer_note.period + (is_add == 0 ? -BZR_TIME_DIFF : BZR_TIME_DIFF);
    if (new_t < BZR_TIME_MIN || new_t > BZR_TIME_MAX) {
        printf("Error: Play time out of range [100;5000]ms\n");
        return -1;
    }
    stimer_note.period = new_t;
    printf("Buzzer new play time: %ld\n", new_t);
    return 0;
}

int8_t cmd_tone(uint8_t argc, char *argv[]) {
    if (argc == 0) {
        return buzzer_play_all();
    }
    if (argc == 1) {
        char cmd = argv[0][0];
        if (argv[0][1] == 0) {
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
                default:
                    break;
            }
        }
    }

    printf("Usage: t [cmd]\n");
    printf("       t +/-    -- adjust octave number\n");
    printf("       t A/a    -- adjust play time (A - inc by 100ms, a - dec by 100ms)\n");
    printf("       t 1-7    -- play one note (1 - Do, 7 - Si)\n");
    printf("       t        -- play notes from current octave\n");
    return 0;
}

void buzzer_init() {
    STimer_init(&stimer_note, 1000);
    shell_register("t", "Buzzer subsystem control. See t? for help", cmd_tone);

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 7; j++) {
            buzzer(TONES[i][j]);
            HAL_Delay(25);
        }
    }
    buzzer(0);
}

void buzzer_update() {
    if (running == 0) return;
    switch (state) {
        case BS_OFF:
            buzzer(0);
            state = BS_IDLE;
            break;

        case BS_SINGLE:
            if (STimer_update(&stimer_note) == 0)
                state = BS_OFF;
            break;

        case BS_MULTI:
            if (STimer_update(&stimer_note) == 0) {
                if (++current_note > 6)
                    state = BS_OFF;
                else {
                    set_freq();
                }
            }
            break;

        default:
            break;
    }
}

void buzzer_display() {
    screen_cursor(0, 0);
    screen_put_str("buzzer mode", 1, F7);
    screen_cursor(0, 10);
    char str[20];
    sprintf(str, "octave %d", octave_num + 1);
    screen_put_str(str, 1, F7);
    screen_cursor(0, 20);
    sprintf(str, "time %lu", stimer_note.period);
    screen_put_str(str, 1, F7);
    if (state != BS_IDLE) {
        screen_cursor(80, 15);
        sprintf(str, "%lu", TONES[octave_num][current_note]);
        screen_put_str(str, 1, F11);
        screen_cursor(90, 32);
        screen_put_str("Hz", 1, F7);
    }
    for (int i = 0; i < 7; i++) {
        if (i == current_note && state != BS_IDLE)
            screen_rect(5 + i * 10, 40, 10, 20 * (millis() - stimer_note.last_ts) / stimer_note.period, 1, 1);
        else
            screen_rect(5 + i * 10, 40, 10, 20, 1, 0);
    }
}

void buzzer_handle_keyboard(uint8_t id) {
    switch (id) {
        case 8:
            buzzer_ch_octave(1);
            break;
        case 0:
            buzzer_ch_octave(0);
            break;
        case 9:
            buzzer_ch_time(1);
            break;
        case 11: // #
            buzzer_ch_time(0);
            break;
        case 10: // *
            buzzer_play_all();
            break;
        default:
            if (id >= 1 && id <= 7)
                buzzer_play_one(id - 1);
            break;
    }
}

void buzzer_enable(bool state) {
    running = state;
    if (state == 0)
        buzzer(0);
}
