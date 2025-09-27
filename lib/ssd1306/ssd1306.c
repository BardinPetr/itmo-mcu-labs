#include "ssd1306.h"

#include <io.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

uint8_t buff_draw[SSD1306_SIZE];
uint8_t buff_display[1 + SSD1306_SIZE];

volatile uint8_t s_dma_tc = 1;
uint8_t s_i2c_dma_buffer[1 + SSD1306_WIDTH];


extern I2C_HandleTypeDef hi2c;

static void s_cmd(uint8_t cmd) {
    uint8_t buffer[] = {0, cmd};
    i2c_write(SSD1306_I2C_ADDR, buffer, 2);
}

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *dev) {
    if (dev->Instance == hi2c.Instance)
        s_dma_tc = 1;
}

static void screen_wait_dma(void) {
    uint32_t timeout = HAL_GetTick() + 10000;
    while (!s_dma_tc && HAL_GetTick() < timeout);
}

/* DISPLAY CTRL FUNC */

void screen_init() {
    s_cmd(0xAE); // Display OFF
    s_cmd(0x20); // Set Memory Addressing Mode
    s_cmd(0x00); // 00b = Horizontal Addressing Mode
    s_cmd(0xB0); // Set Start Page Address (for Page Addressing Mode, but good to set)
    s_cmd(0xC8); // Set COM Output Scan Direction (remap)
    s_cmd(0x00); // Set Low Column Address
    s_cmd(0x10); // Set High Column Address
    s_cmd(0x40); // Set Start Line Address
    s_cmd(0x81); // Set Contrast Control
    s_cmd(0xFF); // Max contrast
    s_cmd(0xA1); // Set Segment Re-map (COL0 mapped to SEG0)
    s_cmd(0xA6); // Normal display (0xA7 for inverse)
    s_cmd(0xA8); // Set Multiplex Ratio
    s_cmd(0x3F); // 64 MUX (for 128x64 display)
    s_cmd(0xA4); // Output RAM to Display (0xA5 for Ignore RAM)
    s_cmd(0xD3); // Set Display Offset
    s_cmd(0x00); // No offset
    s_cmd(0xD5); // Set Display Clock Divide Ratio / Oscillator Frequency
    s_cmd(0xF0); // Default D=0, F=8
    s_cmd(0xD9); // Set Pre-charge Period
    s_cmd(0x22);
    s_cmd(0xDA); // Set COM Pins Hardware Configuration
    s_cmd(0x12); // For 128x64 display
    s_cmd(0xDB); // Set VCOMH Deselect Level
    s_cmd(0x20); // 0.77 * VCC
    s_cmd(0x8D); // Charge Pump Setting
    s_cmd(0x14); // Enable charge pump
    s_cmd(0xAF); // Display ON

    screen_fill(0);
    memset(buff_draw, 0, SSD1306_SIZE);
    memset(buff_display, 0xaa, SSD1306_SIZE);

    for (uint8_t i = 0; i < 8; i++) {
        screen_wait_dma();

        s_cmd(0xB0 + i); // Set current page address (0xB0 | page_number)
        s_cmd(0x00); // Set low column address (0x00 - 0x0F)
        s_cmd(0x10); // Set high column address (0x10 - 0x1F)

        s_i2c_dma_buffer[0] = 0x40; // Control byte: Co = 0, D/C = 1 (data)
        memcpy(&s_i2c_dma_buffer[1], &buff_display[SSD1306_WIDTH * i], SSD1306_WIDTH);
        s_dma_tc = 0;
        i2c_write_dma(SSD1306_I2C_ADDR, s_i2c_dma_buffer, 1 + SSD1306_WIDTH);
    }

    screen_wait_dma();
}

void screen_fill(bool color) {
    memset(buff_draw, color ? 0xFF : 0x00, sizeof(buff_draw));
}

void screen_write(void) {
    if (!s_dma_tc) return;

    int16_t min_x = SSD1306_WIDTH;
    int16_t max_x = -1;
    int16_t min_page = 8;
    int16_t max_page = -1;
    for (uint16_t i = 0; i < SSD1306_SIZE; i++) {
        if (buff_draw[i] != buff_display[i]) {
            uint8_t x = i % SSD1306_WIDTH;
            uint8_t page = i / SSD1306_WIDTH;
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (page < min_page) min_page = page;
            if (page > max_page) max_page = page;
        }
    }

    s_cmd(0x20);
    s_cmd(0x00);

    for (uint8_t page = min_page; page <= max_page; page++) {
        screen_wait_dma();
        s_cmd(0xB0 + page);
        s_cmd(0x21);
        s_cmd(min_x);
        s_cmd(max_x);

        uint16_t data_length = (max_x - min_x + 1);
        s_i2c_dma_buffer[0] = 0x40;
        memcpy(&s_i2c_dma_buffer[1], &buff_draw[page * SSD1306_WIDTH + min_x], data_length);

        s_dma_tc = 0;
        i2c_write_dma(SSD1306_I2C_ADDR, s_i2c_dma_buffer, 1 + data_length);
    }
    screen_wait_dma();

    memcpy(buff_display, buff_draw, SSD1306_SIZE);
}

void screen_put(uint8_t x, uint8_t y, bool color) {
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    uint8_t *p = &buff_draw[x + (y / 8) * SSD1306_WIDTH];
    uint8_t bit = (1 << (y % 8));
    if (color)
        *p |= bit;
    else
        *p &= ~bit;
}

void screen_line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bool color) {
    int16_t dx = abs(x2 - x1);
    int16_t sx = x1 < x2 ? 1 : -1;
    int16_t dy = -abs(y2 - y1);
    int16_t sy = y1 < y2 ? 1 : -1;
    int16_t err = dx + dy;
    int16_t e2;

    for (;;) {
        screen_put(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void screen_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool color) {
    screen_line(x, y, x + width - 1, y, color);
    screen_line(x, y + height - 1, x + width - 1, y + height - 1, color);
    screen_line(x, y, x, y + height - 1, color);
    screen_line(x + width - 1, y, x + width - 1, y + height - 1, color);
}

void screen_draw_circle_float(uint8_t xc, uint8_t yc, uint8_t r, bool color) {
    if (r == 0) {
        screen_put(xc, yc, color);
        return;
    }

    const int num_segments = (r > 0 ? r * 4 : 100);
    const float angle_step = 2 * M_PI / num_segments;

    uint8_t prev_x = (uint8_t) (round(xc + r * cos(0)));
    uint8_t prev_y = (uint8_t) (round(yc + r * sin(0)));

    for (int i = 1; i <= num_segments; ++i) {
        float angle = i * angle_step;
        uint8_t cur_x = (uint8_t) (round(xc + r * cos(angle)));
        uint8_t cur_y = (uint8_t) (round(yc + r * sin(angle)));
        screen_line(prev_x, prev_y, cur_x, cur_y, color);
        prev_x = cur_x;
        prev_y = cur_y;
    }
}
