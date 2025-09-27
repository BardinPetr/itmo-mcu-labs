#ifndef FONT_H
#define FONT_H

#include <stdint.h>

typedef enum {
    F7, F11, F16
} FontType;

typedef struct {
    const uint8_t FontWidth;
    uint8_t FontHeight;
    const uint16_t *data;
} FontDef;

extern FontDef Font_7x10;
extern FontDef Font_11x18;
extern FontDef Font_16x26;

#endif //FONT_H
