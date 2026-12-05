/*
 * sector_7.c
 *
 *  Created on: 22 лист. 2026 р.
 *     Author: AVKrobotics
 */

#include "race_sectors.h"
#include "race_road.h"

void Sector7_Step(void) {
    road_curve_shift = 0;

    if (current_sec_left <= 4) {
        if (finish_line_x > 85) {
            if (finish_line_x + 24 < SCREEN_W) {
                LCD_FillRect_SPI5(finish_line_x + 24, GAME_OFFSET_Y + 62, 74, 16, COLOR_ROAD);
            }
            finish_line_x -= BARREL_SPEED;
        }

        Road_DrawCheckeredStrip(finish_line_x);
        Road_DrawAsphaltText(finish_line_x + 24, GAME_OFFSET_Y + 63, "FINISH");
        Road_DrawFinishFlag(finish_line_x + 4, GAME_OFFSET_Y - 26);

        int16_t f_trail = finish_line_x + CHECKER_W;
        if (f_trail < SCREEN_W) {
            LCD_FillRect_SPI5(f_trail, GAME_OFFSET_Y, BARREL_SPEED, 60, COLOR_ROAD);
            LCD_FillRect_SPI5(f_trail, GAME_OFFSET_Y + 80, BARREL_SPEED, 60, COLOR_ROAD);
        }
    }
}

