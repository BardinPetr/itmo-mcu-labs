#include "ssd1306.h"

#include <io.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

uint8_t buff[SSD1306_WIDTH * SSD1306_HEIGHT / 8];
uint8_t buff_page[1 + SSD1306_WIDTH];

volatile uint8_t s_dma_busy;


extern I2C_HandleTypeDef hi2c;

static void s_cmd(uint8_t cmd) {
    uint8_t buffer[] = {0, cmd};
    i2c_write(SSD1306_I2C_ADDR, buffer, 2);
}
// HAL_I2C_Master_Transmit_DMA(&hi2c, SSD1306_I2C_ADDR, buffer, 2);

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
}

void screen_fill(bool color) {
    memset(buff, color ? 0xFF : 0x00, sizeof(buff));
}

void screen_write(void) {
    uint8_t i;
    for (i = 0; i < 8; i++) {
        s_cmd(0xB0 + i); // page address (0xB0 | page_number)
        s_cmd(0x00); // low col addr (0x00 - 0x0F)
        s_cmd(0x10); // high col (0x10 - 0x1F)

        uint8_t i2c_data[1 + SSD1306_WIDTH];
        i2c_data[0] = 0x40; // Control byte: Co = 0, D/C = 1 (data)
        memcpy(&i2c_data[1], &buff[SSD1306_WIDTH * i], SSD1306_WIDTH);
        i2c_write(SSD1306_I2C_ADDR, i2c_data, sizeof(i2c_data));
    }
}

void screen_put(uint8_t x, uint8_t y, bool color) {
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    uint8_t *p = &buff[x + (y / 8) * SSD1306_WIDTH];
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

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *dev) {
    if (dev->Instance == hi2c.Instance)
        s_dma_busy = 0;
}
