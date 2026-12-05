/*
 * sector_1.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#include "race_sectors.h"
#include "race_road.h"

static uint8_t s1_initialized = 0;
static uint8_t s1_cleaned = 0;

void Sectors_ResetAll(void) {
    s1_initialized = 0;
    s1_cleaned = 0;
    road_curve_shift = 0;
}

void Sector1_Step(void) {
    road_curve_shift = 0;

    /* Авто-сброс в самую первую секунду нового заезда */
    if (current_sec_left >= 91 && s1_cleaned) {
        s1_initialized = 0;
        s1_cleaned = 0;
    }

    if (!s1_initialized) {
        s1_initialized = 1;
        s1_cleaned = 0;
        start_line_x = 120;
        Road_DrawCheckeredStrip(start_line_x);
        Road_DrawAsphaltText(start_line_x + 26, GAME_OFFSET_Y + 63, "START");
        return;
    }

    /* Плавно уводим шахматку и надпись START влево, пока шахматка не дойдёт до левого края (X > 6) */
    if (start_line_x > 6) {
        /* 1. Стираем старую надпись START (ширина 5 букв * 12 = 60 пикс., высота 16 пикс.) */
        int16_t old_text_x = start_line_x + 26;
        if (old_text_x < SCREEN_W) {
            int16_t clr_w = (old_text_x + 64 > SCREEN_W) ? (SCREEN_W - old_text_x) : 64;
            if (clr_w > 0) {
                LCD_FillRect_SPI5(old_text_x, GAME_OFFSET_Y + 62, clr_w, 16, COLOR_ROAD);
            }
        }

        /* 2. Сдвигаем влево и стираем след справа за шахматкой */
        start_line_x -= BARREL_SPEED;
        int16_t trail_x = start_line_x + CHECKER_W;
        if (trail_x >= 0 && trail_x < SCREEN_W) {
            int16_t trail_w = (trail_x + BARREL_SPEED + 2 > SCREEN_W) ? (SCREEN_W - trail_x) : (BARREL_SPEED + 2);
            LCD_FillRect_SPI5(trail_x, GAME_OFFSET_Y, trail_w, LOGICAL_H * SCALE_Y, COLOR_ROAD);
        }

        /* 3. Рисуем шахматку и слово START на новой позиции */
        Road_DrawCheckeredStrip(start_line_x);
        if (start_line_x + 26 + 60 < SCREEN_W) {
            Road_DrawAsphaltText(start_line_x + 26, GAME_OFFSET_Y + 63, "START");
        }
    } else if (!s1_cleaned) {
        /* 4. Полностью стираем шахматку и надпись START у левого края — больше они не появятся! */
        s1_cleaned = 1;
        LCD_FillRect_SPI5(0, GAME_OFFSET_Y, 105, LOGICAL_H * SCALE_Y, COLOR_ROAD);
        Road_DrawDottedLines(road_offset);
    }
}
