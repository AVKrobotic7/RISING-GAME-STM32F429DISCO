/*
 * racing_game.c
 *
 *  Created on: 21 лист. 2026 р.
 *      Author: AVKrobotics
 */
#include <stdlib.h>
#include "cmsis_os.h"
#include "racing_game.h"
#include "race_common.h"
#include "race_road.h"
#include "race_objects.h"
#include "race_collisions.h"
#include "race_sectors.h"
#include "sd_menu.h"

void RacingGame_Init(void) {
    car_x = 5;
    car_y = 14;
    prev_car_y = 14;
    road_offset = 0;

    barrel_x = 240;
    barrel_y = 110;

    rival_x = -RIVAL_W;
    rival_y = LANE_1_Y;
    rival_exploding = 0;
    rival_exp_step = 0;

    prev_gas_x = -1;
    prev_rival_gas_x = -1;
    overheat_checked = 0;

    start_line_x = 85;
    finish_line_x = SCREEN_W;
    grass_scroll_x = 0;
    Sectors_ResetAll();

    /* Берем начальный цвет фона из загруженного файла SD-карты (или стандартный) */
    uint16_t init_bg = (g_level_cfg.sector1_color != 0) ? g_level_cfg.sector1_color : COLOR_BG_OUTSIDE;

    /* Заливка фона, тёмно-серого асфальта и нижней обочины */
    LCD_FillRect_SPI5(0, 0, SCREEN_W, GAME_OFFSET_Y, init_bg);
    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
    LCD_FillRect_SPI5(0, GAME_OFFSET_Y + (LOGICAL_H * SCALE_Y), SCREEN_W,
                      SCREEN_H - (GAME_OFFSET_Y + LOGICAL_H * SCALE_Y), init_bg);

    Road_DrawDottedLines(road_offset);
    Road_DrawBottomGrass(grass_scroll_x);
    Obj_DrawPlayerCar(car_y, COLOR_CAR);
}


