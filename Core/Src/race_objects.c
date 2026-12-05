/*
 * race_objects.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */


/* ========================================================================= */
/*                       RACE_OBJECTS.C — ЧАСТЬ 1 ИЗ 2                       */
/* ========================================================================= */
#include <stdlib.h>
#include "race_objects.h"
#include "car_sprite.h"
#include "rival_sprite.h"
#include "car3_sprite.h"
#include "car4_sprite.h"
#include "car5_sprite.h"
#include "car6_sprite.h"
#include "car7_sprite.h"
#include "barrel_sprite.h"
#include "explosion_sprite.h"
#include "wheel_sprite.h"
#include "mechanic_sprite.h"

extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);

/* Индивидуальные цвета облака газа 6x6 для каждой из 7 машин */
static const uint16_t exhaust_colors[7] = {
    0xDEFB, /* 1-Mario: светло-серый дым   */
    0x07FF, /* 2-Alex : голубой неон       */
    0xFFE0, /* 3-Sasha: ярко-жёлтый        */
    0x07E0, /* 4-Jone : ярко-зелёный       */
    0xF81F, /* 5-Ho   : пурпурный          */
    0xFD20, /* 6-Lamur: оранжевый форсаж   */
    0x3186  /* 7-Tolik: тёмный дым         */
};
/* ========================================================================= */
/* 1. БОЛИД ИГРОКА (ВСЕ 7 МАШИН) И ВЫХЛОПНЫЕ ГАЗЫ 6x6                        */
/* ========================================================================= */
static void Draw_SportCar_SPI5(uint16_t x, uint16_t y) {
    uint16_t w = PLAYER_CAR_W;
    uint16_t h = PLAYER_CAR_H;
    if (x >= SCREEN_W || y >= SCREEN_H) return;

    const uint16_t *car_ptr = image_data_gon3;
    uint16_t orig_w = GON3_WIDTH;
    uint16_t orig_h = GON3_HEIGHT;

    uint8_t c_idx = racers[active_racer_idx].car_idx;
    uint8_t swap_bytes = (c_idx == 3 || c_idx == 4 || c_idx == 5) ? 1 : 0;

    switch (c_idx) {
        case 0: car_ptr = image_data_gon3; orig_w = GON3_WIDTH;      orig_h = GON3_HEIGHT;      break;
        case 1: car_ptr = image_data_gon;  orig_w = GON_ORIG_WIDTH;  orig_h = GON_ORIG_HEIGHT;  break;
        case 2: car_ptr = image_data_gon7; orig_w = CAR3_ORIG_WIDTH; orig_h = CAR3_ORIG_HEIGHT; break;
        case 3: car_ptr = image_data_car4; orig_w = CAR4_ORIG_WIDTH; orig_h = CAR4_ORIG_HEIGHT; break;
        case 4: car_ptr = image_data_car5; orig_w = CAR5_ORIG_WIDTH; orig_h = CAR5_ORIG_HEIGHT; break;
        case 5: car_ptr = image_data_car6; orig_w = CAR6_ORIG_WIDTH; orig_h = CAR6_ORIG_HEIGHT; break;
        case 6: car_ptr = image_data_car7; orig_w = CAR7_ORIG_WIDTH; orig_h = CAR7_ORIG_HEIGHT; break;
    }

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

    for (uint16_t row = 0; row < h; row++) {
        uint16_t src_row = (row * orig_h) / h;
        for (uint16_t col = 0; col < w; col++) {
            uint16_t src_col = (col * orig_w) / w;
            uint16_t pixel = car_ptr[src_row * orig_w + src_col];
            if (pixel == 0xFFFF || pixel == 0xDFFF || pixel == 0xFFF7 ||
                pixel == 0xBFF7 || pixel == 0x7EEF || pixel == 0x5EE7) {
                pixel = COLOR_ROAD;
            } else if (swap_bytes) {
                pixel = (uint16_t)((pixel >> 8) | (pixel << 8));
                if (pixel == 0xFFFF || pixel == 0xDFFF || pixel == 0xF7BD) {
                    pixel = COLOR_ROAD;
                }
            }
            SendByte_HardwareSPI5((pixel >> 8) & 0xFF);
            SendByte_HardwareSPI5(pixel & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Obj_DrawPlayerCar(int16_t ly, uint16_t body_color) {
    uint16_t px = car_x * SCALE_X;
    uint16_t py = GAME_OFFSET_Y + (ly * SCALE_Y);

    if (body_color == COLOR_ROAD) {
        LCD_FillRect_SPI5(px, py, PLAYER_CAR_W, PLAYER_CAR_H, COLOR_ROAD);
    } else {
        Draw_SportCar_SPI5(px, py);
    }
}

void Obj_UpdatePlayerExhaust(void) {
    if (prev_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
        prev_gas_x = -1;
    }
    uint8_t c_idx = racers[active_racer_idx].car_idx;
    if (c_idx >= 7) c_idx = 0;

    int16_t gas_x = (car_x * SCALE_X) - 7 - (rand() % 3);
    int16_t gas_y = GAME_OFFSET_Y + (car_y * SCALE_Y) + (PLAYER_CAR_H / 2) - 3 + ((rand() % 5) - 2);
    if (gas_x >= 2) {
        LCD_FillRect_SPI5(gas_x, gas_y, 6, 6, exhaust_colors[c_idx]);
        prev_gas_x = gas_x;
        prev_gas_y = gas_y;
    }
}

/* ========================================================================= */
/*                       RACE_OBJECTS.C — ЧАСТЬ 2 ИЗ 2                       */
/* ========================================================================= */

/* ========================================================================= */
/* 2. БОЧКА, СОПЕРНИК, ЕГО ВЫХЛОП И КАДРЫ ВЗРЫВА                             */
/* ========================================================================= */
void Obj_DrawBarrel(int16_t x, uint16_t y) {
    if (x >= SCREEN_W || x + BARREL_W <= 0) return;

    int16_t start_col = (x < 0) ? -x : 0;
    int16_t end_col   = (x + BARREL_W > SCREEN_W) ? (SCREEN_W - x) : BARREL_W;
    uint16_t draw_w   = end_col - start_col;
    if (draw_w == 0) return;

    uint16_t x1 = x + start_col;
    uint16_t x2 = x1 + draw_w - 1;
    uint16_t y2 = y + BARREL_H - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x1 >> 8); ILI9341_WriteData(x1 & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t row = 0; row < BARREL_H; row++) {
        uint16_t src_row = (row * BOTL_ORIG_HEIGHT) / BARREL_H;
        for (int16_t col = start_col; col < end_col; col++) {
            uint16_t src_col = (col * BOTL_ORIG_WIDTH) / BARREL_W;
            uint16_t px = image_data_botl[src_row * BOTL_ORIG_WIDTH + src_col];
            if (px == 0xFFFF || px == 0xDFFF || px == 0xF7BD) px = COLOR_ROAD;
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Obj_DrawRivalCar(int16_t x, uint16_t y) {
    if (x >= SCREEN_W || x + RIVAL_W <= 0) return;

    int16_t start_col = (x < 0) ? -x : 0;
    int16_t end_col   = (x + RIVAL_W > SCREEN_W) ? (SCREEN_W - x) : RIVAL_W;
    uint16_t draw_w   = end_col - start_col;
    if (draw_w == 0) return;

    uint16_t x1 = x + start_col;
    uint16_t x2 = x1 + draw_w - 1;
    uint16_t y2 = y + RIVAL_H - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x1 >> 8); ILI9341_WriteData(x1 & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t row = 0; row < RIVAL_H; row++) {
        uint16_t src_row = row * 2;
        for (int16_t col = start_col; col < end_col; col++) {
            uint16_t src_col = col * 2;
            uint16_t px = image_data_gon[src_row * GON_ORIG_WIDTH + src_col];
            if (px == 0xFFFF || px == 0xFFF7 || px == 0xBFF7 || px == 0x7EEF || px == 0x5EE7) {
                px = COLOR_ROAD;
            }
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Obj_UpdateRivalExhaust(void) {
    if (prev_rival_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_rival_gas_x, prev_rival_gas_y, 6, 6, COLOR_ROAD);
        prev_rival_gas_x = -1;
    }
    int16_t r_gas_x = rival_x - 7 - (rand() % 3);
    int16_t r_gas_y = rival_y + (RIVAL_H / 2) - 3 + ((rand() % 5) - 2);
    if (r_gas_x >= 0 && r_gas_x + 6 <= SCREEN_W) {
        LCD_FillRect_SPI5(r_gas_x, r_gas_y, 6, 6, 0x07FF);
        prev_rival_gas_x = r_gas_x;
        prev_rival_gas_y = r_gas_y;
    }
}

void Obj_DrawExplosionFrame(int16_t x, uint16_t y, uint8_t frame_idx) {
    if (frame_idx >= 3 || x < 0 || x + EXP_W > SCREEN_W) return;

    /* Очищаем область взрыва перед отрисовкой нового кадра разлёта брызг */
    LCD_FillRect_SPI5(x, y, EXP_W, EXP_H, COLOR_ROAD);


    int16_t cx = x + (EXP_W / 2);
    int16_t cy = y + (EXP_H / 2);

    /* Радиус разлёта брызг растёт с каждым кадром (frame_idx = 0 -> 1 -> 2) */
    int16_t spread_x = 10 + (frame_idx * 7);
    int16_t spread_y = 8 + (frame_idx * 6);

    /* Центральное огненное ядро на 1-м и 2-м кадрах */
    if (frame_idx == 0) {
        LCD_FillRect_SPI5(cx - 6, cy - 5, 12, 10, 0xFFE0);
        LCD_FillRect_SPI5(cx - 3, cy - 3, 6, 6, 0xFFFF);
    } else if (frame_idx == 1) {
        LCD_FillRect_SPI5(cx - 8, cy - 6, 16, 12, 0xF800);
        LCD_FillRect_SPI5(cx - 4, cy - 3, 8, 6, 0xFFE0);
    }

    /* 36 разноцветных брызг и осколков (2x2 и 3x3 пикс.), разлетающихся во все стороны */
    for (uint8_t i = 0; i < 36; i++) {
        int16_t dx = ((rand() % (spread_x * 2 + 1)) - spread_x);
        int16_t dy = ((rand() % (spread_y * 2 + 1)) - spread_y);
        int16_t px = cx + dx;
        int16_t py = cy + dy;

        if (px >= x && px + 3 <= x + EXP_W &&
            py >= GAME_OFFSET_Y && py + 3 <= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
            uint8_t sz = (frame_idx == 2) ? 2 : 3;
            uint16_t sp_col = 0xF800; /* Красный */
            switch ((i + frame_idx) % 5) {
                case 1: sp_col = 0xFFE0; break; /* Жёлтый    */
                case 2: sp_col = 0xFD20; break; /* Оранжевый */
                case 3: sp_col = 0xFFFF; break; /* Белый     */
                case 4: sp_col = 0x07FF; break; /* Голубой   */
            }
            LCD_FillRect_SPI5(px, py, sz, sz, sp_col);
        }

    }
}


/* ========================================================================= */
/* 3. КОЛЕСО И МЕХАНИК (БЕЗ КВАДРАТНОЙ ОКАНТОВКИ)                            */
/* ========================================================================= */
void Obj_DrawWheel(int16_t x, int16_t y, uint16_t bg_color) {
    if (x < 0 || y < 0 || x + WHEEL_SCALED_W > SCREEN_W || y + WHEEL_SCALED_H > SCREEN_H) return;

    uint16_t x2 = x + WHEEL_SCALED_W - 1;
    uint16_t y2 = y + WHEEL_SCALED_H - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);  ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t row = 0; row < WHEEL_SCALED_H; row++) {
        uint16_t src_row = (row * WHEEL_ORIG_HEIGHT) / WHEEL_SCALED_H;
        for (uint16_t col = 0; col < WHEEL_SCALED_W; col++) {
            uint16_t src_col = (col * WHEEL_ORIG_WIDTH) / WHEEL_SCALED_W;
            uint16_t px = image_data_colo2[src_row * WHEEL_ORIG_WIDTH + src_col];
            if (px == 0xFFFF || px == 0xF7BD || px == 0xD7BD) px = bg_color;
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Obj_DrawMechanic(int16_t x, int16_t y) {
    if (x < 0 || x + MECH_DRAW_W > SCREEN_W) return;

    for (uint16_t row = 0; row < MECH_DRAW_H; row++) {
        int16_t cur_y = y + row;
        if (cur_y < 0 || cur_y >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) continue;

        uint16_t src_row = (row * MECH_ORIG_HEIGHT) / MECH_DRAW_H;

        for (uint16_t col = 0; col < MECH_DRAW_W; col++) {
            uint16_t src_col = (col * MECH_ORIG_WIDTH) / MECH_DRAW_W;
            uint16_t px = image_data_ludi4[src_row * MECH_ORIG_WIDTH + src_col];

            if (px == 0xFFFF) continue;

            uint16_t draw_px = (src_row < 14) ? 0xFFE0 : 0xFFFF;
            Draw_SinglePixel_SPI5(x + col, cur_y, draw_px);
        }
    }
}

void Obj_EraseMechanicArea(int16_t x, int16_t y, uint16_t w, uint16_t h) {
    if (y < GAME_OFFSET_Y) {
        uint16_t top_h = (y + h <= GAME_OFFSET_Y) ? h : (GAME_OFFSET_Y - y);
        LCD_FillRect_SPI5(x, y, w, top_h, COLOR_BG_OUTSIDE);
        if (y + h > GAME_OFFSET_Y) {
            LCD_FillRect_SPI5(x, GAME_OFFSET_Y, w, (y + h) - GAME_OFFSET_Y, COLOR_ROAD);
        }
    } else if (y < GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
        uint16_t max_h = (GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) - y;
        if (h > max_h) h = max_h;
        LCD_FillRect_SPI5(x, y, w, h, COLOR_ROAD);
    }
}
