/*
 * race_collisions.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */
/* ========================================================================= */
/*                      RACE_COLLISIONS.C — ЧАСТЬ 1 ИЗ 4                     */
/* ========================================================================= */
#include <stdlib.h>
#include "cmsis_os.h"
#include "race_collisions.h"
#include "race_road.h"
#include "race_objects.h"
#include "wheel_sprite.h"
#include "mechanic_sprite.h"
#include "tree_sprite.h"
#include "Tree23.h"
#include "Tree25.h"
#include "Drovosek32.h"
#include "Drovosek21.h"
#include "Drovosek81.h"
#include "Drovosek4.h"
#include "Drovosek_neset11.h"
#include "Drovosek_sidit1.h"
#include "Pompa11.h"
#include "sound_fx.h"
#include "race_road.h"
#include "garaj.h"


static void Draw_TransparentSprite_SPI5(const uint16_t *data, uint16_t orig_w, uint16_t orig_h,
                                        int16_t x, int16_t y, uint16_t draw_w, uint16_t draw_h) {
    for (uint16_t row = 0; row < draw_h; row++) {
        int16_t cur_y = y + row;
        if (cur_y < 0 || cur_y >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) continue;

        uint16_t src_row = (row * orig_h) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            int16_t cur_x = x + col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_col = (col * orig_w) / draw_w;
            uint16_t px = data[src_row * orig_w + src_col];

            if (px == 0xFFFF) {
                continue;
            }

            uint16_t color = (uint16_t)((px >> 8) | (px << 8));

            uint8_t r = (color >> 11) & 0x1F;
            uint8_t g = (color >> 5)  & 0x3F;
            uint8_t b =  color        & 0x1F;
            if (r >= 24 && g >= 48 && b >= 24) {
                continue;
            }

            Draw_SinglePixel_SPI5(cur_x, cur_y, color);
        }
    }
}



/* Вывод помпоносца Pompa11 (60x86) в родных цветах RGB565 без белого/светлого фона */
static void Draw_Pompa11_SPI5(int16_t x, int16_t y, uint16_t draw_w, uint16_t draw_h) {
    uint16_t sky_bg = Road_GetSectorBgColor();

    for (uint16_t row = 0; row < draw_h; row++) {
        int16_t cur_y = y + row;
        if (cur_y < 0 || cur_y >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) continue;

        uint16_t src_row = (row * POMPA11_H) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            int16_t cur_x = x + col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_col = (col * POMPA11_W) / draw_w;
            uint16_t px = image_data_Pompa11[src_row * POMPA11_W + src_col];

            if (px == 0xFFFF || px == 0xDFFF || px == 0xF7BD || px == 0xDEF7) {
                px = (cur_y < GAME_OFFSET_Y) ? sky_bg : COLOR_ROAD;
            }
            Draw_SinglePixel_SPI5(cur_x, cur_y, px);
        }
    }
}

uint8_t Col_CheckPlayer(void) {
    int16_t px1 = car_x * SCALE_X + 4;
    int16_t py1 = GAME_OFFSET_Y + (car_y * SCALE_Y) + 4;
    int16_t px2 = px1 + PLAYER_CAR_W - 8;
    int16_t py2 = py1 + PLAYER_CAR_H - 8;

    if (barrel_x < SCREEN_W && barrel_x + BARREL_W > 0) {
        int16_t bx1 = barrel_x + 2;
        int16_t by1 = barrel_y + 2;
        int16_t bx2 = barrel_x + BARREL_W - 2;
        int16_t by2 = barrel_y + BARREL_H - 2;
        if (px1 < bx2 && px2 > bx1 && py1 < by2 && py2 > by1) return 1;
    }

    if (!rival_exploding && rival_x < SCREEN_W && rival_x + RIVAL_W > 0) {
        int16_t rx1 = rival_x + 3;
        int16_t ry1 = rival_y + 3;
        int16_t rx2 = rival_x + RIVAL_W - 3;
        int16_t ry2 = rival_y + RIVAL_H - 3;
        if (px1 < rx2 && px2 > rx1 && py1 < ry2 && py2 > ry1) return 1;
    }

    return 0;
}

uint8_t Col_CheckRivalHitBarrel(void) {
    if (rival_exploding) return 0;
    if (rival_x + RIVAL_W <= 0 || rival_x >= SCREEN_W) return 0;
    if (barrel_x + BARREL_W <= 0 || barrel_x >= SCREEN_W) return 0;

    int16_t rx1 = rival_x + 2;
    int16_t ry1 = rival_y + 2;
    int16_t rx2 = rival_x + RIVAL_W - 2;
    int16_t ry2 = rival_y + RIVAL_H - 2;

    int16_t bx1 = barrel_x + 2;
    int16_t by1 = barrel_y + 2;
    int16_t bx2 = barrel_x + BARREL_W - 2;
    int16_t by2 = barrel_y + BARREL_H - 2;

    return (rx1 < bx2 && rx2 > bx1 && ry1 < by2 && ry2 > by1) ? 1 : 0;
}

