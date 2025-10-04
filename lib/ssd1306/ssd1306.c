#include "ssd1306.h"

#include <font.h>
#include <io.h>
#include <board.h>
#include <extender.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

static uint8_t buffer_0[SSD1306_SIZE + 1];
static uint8_t buffer_1[SSD1306_SIZE + 1];
static uint8_t *buffers[2] = {buffer_0, buffer_1};
static uint8_t *buffers_draw[2] = {&buffer_0[1], &buffer_1[1]};
static bool draw_buffer_id = 0;

static FontDef *fonts[] = {
    [F7] = &Font_7x10,
    [F11] = &Font_11x18,
    [F16] = &Font_16x26,
};

uint8_t txt_pos_x = 0;
uint8_t txt_pos_y = 0;

volatile uint8_t s_dma_complete = 1;
bool s_frame_ready = false;

extern I2C_HandleTypeDef hi2c;

static void s_cmd(uint8_t cmd) {
    uint8_t buffer[] = {0, cmd};
    i2c_write(SSD1306_I2C_ADDR, buffer, 2);
}

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *dev) {
    if (dev->Instance == hi2c.Instance)
        s_dma_complete = 1;
}

static void screen_wait_dma(void) {
    uint32_t timeout = HAL_GetTick() + 10000;
    while (!s_dma_complete && HAL_GetTick() < timeout);
}

/* DISPLAY CTRL FUNC */

void screen_init() {
#if BOARD == 1
    pca_pin_mode(EXP_I2C_ADDRESS, ~0b1);
    pca_write(EXP_I2C_ADDRESS, 1);
    HAL_Delay(1);
    pca_write(EXP_I2C_ADDRESS, 0);
    HAL_Delay(1);
    pca_write(EXP_I2C_ADDRESS, 1);
    HAL_Delay(1);
#endif

    s_cmd(0xAE); // Display OFF
    s_cmd(0x20); // Set Memory Addressing Mode
    s_cmd(0x00); // 00b = Horizontal Addressing Mode (Recommended for easiest updates)
    s_cmd(0xB0); // Set Start Page Address (not strictly needed for Horizontal addressing but common)
    s_cmd(0xC8); // Set COM Output Scan Direction (remap) - For vertical flip display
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
    s_cmd(0x22); // Default
    s_cmd(0xDA); // Set COM Pins Hardware Configuration
    s_cmd(0x12); // For 128x64 display (alt COM pin config)
    s_cmd(0xDB); // Set VCOMH Deselect Level
    s_cmd(0x20); // 0.77 * VCC (Default)
    s_cmd(0x8D); // Charge Pump Setting
    s_cmd(0x14); // Enable charge pump
    s_cmd(0xAF); // Display ON

    for (int i = 0; i < 2; i++) {
        memset(buffers[i], 0, SSD1306_SIZE + 1);
        buffers[i][0] = 0x40;
    }

    screen_update();
    screen_wait_dma();
}

void screen_fill(bool color) {
    memset(buffers_draw[draw_buffer_id], color ? 0xFF : 0x00, SSD1306_SIZE);
}

bool screen_i2c_free() {
    return s_dma_complete;
}

void screen_update(void) {
    if (!s_dma_complete || !s_frame_ready) return;
    s_cmd(0x21); // Command to set Column Address Range
    s_cmd(0x00); // Start Column Address (COM0)
    s_cmd(0x7F); // End Column Address (COM127)
    s_cmd(0x22); // Command to set Page Address Range
    s_cmd(0x00); // Start Page Address (Page 0)
    s_cmd(0x07); // End Page Address (Page 7)

    s_frame_ready = 0;
    s_dma_complete = 0;
    i2c_write_dma(SSD1306_I2C_ADDR, buffers[draw_buffer_id], SSD1306_SIZE + 1);
    draw_buffer_id = draw_buffer_id == 0 ? 1 : 0;
}

void screen_put(uint8_t x, uint8_t y, bool color) {
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    uint8_t *p = &buffers_draw[draw_buffer_id][x + (y / 8) * SSD1306_WIDTH];
    uint8_t bit = (1 << (y % 8));
    if (color != 0)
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

void screen_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool color, bool fill) {
    if (fill != 0) {
        for (int i = x; i < x + width; i++)
            for (int j = y; j < y + height; j++)
                screen_put(i, j, color);
    } else {
        screen_line(x, y, x + width - 1, y, color);
        screen_line(x, y + height - 1, x + width - 1, y + height - 1, color);
        screen_line(x, y, x, y + height - 1, color);
        screen_line(x + width - 1, y, x + width - 1, y + height - 1, color);
    }
}

void screen_circle(uint8_t xc, uint8_t yc, uint8_t r, bool color) {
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

bool screen_put_char(char ch, bool color, FontType font) {
    FontDef *f = fonts[font];
    if (SSD1306_WIDTH <= (txt_pos_x + f->FontWidth) || SSD1306_HEIGHT <= (txt_pos_y + f->FontHeight))
        return false;

    for (uint16_t i = 0; i < f->FontHeight; i++) {
        uint16_t b = f->data[(ch - 32) * f->FontHeight + i];
        for (uint16_t j = 0; j < f->FontWidth; j++)
            screen_put(txt_pos_x + j, (txt_pos_y + i), (b << j) & 0x8000 ? color : !color);
    }
    txt_pos_x += f->FontWidth;
    return true;
}

void screen_put_str(const char *str, bool color, FontType font) {
    while (*str && screen_put_char(*str, color, font)) str++;
}

void screen_cursor(uint8_t x, uint8_t y) {
    txt_pos_x = x;
    txt_pos_y = y;
}

void screen_draw_begin(void) {
    s_frame_ready = false;
    screen_fill(0);
}

void screen_draw_end(void) {
    s_frame_ready = true;
}