void RacingGame_LoopStep(void) {
    /* Скорость из выбранного файла SD-карты (по умолчанию car_speed = 4) */
    uint8_t spd = (g_level_cfg.car_speed > 0) ? g_level_cfg.car_speed : 4U;
    uint16_t road_step   = (spd >= 6) ? 3U : ((spd <= 3) ? 1U : 2U);
    int16_t barrel_spd   = (int16_t)BARREL_SPEED + ((int16_t)spd - 4) * 2;
    if (barrel_spd < 4) barrel_spd = 4;
    int16_t rival_spd    = (int16_t)RIVAL_SPEED + ((int16_t)spd - 4);
    if (rival_spd < 2) rival_spd = 2;

    /* 1. Отрисовка разметки, высоких кустов с обеих сторон и деревьев */
    road_offset = (road_offset + road_step) % 12;
    Road_DrawDottedLines(road_offset);

    grass_scroll_x = (grass_scroll_x + (uint16_t)barrel_spd) % 120;
    Road_DrawBottomGrass(grass_scroll_x);
    Road_UpdateTrees();

    /* 2. Выбор и выполнение активного сектора трассы */
    if      (current_sec_left > 81) Sector1_Step(); /* Старт + START       */
    else if (current_sec_left > 63) Sector2_Step(); /* Сектор 2 (Дуб)      */
    else if (current_sec_left > 45) Sector3_Step(); /* Сектор 3 (Лужа)     */
    else if (current_sec_left > 32) Sector4_Step(); /* Сектор 4 (Перегрев) */
    else if (current_sec_left > 20) Sector5_Step(); /* Сектор 5            */
    else if (current_sec_left > 9)  Sector6_Step(); /* Скоростная прямая   */
    else                            Sector7_Step(); /* Финиш + флаг FINISH */

    /* 3. Движение бочки, соперника и взрывы */
    if (rival_exploding) {
        uint8_t frame_idx = rival_exp_step / 2;
        if (frame_idx < 3) {
            Obj_DrawExplosionFrame(exp_pos_x, exp_pos_y, frame_idx);
            rival_exp_step++;
        } else {
            LCD_FillRect_SPI5(exp_pos_x, exp_pos_y, EXP_W, EXP_H, COLOR_ROAD);
            rival_exploding = 0;
            rival_x = -RIVAL_W;

            uint8_t next_lane = rand() % 3;
            rival_y = (next_lane == 0) ? LANE_1_Y : ((next_lane == 1) ? LANE_2_Y : LANE_3_Y);

            uint16_t b_gap = (g_level_cfg.barrel_freq > 5) ? g_level_cfg.barrel_freq : 20U;
            barrel_x = SCREEN_W + (rand() % b_gap);
            uint8_t b_lane = rand() % 3;
            barrel_y = (b_lane == 0) ? LANE_1_Y : ((b_lane == 1) ? LANE_2_Y : LANE_3_Y);
        }
    } else {
        /* Движение бочки со скоростью из файла SD */
        barrel_x -= barrel_spd;
        if (barrel_x <= -BARREL_W) {
            LCD_FillRect_SPI5(0, barrel_y, (uint16_t)(barrel_spd + 2), BARREL_H, COLOR_ROAD);
            uint16_t b_gap = (g_level_cfg.barrel_freq > 5) ? g_level_cfg.barrel_freq : 20U;
            barrel_x = SCREEN_W + (rand() % b_gap);
            uint8_t b_lane = rand() % 3;
            barrel_y = (b_lane == 0) ? LANE_1_Y : ((b_lane == 1) ? LANE_2_Y : LANE_3_Y);
        } else {
            Obj_DrawBarrel(barrel_x, barrel_y);
            int16_t trail_x = barrel_x + BARREL_W;
            if (trail_x < SCREEN_W) {
                int16_t trail_w = (trail_x + barrel_spd > SCREEN_W) ? (SCREEN_W - trail_x) : barrel_spd;
                LCD_FillRect_SPI5(trail_x, barrel_y, (uint16_t)trail_w, BARREL_H, COLOR_ROAD);
            }
        }

        /* Движение соперника и его выхлоп со скоростью из файла SD */
        if (prev_rival_gas_x >= 0) {
            LCD_FillRect_SPI5(prev_rival_gas_x, prev_rival_gas_y, 6, 6, COLOR_ROAD);
            prev_rival_gas_x = -1;
        }
        int16_t old_rival_x = rival_x;
        rival_x += rival_spd;
        if (old_rival_x >= 0 && old_rival_x < SCREEN_W) {
            LCD_FillRect_SPI5(old_rival_x, rival_y, (uint16_t)rival_spd, RIVAL_H, COLOR_ROAD);
        }
        if (rival_x >= SCREEN_W) {
            uint16_t r_gap = (g_level_cfg.rival_freq > 10) ? g_level_cfg.rival_freq : 20U;
            rival_x = -RIVAL_W - (int16_t)(rand() % r_gap);
            uint8_t next_lane = rand() % 3;
            rival_y = (next_lane == 0) ? LANE_1_Y : ((next_lane == 1) ? LANE_2_Y : LANE_3_Y);
        } else if (rival_x > -RIVAL_W) {
            Obj_DrawRivalCar(rival_x, rival_y);
            Obj_UpdateRivalExhaust();
        }

        /* Проверка наезда соперника на бочку */
        if (Col_CheckRivalHitBarrel()) {
            if (prev_rival_gas_x >= 0) {
                LCD_FillRect_SPI5(prev_rival_gas_x, prev_rival_gas_y, 6, 6, COLOR_ROAD);
                prev_rival_gas_x = -1;
            }
            if (rival_x >= 0) LCD_FillRect_SPI5(rival_x, rival_y, RIVAL_W, RIVAL_H, COLOR_ROAD);
            if (barrel_x >= 0) LCD_FillRect_SPI5(barrel_x, barrel_y, BARREL_W, BARREL_H, COLOR_ROAD);

            exp_pos_x = (rival_x > 0) ? rival_x : 0;
            exp_pos_y = (rival_y > 10) ? (rival_y - 10) : GAME_OFFSET_Y;
            rival_exploding = 1;
            rival_exp_step = 0;
        }
    }

    /* 4. Управление машиной игрока */
    if (HAL_GPIO_ReadPin(BTN_UP_PORT, BTN_UP_PIN) == GPIO_PIN_RESET) {
        if (car_y > 1) car_y--;
    }
    if (HAL_GPIO_ReadPin(BTN_DOWN_PORT, BTN_DOWN_PIN) == GPIO_PIN_RESET) {
        if (car_y < LOGICAL_H - 7) car_y++;
    }

    static uint8_t car_redraw_div = 0;
    if (car_y != prev_car_y) {
        Obj_DrawPlayerCar(prev_car_y, COLOR_ROAD);
        prev_car_y = car_y;
        Obj_DrawPlayerCar(car_y, COLOR_CAR);
        car_redraw_div = 0;
    } else if (++car_redraw_div >= 4) {
        car_redraw_div = 0;
        Obj_DrawPlayerCar(car_y, COLOR_CAR);
    }
    Obj_UpdatePlayerExhaust();

    /* 5. Базовый прирост дистанции пропорционально скорости из файла SD */
    racers[active_racer_idx].distance += (spd >= 6) ? 2U : 1U;

    static uint8_t four_wheels_checked = 0;
    uint8_t cid = racers[active_racer_idx].car_idx;

    if (current_sec_left > 85) four_wheels_checked = 0;

    if ((cid == 1 || cid == 4 || cid == 6) && !overheat_checked && current_sec_left == 40) {
        overheat_checked = 1;
        Col_HandleEngineOverheat();
    }

    if ((cid == 0 || cid == 3) && !four_wheels_checked && current_sec_left == 28) {
        four_wheels_checked = 1;
        Col_HandleAllFourWheelsLost();
    }

    if (car_y <= 1 || car_y >= LOGICAL_H - 7 || Col_CheckPlayer()) {
        Col_HandlePlayerCrash();
    }

    osDelay(45);
}
