#include <stdio.h>
#include "keyboard.h"

#include <string.h>

#include "io.h"

static bool kb_state[4][3] = {0};
static uint8_t KB_DECODER[] = {
    1, 9, 10, 11, 6, 7, 8, 3, 4, 5, 0, 2
//  0  ------------------------- 9  *  #
};

void keyboard_update() {
    memset(kb_state, 0, sizeof(kb_state));
    uint8_t pcf_data;
    bool pressed = false;
    for (int row = 0; row < 4; row++) {
        uint8_t row_select_mask = ~(1 << row);
        pcf_write(row_select_mask | 0xF0);

        if (pcf_read(&pcf_data) == HAL_OK) {
            for (int col = 0; col < 3; col++) {
                if (!((pcf_data >> (4 + col)) & 1)) {
                    if (pressed) {
                        memset(kb_state, 0, sizeof(kb_state));
                        return;
                    }
                    pcf_read(0xFF);
                    kb_state[row][col] = 1;
                    pressed = true;
                }
            }
        }
    }
    pcf_write(0xFF);
}

bool kb_get(int id) {
    id = KB_DECODER[id];
    return kb_state[id / 3][id % 3];
}