/* Отрисовка гаража garaj.h (60x50 в парном 8-битном RGB565) на верхней обочине */
static void Col_DrawGarageAt(int16_t gx, int16_t gy, uint16_t gw, uint16_t gh) {
    for (uint16_t row = 0; row < gh; row++) {
        int16_t cy = gy + (int16_t)row;
        if (cy < 0 || cy >= GAME_OFFSET_Y) continue;
        uint16_t sr = (row * GARAJ1_H) / gh;

        for (uint16_t col = 0; col < gw; col++) {
            int16_t cx = gx + (int16_t)col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = (col * GARAJ1_W) / gw;

            uint32_t idx = ((uint32_t)sr * GARAJ1_W + sc) * 2;
            uint16_t color = (image_data_garaj1[idx] & 0xFF00) | (image_data_garaj1[idx + 1] >> 8);
            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

/* Стирание области под механиком/дровосеком с восстановлением фрагмента гаража сверху */
static void Col_EraseOverGarage(int16_t x, int16_t y, uint16_t w, uint16_t h,
                                int16_t gx, int16_t gy, uint16_t gw, uint16_t gh) {
    uint16_t sky_bg = Road_GetSectorBgColor();
    for (int16_t row = 0; row < (int16_t)h; row++) {
        int16_t cy = y + row;
        if (cy < 0 || cy >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) continue;

        for (int16_t col = 0; col < (int16_t)w; col++) {
            int16_t cx = x + col;
            if (cx < 0 || cx >= SCREEN_W) continue;

            if (cy >= GAME_OFFSET_Y) {
                Draw_SinglePixel_SPI5(cx, cy, COLOR_ROAD);
            } else if (cx >= gx && cx < gx + (int16_t)gw && cy >= gy && cy < gy + (int16_t)gh) {
                uint16_t sr = (uint16_t)(((cy - gy) * GARAJ1_H) / gh);
                uint16_t sc = (uint16_t)(((cx - gx) * GARAJ1_W) / gw);
                uint32_t idx = ((uint32_t)sr * GARAJ1_W + sc) * 2;
                uint16_t color = (image_data_garaj1[idx] & 0xFF00) | (image_data_garaj1[idx + 1] >> 8);
                Draw_SinglePixel_SPI5(cx, cy, color);
            } else {
                Draw_SinglePixel_SPI5(cx, cy, sky_bg);
            }
        }
    }
}

/* Полное стирание гаража цветом фона из SD-карты и восстановление кустов/деревьев */
static void Col_EraseGarageAt(int16_t gx, int16_t gy, uint16_t gw, uint16_t gh) {
    uint16_t sky_bg = Road_GetSectorBgColor();
    int16_t ex = (gx < 0) ? 0 : gx;
    int16_t ew = (gx + (int16_t)gw > SCREEN_W) ? (SCREEN_W - ex) : (int16_t)gw;
    if (ew > 0) {
        LCD_FillRect_SPI5(ex, gy, ew, gh, sky_bg);
    }
    Road_DrawBottomGrass(grass_scroll_x);
    Road_UpdateTrees();
}

void Col_HandlePlayerCrash(void) {
    racers[active_racer_idx].crashes++;

    if (prev_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
        prev_gas_x = -1;
    }

    uint16_t car_px_x = car_x * SCALE_X;
    uint16_t car_px_y = GAME_OFFSET_Y + (car_y * SCALE_Y);

    if ((rand() % 2) == 0) {
        /* СЦЕНАРИЙ 1: Яркий взрыв со звуком взрыва (SFX_CRASH_BOOM) */
        SoundFX_Play(SFX_CRASH_BOOM);
        Obj_DrawPlayerCar(car_y, COLOR_ROAD);

        int16_t exp_x = car_px_x + (PLAYER_CAR_W - EXP_W) / 2;
        int16_t exp_y = (int16_t)car_px_y + ((int16_t)PLAYER_CAR_H - EXP_H) / 2;
        if (exp_x < 0) exp_x = 0;
        if (exp_y < GAME_OFFSET_Y) exp_y = GAME_OFFSET_Y;
        if (exp_y + EXP_H > GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
            exp_y = GAME_OFFSET_Y + LOGICAL_H * SCALE_Y - EXP_H;
        }

        for (uint8_t step = 0; step < 6; step++) {
            Obj_DrawExplosionFrame(exp_x, exp_y, step / 2);
            osDelay(140);
        }
        LCD_FillRect_SPI5(exp_x, exp_y, EXP_W, EXP_H, COLOR_ROAD);
        osDelay(1100);
    } else {
        /* СЦЕНАРИЙ 2: Отпало колесо -> короткий хлопок (SFX_WHEEL_POP) */
        SoundFX_Play(SFX_WHEEL_POP);

        if (car_y <= 3) car_y = 4;
        if (car_y >= LOGICAL_H - 9) car_y = LOGICAL_H - 10;
        prev_car_y = car_y;
        car_px_y = GAME_OFFSET_Y + (car_y * SCALE_Y);

        LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
        Road_DrawDottedLines(road_offset);
        Obj_DrawPlayerCar(car_y, COLOR_CAR);

        int16_t wheel_slot_x = car_px_x + PLAYER_CAR_W - 15;
        int16_t wheel_slot_y = car_px_y + PLAYER_CAR_H - 11;
        LCD_FillRect_SPI5(wheel_slot_x, wheel_slot_y, WHEEL_SCALED_W, WHEEL_SCALED_H, COLOR_ROAD);

        /* Фаза 1: Отпавшее колесо укатывается вперёд */
        int16_t lost_x = wheel_slot_x + WHEEL_SCALED_W;
        int16_t lost_y = wheel_slot_y;
        for (uint8_t step = 0; step < 12; step++) {
            LCD_FillRect_SPI5(lost_x, lost_y, WHEEL_SCALED_W, WHEEL_SCALED_H, COLOR_ROAD);
            lost_x += 14;
            lost_y += (step % 2 == 0) ? 1 : -1;
            if (lost_x + WHEEL_SCALED_W < SCREEN_W) {
                Obj_DrawWheel(lost_x, lost_y, COLOR_ROAD);
            }
            osDelay(75);
        }

        /* Ставим гараж garaj.h на обочине над машиной */
        int16_t mech_x = wheel_slot_x + 12;
        int16_t gar_w  = 56;
        int16_t gar_h  = 46;
        int16_t gar_x  = mech_x - 20;
        int16_t gar_y  = GAME_OFFSET_Y - gar_h;
        if (gar_x < 4) gar_x = 4;
        if (gar_x + gar_w > SCREEN_W - 4) gar_x = SCREEN_W - 4 - gar_w;

        Col_DrawGarageAt(gar_x, gar_y, gar_w, gar_h);

        /* Фаза 2: Механик идёт с гаража (наложен поверх картинки гаража) */
        int16_t mech_y = gar_y + 14;
        int16_t target_mech_y = wheel_slot_y - (MECH_DRAW_H - WHEEL_SCALED_H);

        while (mech_y < target_mech_y) {
            Col_EraseOverGarage(mech_x, mech_y, MECH_DRAW_W, MECH_DRAW_H, gar_x, gar_y, gar_w, gar_h);
            Col_EraseOverGarage(mech_x - WHEEL_SCALED_W, mech_y + 10, WHEEL_SCALED_W, WHEEL_SCALED_H, gar_x, gar_y, gar_w, gar_h);

            mech_y += 6;
            if (mech_y > target_mech_y) mech_y = target_mech_y;

            Obj_DrawMechanic(mech_x, mech_y);
            uint16_t w_bg = ((mech_y + 10) < GAME_OFFSET_Y) ? Road_GetSectorBgColor() : COLOR_ROAD;
            Obj_DrawWheel(mech_x - WHEEL_SCALED_W, mech_y + 10, w_bg);

            Road_DrawDottedLines(road_offset);
            Obj_DrawPlayerCar(car_y, COLOR_CAR);
            LCD_FillRect_SPI5(wheel_slot_x, wheel_slot_y, WHEEL_SCALED_W, WHEEL_SCALED_H, COLOR_ROAD);
            osDelay(75);
        }

        /* Фаза 3: Прикручиваем колесо со вспышками искр */
        Col_EraseOverGarage(mech_x - WHEEL_SCALED_W, mech_y + 10, WHEEL_SCALED_W, WHEEL_SCALED_H, gar_x, gar_y, gar_w, gar_h);
        for (uint8_t k = 0; k < 10; k++) {
            Obj_DrawWheel(wheel_slot_x, wheel_slot_y, COLOR_ROAD);
            Obj_DrawMechanic(mech_x, mech_y);

            int16_t sp_x = wheel_slot_x + (rand() % 10);
            int16_t sp_y = wheel_slot_y + (rand() % 12);
            LCD_FillRect_SPI5(sp_x, sp_y, 3, 3, (k % 2 == 0) ? 0xFFE0 : 0xFFFF);
            osDelay(90);
            LCD_FillRect_SPI5(sp_x, sp_y, 3, 3, COLOR_ROAD);
        }

        /* Фаза 4: Механик уходит вниз к зелёной траве */
        int16_t grass_y = GAME_OFFSET_Y + LOGICAL_H * SCALE_Y;
        while (mech_y < grass_y) {
            Col_EraseOverGarage(mech_x, mech_y, MECH_DRAW_W, MECH_DRAW_H, gar_x, gar_y, gar_w, gar_h);
            mech_y += 8;
            Road_DrawDottedLines(road_offset);
            Obj_DrawPlayerCar(car_y, COLOR_CAR);
            Obj_DrawWheel(wheel_slot_x, wheel_slot_y, COLOR_ROAD);

            if (mech_y < grass_y) {
                Obj_DrawMechanic(mech_x, mech_y);
            }
            osDelay(70);
        }

        /* По окончании коллизии стираем и механика, и гараж */
        Col_EraseGarageAt(gar_x, gar_y, gar_w, gar_h);
    }

    /* Возвращаем болид на чистую дорогу */
    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
    car_y = 14;
    prev_car_y = car_y;
    rival_x = -RIVAL_W;
    rival_exploding = 0;
    barrel_x = SCREEN_W + (rand() % 80);
    Obj_DrawPlayerCar(car_y, COLOR_CAR);
}



void Col_HandleEngineOverheat(void) {
    uint16_t sky_bg = Road_GetSectorBgColor();

    /* Задымился двигатель -> запускаем шипение пара и дыма (SFX_ENGINE_HISS) */
    SoundFX_Play(SFX_ENGINE_HISS);

    if (prev_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
        prev_gas_x = -1;
    }

    if (car_y < 6) {
        Obj_DrawPlayerCar(car_y, COLOR_ROAD);
        car_y = 6;
        prev_car_y = car_y;
    }

    uint16_t car_px_x = car_x * SCALE_X;
    uint16_t car_px_y = GAME_OFFSET_Y + (car_y * SCALE_Y);
    uint16_t center_x = car_px_x + (PLAYER_CAR_W / 2);

    static const uint16_t smoke_palette[4] = {0xF800, 0xFFE0, 0xFFFF, 0x0000};
    static int16_t px_x[500];
    static int16_t px_y[500];

    /* Фаза 1 (3.0 сек): Конус из 500 пикселей вверх и по всей машине */
    for (uint8_t frame = 0; frame < 30; frame++) {
        if (frame == 15) {
            SoundFX_Play(SFX_ENGINE_HISS);
        }
        Road_DrawDottedLines(road_offset);
        Obj_DrawPlayerCar(car_y, COLOR_CAR);

        for (uint16_t i = 0; i < 500; i++) {
            int16_t rx, ry;
            if (i < 200) {
                rx = car_px_x + (rand() % PLAYER_CAR_W);
                ry = car_px_y + (rand() % PLAYER_CAR_H);
            } else {
                int16_t dy = rand() % 48;
                int16_t half_w = (PLAYER_CAR_W / 2) + ((dy * 2) / 3);
                rx = center_x - half_w + (rand() % (half_w * 2));
                ry = car_px_y - dy;
            }
            px_x[i] = rx;
            px_y[i] = ry;
            Draw_SinglePixel_SPI5(rx, ry, smoke_palette[rand() % 4]);
        }

        osDelay(100);

        for (uint16_t i = 0; i < 500; i++) {
            if (px_y[i] < (int16_t)car_px_y) {
                uint16_t bg = (px_y[i] < GAME_OFFSET_Y) ? sky_bg : COLOR_ROAD;
                Draw_SinglePixel_SPI5(px_x[i], px_y[i], bg);
            }
        }
    }

    Obj_DrawPlayerCar(car_y, COLOR_CAR);

    /* Фаза 2: Механик тушит двигатель водой -> звук струи воды (SFX_WATER_SPLASH) */
    SoundFX_Play(SFX_WATER_SPLASH);

    int16_t mech_x = car_px_x + PLAYER_CAR_W + 65;
    int16_t mech_y = (int16_t)car_px_y - 10;
    if (mech_y < 32) mech_y = 32;

    Obj_DrawMechanic(mech_x, mech_y);

    int16_t hose_x = mech_x + 2;
    int16_t hose_y = mech_y + 12;

    for (uint8_t p = 0; p < 100; p++) {
        int16_t target_x = (int16_t)car_px_x - 8 + (rand() % (PLAYER_CAR_W + 16));
        int16_t target_y = (int16_t)car_px_y - 6 + (rand() % (PLAYER_CAR_H + 12));
        if (target_y < GAME_OFFSET_Y) target_y = GAME_OFFSET_Y;
        if (target_y >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
            target_y = GAME_OFFSET_Y + LOGICAL_H * SCALE_Y - 2;
        }

        uint8_t step = p % 10;
        int16_t arc_x = hose_x + ((target_x - hose_x) * step) / 9;
        int16_t linear_y = hose_y + ((target_y - hose_y) * step) / 9;
        int16_t arc_lift = (step * (9 - step)) * 3 / 4;
        int16_t arc_y = linear_y - arc_lift;

        if (arc_x >= 0 && arc_x + 6 <= SCREEN_W && arc_y >= 0 && arc_y + 2 <= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
            LCD_FillRect_SPI5(arc_x, arc_y, 6, 2, 0x07FF);
        }
        if (step == 9) {
            LCD_FillRect_SPI5(target_x, target_y, 4, 2, 0x07FF);
        }
        osDelay(18);
    }

    osDelay(300);

    /* Зачищаем механика, брызги воды над дорогой цветом фона из SD и восстанавливаем кусты/деревья */
    Obj_EraseMechanicArea(mech_x, mech_y, MECH_DRAW_W, MECH_DRAW_H);
    LCD_FillRect_SPI5(0, 28, SCREEN_W, GAME_OFFSET_Y - 28, sky_bg);
    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
    Road_DrawDottedLines(road_offset);
    Road_DrawBottomGrass(grass_scroll_x);
    Road_UpdateTrees();
    Obj_DrawPlayerCar(car_y, COLOR_CAR);
}

void Col_HandleFallenTree(void) {
    uint16_t sky_bg = Road_GetSectorBgColor();

    /* Падение дерева: короткий скрип -> 3 сек пауза -> грохот падения (SFX_TREE_FALL) */
    SoundFX_Play(SFX_TREE_FALL);

    if (prev_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
        prev_gas_x = -1;
    }
    if (prev_rival_gas_x >= 0) {
        LCD_FillRect_SPI5(prev_rival_gas_x, prev_rival_gas_y, 6, 6, COLOR_ROAD);
        prev_rival_gas_x = -1;
    }

    int16_t spot_x = 155;
    int16_t spot_y = 6;

    /* ЭТАП 1: Дерево стоит у дороги */
    LCD_FillRect_SPI5(spot_x - 4, 0, 50, GAME_OFFSET_Y, sky_bg);
    Draw_TransparentSprite_SPI5(image_data_derevo, TREE_WIDTH, TREE_HEIGHT, spot_x, spot_y, 34, 46);
    osDelay(450);

    /* ЭТАП 2: Сильный порыв ветра дует справа налево в дерево */
    for (uint8_t w = 0; w < 8; w++) {
        LCD_FillRect_SPI5(spot_x - 10, 0, 85, GAME_OFFSET_Y, sky_bg);

        int16_t sway = (w % 2 == 0) ? -2 : 1;
        Draw_TransparentSprite_SPI5(image_data_Tree23, TREE23_W, TREE23_H, spot_x + sway, spot_y + 6, 38, 42);

        for (uint8_t k = 0; k < 70; k++) {
            int16_t shift = (w * 7) % 45;
            int16_t wx = (spot_x + 72) - ((rand() % 55) + (shift / 2));
            int16_t wy = 4 + (rand() % 46);
            uint16_t wcol = (k % 3 == 0) ? 0xFFFF : ((k % 3 == 1) ? 0x07FF : 0xDEFB);

            if (wx >= 0 && wx < SCREEN_W && wy >= 0 && wy < GAME_OFFSET_Y) {
                LCD_FillRect_SPI5(wx, wy, (k % 2 == 0) ? 2 : 1, 1, wcol);
            }
        }
        osDelay(110);
    }

    /* ЭТАП 3: Дерево рухнуло и лежит поперёк трассы */
    LCD_FillRect_SPI5(spot_x - 25, 0, 75, GAME_OFFSET_Y, sky_bg);
    LCD_FillRect_SPI5(spot_x + 10, 34, 14, 10, 0x8200);
    LCD_FillRect_SPI5(spot_x + 11, 33, 12, 3,  0xFD20);

    int16_t fallen_x = spot_x - 10;
    int16_t fallen_y = GAME_OFFSET_Y + 26;
    Draw_TransparentSprite_SPI5(image_data_Tree25, TREE25_W, TREE25_H, fallen_x, fallen_y, 76, 52);
    osDelay(550);

    /* ЭТАП 4: На обочине ставим гараж garaj.h и накладываем поверх него дровосека */
    int16_t gar_w = 56;
    int16_t gar_h = 46;
    int16_t gar_x = spot_x + 36;
    int16_t gar_y = GAME_OFFSET_Y - gar_h;
    Col_DrawGarageAt(gar_x, gar_y, gar_w, gar_h);

    int16_t man_x = gar_x + 12;
    int16_t man_y = gar_y + 12;
    Draw_TransparentSprite_SPI5(image_data_Drovosek32, DROVOSEK32_W, DROVOSEK32_H, man_x, man_y, 32, 32);
    osDelay(500);

    /* ЭТАП 5: Дровосек выходит с гаража на дорогу к упавшему дереву */
    while (man_y < fallen_y + 4) {
        Col_EraseOverGarage(man_x, man_y, 36, 36, gar_x, gar_y, gar_w, gar_h);
        Road_DrawDottedLines(road_offset);
        Draw_TransparentSprite_SPI5(image_data_Tree25, TREE25_W, TREE25_H, fallen_x, fallen_y, 76, 52);

        man_y += 10;
        man_x -= 2;
        Draw_TransparentSprite_SPI5(image_data_Drovosek21, DROVOSEK21_W, DROVOSEK21_H, man_x, man_y, 34, 32);
        osDelay(90);
    }

    /* ЭТАП 6: Дровосек стоит у дерева с бензопилой */
    Col_EraseOverGarage(man_x, man_y, 36, 36, gar_x, gar_y, gar_w, gar_h);
    Draw_TransparentSprite_SPI5(image_data_Tree25, TREE25_W, TREE25_H, fallen_x, fallen_y, 76, 52);
    Draw_TransparentSprite_SPI5(image_data_Drovosek81, DROVOSEK81_W, DROVOSEK81_H, man_x, man_y, 36, 36);
    osDelay(450);

    /* ЭТАП 7: Дровосек пилит дуб на поленья -> запускаем пилу (SFX_CHAINSAW) */
    SoundFX_Play(SFX_CHAINSAW);
    Col_EraseOverGarage(man_x, man_y, 38, 38, gar_x, gar_y, gar_w, gar_h);
    for (uint8_t s = 0; s < 14; s++) {
        LCD_FillRect_SPI5(fallen_x, fallen_y - 4, 115, 62, COLOR_ROAD);
        Road_DrawDottedLines(road_offset);

        int16_t vib = (s % 2 == 0) ? 1 : -1;
        Draw_TransparentSprite_SPI5(image_data_Tree25, TREE25_W, TREE25_H, fallen_x, fallen_y, 76, 52);
        Draw_TransparentSprite_SPI5(image_data_Drovosek4, DROVOSEK4_W, DROVOSEK4_H, man_x + vib, man_y - 2, 40, 40);

        for (uint8_t sp = 0; sp < 14; sp++) {
            int16_t sx = man_x - 8 + (rand() % 24);
            int16_t sy = man_y + 10 + (rand() % 24);
            uint16_t scol = (sp % 3 == 0) ? 0xFFFF : ((sp % 3 == 1) ? 0xFFE0 : 0xFD20);
            LCD_FillRect_SPI5(sx, sy, 3, 3, scol);
        }
        osDelay(95);
    }

    /* ЭТАП 8: Дорога расчищена — дровосек несёт спиленное полено наверх в гараж */
    LCD_FillRect_SPI5(fallen_x, fallen_y - 6, 120, 66, COLOR_ROAD);
    while (man_y > gar_y + 8) {
        Col_EraseOverGarage(man_x, man_y, 38, 46, gar_x, gar_y, gar_w, gar_h);
        Road_DrawDottedLines(road_offset);
        man_y -= 10;
        Draw_TransparentSprite_SPI5(image_data_Drovosek_neset11, DROVOSEK_NESET11_W, DROVOSEK_NESET11_H,
                                    man_x, man_y, 34, 44);
        osDelay(90);
    }

    /* ЭТАП 9: По окончании коллизии стираем и дровосека, и гараж, и пень! */
    Col_EraseOverGarage(man_x, man_y, 38, 46, gar_x, gar_y, gar_w, gar_h);
    osDelay(250);
    LCD_FillRect_SPI5(spot_x - 10, 0, 110, GAME_OFFSET_Y, sky_bg);
    Col_EraseGarageAt(gar_x, gar_y, gar_w, gar_h);

    /* Восстанавливаем разметку и машины на трассе */
    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
    Road_DrawDottedLines(road_offset);
    Obj_DrawPlayerCar(car_y, COLOR_CAR);
}


        static void Draw_PuddlePolygon_SPI5(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color) {
            if (rx <= 0 || ry <= 0) return;

            int32_t rx2 = (int32_t)rx * rx;
            int32_t ry2 = (int32_t)ry * ry;
            int32_t limit = rx2 * ry2;

            for (int16_t dy = -ry; dy <= ry; dy++) {
                int16_t py = cy + dy;
                if (py < GAME_OFFSET_Y || py >= GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) continue;

                int32_t dy2_rx2 = (int32_t)dy * dy * rx2;
                if (dy2_rx2 > limit) continue;

                int16_t max_dx = 0;
                while ((int32_t)(max_dx + 1) * (max_dx + 1) * ry2 + dy2_rx2 <= limit) {
                    max_dx++;
                }

                int16_t x1 = cx - max_dx;
                int16_t w  = max_dx * 2 + 1;
                if (x1 < 0) { w += x1; x1 = 0; }
                if (x1 + w > SCREEN_W) w = SCREEN_W - x1;

                if (w > 0) {
                    LCD_FillRect_SPI5(x1, py, w, 1, color);
                }
            }
        }

        void Col_HandleFloodPuddle(void) {
            SoundFX_Play(SFX_WATER_SPLASH);

            if (prev_gas_x >= 0) {
                LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
                prev_gas_x = -1;
            }
            if (prev_rival_gas_x >= 0) {
                LCD_FillRect_SPI5(prev_rival_gas_x, prev_rival_gas_y, 6, 6, COLOR_ROAD);
                prev_rival_gas_x = -1;
            }

            Obj_DrawPlayerCar(car_y, COLOR_ROAD);
            car_y = 14;
            prev_car_y = car_y;
            Obj_DrawPlayerCar(car_y, COLOR_CAR);

            uint16_t car_px_x = car_x * SCALE_X;
            uint16_t car_px_y = GAME_OFFSET_Y + (car_y * SCALE_Y);

            static int16_t drop_x[500];
            static int16_t drop_y[500];

            uint8_t cid = racers[active_racer_idx].car_idx;
            uint8_t waves = (cid == 2 || cid == 5) ? 2 : 1;

            for (uint8_t wave = 0; wave < waves; wave++) {
                SoundFX_Play(SFX_WATER_SPLASH);
                uint8_t rain_frames = (wave == 0) ? 18 : 14;
                for (uint8_t frame = 0; frame < rain_frames; frame++) {
                    Road_DrawDottedLines(road_offset);
                    Obj_DrawPlayerCar(car_y, COLOR_CAR);

                    for (uint16_t i = 0; i < 500; i++) {
                        int16_t rx = rand() % (SCREEN_W - 4);
                        int16_t ry = GAME_OFFSET_Y + (rand() % (LOGICAL_H * SCALE_Y - 6));
                        drop_x[i] = rx;
                        drop_y[i] = ry;

                        uint16_t rcol = (i % 3 == 0) ? 0xFFFF : ((i % 3 == 1) ? 0x07FF : 0x051F);
                        Draw_SinglePixel_SPI5(rx, ry, rcol);
                        Draw_SinglePixel_SPI5(rx - 1, ry + 3, rcol);
                    }

                    osDelay(85);

                    for (uint16_t i = 0; i < 500; i++) {
                        Draw_SinglePixel_SPI5(drop_x[i], drop_y[i], COLOR_ROAD);
                        Draw_SinglePixel_SPI5(drop_x[i] - 1, drop_y[i] + 3, COLOR_ROAD);
                    }
                }

                int16_t puddle_cx = car_px_x + PLAYER_CAR_W + 24;
                int16_t puddle_cy = car_px_y + (PLAYER_CAR_H / 2) + 2;

                for (int16_t step = 1; step <= 6; step++) {
                    int16_t rx = step * 9;
                    int16_t ry = step * 5;
                    Draw_PuddlePolygon_SPI5(puddle_cx, puddle_cy, rx, ry, 0x041F);
                    Draw_PuddlePolygon_SPI5(puddle_cx, puddle_cy, rx - 4, ry - 2, 0x07FF);

                    Obj_DrawPlayerCar(car_y, COLOR_CAR);
                    int16_t front_half_x = car_px_x + (PLAYER_CAR_W / 2);
                    LCD_FillRect_SPI5(front_half_x, car_px_y + 4, (PLAYER_CAR_W / 2) + 6, PLAYER_CAR_H - 4, 0x07FF);
                    osDelay(95);
                }


                /* ========================================================================= */
                /*                      RACE_COLLISIONS.C — ЧАСТЬ 4 ИЗ 4                     */
                /* ========================================================================= */
                        /* 3. Помпоносец (Pompa11) справа от лужи: откачивает воду (SFX_WATER_SPLASH) */
                        SoundFX_Play(SFX_WATER_SPLASH);
                        int16_t pomp_x = puddle_cx + 58;
                        int16_t pomp_y = puddle_cy - 26;
                        if (pomp_y < GAME_OFFSET_Y) pomp_y = GAME_OFFSET_Y;

                        Draw_Pompa11_SPI5(pomp_x, pomp_y, 38, 54);
                        osDelay(250);

                        int16_t nozzle_x = pomp_x + 24;
                        int16_t nozzle_y = pomp_y + 24;

                        for (int16_t drain = 16; drain >= 0; drain--) {
                            LCD_FillRect_SPI5(puddle_cx - 56, puddle_cy - 32, 114, 64, COLOR_ROAD);
                            Road_DrawDottedLines(road_offset);

                            int16_t cur_rx = (drain * 54) / 16;
                            int16_t cur_ry = (drain * 30) / 16;

                            if (cur_rx > 2 && cur_ry > 2) {
                                Draw_PuddlePolygon_SPI5(puddle_cx, puddle_cy, cur_rx, cur_ry, 0x041F);
                                Draw_PuddlePolygon_SPI5(puddle_cx, puddle_cy, cur_rx - 3, cur_ry - 2, 0x07FF);
                            }

                            Obj_DrawPlayerCar(car_y, COLOR_CAR);
                            if (drain > 2) {
                                int16_t front_w = ((PLAYER_CAR_W / 2) * drain) / 16;
                                int16_t front_x = car_px_x + PLAYER_CAR_W - front_w;
                                LCD_FillRect_SPI5(front_x, car_px_y + 6, front_w + 4, PLAYER_CAR_H - 6, 0x07FF);
                            }

                            Draw_Pompa11_SPI5(pomp_x, pomp_y, 38, 54);
                            LCD_FillRect_SPI5(nozzle_x + 12, GAME_OFFSET_Y, 64, 56, COLOR_ROAD);

                            if (drain > 0) {
                                uint8_t phase = (16 - drain) % 4;
                                for (uint8_t arc_id = 0; arc_id < 4; arc_id++) {
                                    int16_t end_x = nozzle_x + 56;
                                    int16_t end_y = nozzle_y - 10 - (arc_id * 4);

                                    for (int16_t step = phase; step <= 24; step += 4) {
                                        int16_t px = nozzle_x + ((end_x - nozzle_x) * step) / 24;
                                        int16_t lin_y = nozzle_y + ((end_y - nozzle_y) * step) / 24;
                                        int16_t arch = (step * (24 - step)) / 16;
                                        int16_t py = lin_y - arch;

                                        if (px >= nozzle_x + 10 && px + 2 < SCREEN_W &&
                                            py >= GAME_OFFSET_Y && py < GAME_OFFSET_Y + LOGICAL_H * SCALE_Y) {
                                            uint16_t scol = ((step / 4 + arc_id) % 2 == 0) ? 0x07FF : 0xFFFF;
                                            LCD_FillRect_SPI5(px, py, 2, 1, scol);
                                        }
                                    }
                                }
                            }
                            osDelay(95);
                        }

                        /* 4. Остатки воды растекаются тонкими лужицами вокруг */
                        for (uint8_t r_step = 0; r_step < 4; r_step++) {
                            for (uint8_t k = 0; k < 14; k++) {
                                int16_t wx = puddle_cx - 45 + (rand() % 90);
                                int16_t wy = puddle_cy - 22 + (rand() % 44);
                                if (wy >= GAME_OFFSET_Y && wy < GAME_OFFSET_Y + LOGICAL_H * SCALE_Y - 2) {
                                    LCD_FillRect_SPI5(wx, wy, 5 - r_step, 1, 0x07FF);
                                }
                            }
                            Obj_DrawPlayerCar(car_y, COLOR_CAR);
                            osDelay(80);
                        }

                        LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
                        Road_DrawDottedLines(road_offset);
                        Obj_DrawPlayerCar(car_y, COLOR_CAR);
                        if (wave + 1 < waves) {
                            osDelay(250);
                        }
                    }
                }

                /* ========================================================================= */
                /* НОВАЯ КОЛЛИЗИЯ 1: ОТПАЛИ ВСЕ 4 КОЛЕСА -> КОРОТКИЙ ХЛОПОК (SFX_WHEEL_POP)  */
                /* ========================================================================= */
                void Col_HandleAllFourWheelsLost(void) {
                    racers[active_racer_idx].crashes++;
                    SoundFX_Play(SFX_WHEEL_POP);

                    if (prev_gas_x >= 0) {
                        LCD_FillRect_SPI5(prev_gas_x, prev_gas_y, 6, 6, COLOR_ROAD);
                        prev_gas_x = -1;
                    }

                    if (car_y < 5) car_y = 5;
                    if (car_y > LOGICAL_H - 11) car_y = LOGICAL_H - 11;
                    prev_car_y = car_y;

                    uint16_t car_px_x = car_x * SCALE_X;
                    uint16_t car_px_y = GAME_OFFSET_Y + (car_y * SCALE_Y);

                    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
                    Road_DrawDottedLines(road_offset);
                    Obj_DrawPlayerCar(car_y, COLOR_CAR);

                    int16_t w0_x = (int16_t)car_px_x + PLAYER_CAR_W + 10;
                    int16_t w1_x = (int16_t)car_px_x + PLAYER_CAR_W - 6;
                    int16_t w2_x = (int16_t)car_px_x + 4;
                    int16_t w3_x = (int16_t)car_px_x - 14;
                    if (w3_x < 2) w3_x = (int16_t)car_px_x + 22;

                    int16_t w0_y = (int16_t)car_px_y + PLAYER_CAR_H + 2;
                    int16_t w1_y = (int16_t)car_px_y - WHEEL_SCALED_H - 2;
                    int16_t w2_y = (int16_t)car_px_y + PLAYER_CAR_H + 4;
                    int16_t w3_y = (int16_t)car_px_y - WHEEL_SCALED_H - 1;

                    int16_t start_x = car_px_x + (PLAYER_CAR_W / 2);
                    int16_t start_y = car_px_y + (PLAYER_CAR_H / 2);

                    for (uint8_t step = 1; step <= 8; step++) {
                        LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
                        Road_DrawDottedLines(road_offset);
                        Obj_DrawPlayerCar(car_y, COLOR_CAR);

                        LCD_FillRect_SPI5(car_px_x + 6, car_px_y + PLAYER_CAR_H - 6, 12, 6, COLOR_ROAD);
                        LCD_FillRect_SPI5(car_px_x + PLAYER_CAR_W - 16, car_px_y + PLAYER_CAR_H - 6, 12, 6, COLOR_ROAD);

                        Obj_DrawWheel(start_x + ((w0_x - start_x) * step) / 8, start_y + ((w0_y - start_y) * step) / 8, COLOR_ROAD);
                        Obj_DrawWheel(start_x + ((w1_x - start_x) * step) / 8, start_y + ((w1_y - start_y) * step) / 8, COLOR_ROAD);
                        Obj_DrawWheel(start_x + ((w2_x - start_x) * step) / 8, start_y + ((w2_y - start_y) * step) / 8, COLOR_ROAD);
                        Obj_DrawWheel(start_x + ((w3_x - start_x) * step) / 8, start_y + ((w3_y - start_y) * step) / 8, COLOR_ROAD);

                        osDelay(85);
                    }

                    osDelay(1500);

                    int16_t mech_x = car_px_x + PLAYER_CAR_W + 24;
                    int16_t mech_y = car_px_y - 4;
                    Obj_DrawMechanic(mech_x, mech_y);

                    for (uint8_t w = 0; w < 4; w++) {
                        int16_t wx = (w == 0) ? w0_x : ((w == 1) ? w1_x : ((w == 2) ? w2_x : w3_x));
                        int16_t wy = (w == 0) ? w0_y : ((w == 1) ? w1_y : ((w == 2) ? w2_y : w3_y));

                        LCD_FillRect_SPI5(wx, wy, WHEEL_SCALED_W, WHEEL_SCALED_H, COLOR_ROAD);
                        int16_t spark_x = car_px_x + 8 + (w * 10);
                        int16_t spark_y = car_px_y + PLAYER_CAR_H - 5;
                        LCD_FillRect_SPI5(spark_x, spark_y, 4, 4, 0xFFE0);
                        osDelay(220);
                        LCD_FillRect_SPI5(spark_x, spark_y, 4, 4, COLOR_ROAD);
                    }

                    Obj_EraseMechanicArea(mech_x, mech_y, MECH_DRAW_W, MECH_DRAW_H);
                    LCD_FillRect_SPI5(0, GAME_OFFSET_Y, SCREEN_W, LOGICAL_H * SCALE_Y, COLOR_ROAD);
                    Road_DrawDottedLines(road_offset);
                    Obj_DrawPlayerCar(car_y, COLOR_CAR);
                }
