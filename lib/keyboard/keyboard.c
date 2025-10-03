#include <stdio.h>
#include "keyboard.h"

#include <extender.h>
#include <string.h>

#include "board.h"
#include "io.h"

static bool kb_state[4][3] = {0};
#if BOARD == 0
static uint8_t KB_DECODER[] = {
    1, 9, 10, 11, 6, 7, 8, 3, 4, 5, 0, 2
    //  0  ------------------------- 9  *  #
};
#else
static uint8_t KB_DECODER[] = {
    10, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11
    //  0  ------------------------- 9  *  #
};
#endif

void keyboard_init() {
#if BOARD == 1
    // row(p0-p3) to out, col(p4-p6) to in
    pca_pin_mode(KB_I2C_ADDRESS, 0b1110000);
    pca_pin_polarity(KB_I2C_ADDRESS, 0);
    pca_write(KB_I2C_ADDRESS, 0xF);
#endif
}

void keyboard_update() {
    memset(kb_state, 0, sizeof(kb_state));

#if BOARD == 0
    uint8_t in;
    bool pressed = false;
    for (int row = 0; row < 4; row++) {
        uint8_t row_select_mask = ~(1 << row);
        pcf_write(row_select_mask | 0xF0);
        if (pcf_read(&in) == HAL_OK) {
            for (int col = 0; col < 3; col++) {
                if (!((in >> (4 + col)) & 1)) {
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
#else

    bool pressed = false;
    uint8_t in = 0;
    for (int row = 0; row < 4; row++) {
        if (pca_write(KB_I2C_ADDRESS, 0xF & ~(1 << row)) != HAL_OK)
            return;
        HAL_Delay(1);
        if (pca_read(KB_I2C_ADDRESS, &in))
            return;

        for (int col = 0; col < 3; col++) {
            if (!((in >> (4 + col)) & 0x01)) {
                if (pressed) {
                    memset(kb_state, 0, sizeof(kb_state));
                    return;
                }
                kb_state[row][col] = 1;
                pressed = true;
            }
        }
    }
    pca_write(KB_I2C_ADDRESS, 0xF);

#endif
}

bool kb_get(int id) {
    id = KB_DECODER[id];
    return kb_state[id / 3][id % 3];
}
