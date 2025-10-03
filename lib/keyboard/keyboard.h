#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdbool.h>
#include <stdint.h>

void keyboard_init();

void keyboard_update();

bool kb_get(int id);

#endif //KEYBOARD_H
