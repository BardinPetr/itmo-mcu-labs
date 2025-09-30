#ifndef SSD1306_H
#define SSD1306_H

#define SSD1306_WIDTH       128
#define SSD1306_HEIGHT      64
#define SSD1306_SIZE        (SSD1306_WIDTH * SSD1306_HEIGHT / 8)
#define SSD1306_DATAROW     (SSD1306_WIDTH + 1)
#define SSD1306_ROWS        (SSD1306_HEIGHT / 8)

#include <font.h>
#include <stdint.h>
#include <stdbool.h>

void screen_init(void);

void screen_update(void);

void screen_write(void);

void screen_put(uint8_t x, uint8_t y, bool color);

void screen_fill(bool color);

void screen_line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bool color);

void screen_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool color);

void screen_draw_circle_float(uint8_t xc, uint8_t yc, uint8_t r, bool color);

bool screen_put_char(char ch, bool color, FontType font);

void screen_put_str(const char* str, bool color, FontType font);

void screen_cursor(uint8_t x, uint8_t y);

void screen_draw_begin(void);

void screen_draw_end(void);

#endif //SSD1306_H
