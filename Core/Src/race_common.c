/*
 * race_common.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#include "race_common.h"

extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);

int16_t car_x = 5;
int16_t car_y = 14;
int16_t prev_car_y = 14;

int16_t barrel_x = 240;
int16_t barrel_y = 110;

int16_t rival_x = -RIVAL_W;
uint16_t rival_y = LANE_1_Y;
uint8_t rival_exploding = 0;
uint8_t rival_exp_step = 0;
int16_t exp_pos_x = 0;
int16_t exp_pos_y = 0;

int16_t road_offset = 0;
int16_t start_line_x = 85;
int16_t finish_line_x = SCREEN_W;
uint16_t grass_scroll_x = 0;
int16_t tree_x[4] = {20, 100, 180, 260};

int16_t prev_gas_x = -1;
int16_t prev_gas_y = -1;
int16_t prev_rival_gas_x = -1;
int16_t prev_rival_gas_y = -1;
uint8_t overheat_checked = 0;

void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= SCREEN_W || y >= SCREEN_H || w == 0 || h == 0) return;
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;

    uint16_t x2 = x + w - 1;
    uint16_t y2 = y + h - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);  ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t hi = (color >> 8) & 0xFF;
    uint8_t lo = color & 0xFF;
    uint32_t total = (uint32_t)w * h;

    for (uint32_t i = 0; i < total; i++) {
        SendByte_HardwareSPI5(hi);
        SendByte_HardwareSPI5(lo);
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Draw_SinglePixel_SPI5(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) return;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8); ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData(x >> 8); ILI9341_WriteData(x & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8); ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y >> 8); ILI9341_WriteData(y & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();
    SendByte_HardwareSPI5((color >> 8) & 0xFF);
    SendByte_HardwareSPI5(color & 0xFF);
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Draw_GameRect(int16_t lx, int16_t ly, int16_t lw, int16_t lh, uint16_t color) {
    if (lx + lw <= 0 || lx >= LOGICAL_W || ly + lh <= 0 || ly >= LOGICAL_H) return;
    if (lx < 0) { lw += lx; lx = 0; }
    if (ly < 0) { lh += ly; ly = 0; }
    if (lx + lw > LOGICAL_W) lw = LOGICAL_W - lx;
    if (ly + lh > LOGICAL_H) lh = LOGICAL_H - ly;

    LCD_FillRect_SPI5(lx * SCALE_X, GAME_OFFSET_Y + (ly * SCALE_Y), lw * SCALE_X, lh * SCALE_Y, color);
}

