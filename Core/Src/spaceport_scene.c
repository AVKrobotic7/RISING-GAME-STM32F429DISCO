/*
 * spaceport_scene.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: Fujitsu_PC
 */
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "spaceport_scene.h"
#include "race_common.h"
#include "spaceport_tower.h"
#include "astronaut_walk.h"
#include "astronaut_walk_step.h"
#include "astronaut_wave.h"
#include "launch_pad.h"
#include "plamia.h"
#include "upiter.h"
#include "saturn.h"
#include "eart.h"
#include "asteroid.h"
#include "ship1.h"
#include "ship2.h"
#include "ship3.h"
#include "ship4.h"
#include "ship5.h"
#include "ship6.h"
#include "ship7.h"
#include "sound_fx.h"

extern void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

static const char * const ship_names[7] = {
    "1-FALCON   ",
    "2-LIGHTNING",
    "3-BURAN    ",
    "4-ORION    ",
    "5-COMET    ",
    "6-PHOENIX  ",
    "7-TITAN    "
};

#define GROUND_Y        206
#define TOWER_W_150     94
#define TOWER_H_150     133
#define TOWER_X         224
#define TOWER_Y         (GROUND_Y - TOWER_H_150)

#define PAD_W_150       105
#define PAD_H_150       114
#define PAD_X           110
#define PAD_Y           (GROUND_Y - PAD_H_150)

/* Вывод 16-битного спрайта с прозрачным фоном */
static void Draw_SpaceSprite_SPI5(const uint16_t *data, uint16_t orig_w, uint16_t orig_h,
                                  int16_t x, int16_t y, uint16_t draw_w, uint16_t draw_h,
                                  uint8_t swap_bytes) {
    for (uint16_t row = 0; row < draw_h; row++) {
        int16_t cur_y = y + row;
        if (cur_y < 0 || cur_y >= SCREEN_H) continue;

        uint16_t src_row = (row * orig_h) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            int16_t cur_x = x + col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_col = (col * orig_w) / draw_w;
            uint16_t px = data[src_row * orig_w + src_col];

            if (px == 0xFFFF || px == 0xDFFF || px == 0xBEF7 || px == 0xDFF7 ||
                px == 0xFBDE || px == 0xDEFF || px == 0xBFF7) {
                continue;
            }

            uint16_t color = swap_bytes ? (uint16_t)((px >> 8) | (px << 8)) : px;
            if (color == 0xFFFF || color == 0xDFFF || color == 0xF7BE || color == 0xF7DF) {
                continue;
            }

            Draw_SinglePixel_SPI5(cur_x, cur_y, color);
        }
    }
}

/* Вывод планет и астероида с прозрачным фоном */
static void Draw_PlanetSprite_SPI5(const uint16_t *data, uint16_t orig_w, uint16_t orig_h,
                                   int16_t x, int16_t y, uint16_t draw_w, uint16_t draw_h) {
    for (uint16_t row = 0; row < draw_h; row++) {
        int16_t cur_y = y + row;
        if (cur_y < 0 || cur_y >= SCREEN_H) continue;

        uint16_t src_row = (row * orig_h) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            int16_t cur_x = x + col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_col = (col * orig_w) / draw_w;
            uint32_t idx = ((uint32_t)src_row * orig_w + src_col) * 2;
            uint16_t color = (data[idx] & 0xFF00) | (data[idx + 1] >> 8);

            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xF7BF || color == 0xEF7D || color == 0xEF5D ||
                color == 0xDFFF || color == 0xBEF7) {
                continue;
            }

            Draw_SinglePixel_SPI5(cur_x, cur_y, color);
        }
    }
}

/* Получение размеров повёрнутой вверх на 90° ракеты (+150%) */
static void Get_VerticalShipSize_150(uint8_t ship_idx, uint16_t *out_w, uint16_t *out_h) {
    uint16_t ow = SHIP1_W, oh = SHIP1_H;
    switch (ship_idx) {
        case 0: ow = SHIP1_W; oh = SHIP1_H; break;
        case 1: ow = SHIP2_W; oh = SHIP2_H; break;
        case 2: ow = SHIP3_W; oh = SHIP3_H; break;
        case 3: ow = SHIP4_W; oh = SHIP4_H; break;
        case 4: ow = SHIP5_W; oh = SHIP5_H; break;
        case 5: ow = SHIP6_W; oh = SHIP6_H; break;
        case 6: ow = SHIP7_W; oh = SHIP7_H; break;
    }
    *out_w = (oh * 3) / 2;
    *out_h = (ow * 3) / 2;
}

/* Вывод ракеты с поворотом на 90° ВВЕРХ и увеличением на +50% */
static void Draw_VerticalShipOnPad_150(uint8_t ship_idx, int16_t pad_center_x, int16_t bottom_y) {
    const uint16_t *ptr = image_data_ship1;
    uint16_t ow = SHIP1_W, oh = SHIP1_H;

    switch (ship_idx) {
        case 0: ptr = image_data_ship1; ow = SHIP1_W; oh = SHIP1_H; break;
        case 1: ptr = image_data_ship2; ow = SHIP2_W; oh = SHIP2_H; break;
        case 2: ptr = image_data_ship3; ow = SHIP3_W; oh = SHIP3_H; break;
        case 3: ptr = image_data_ship4; ow = SHIP4_W; oh = SHIP4_H; break;
        case 4: ptr = image_data_ship5; ow = SHIP5_W; oh = SHIP5_H; break;
        case 5: ptr = image_data_ship6; ow = SHIP6_W; oh = SHIP6_H; break;
        case 6: ptr = image_data_ship7; ow = SHIP7_W; oh = SHIP7_H; break;
    }

    uint16_t rot_w = (oh * 3) / 2;
    uint16_t rot_h = (ow * 3) / 2;

    int16_t start_x = pad_center_x - (int16_t)(rot_w / 2);
    int16_t start_y = bottom_y - (int16_t)rot_h;

    for (uint16_t row = 0; row < rot_h; row++) {
        int16_t cur_y = start_y + row;
        if (cur_y < 0 || cur_y >= SCREEN_H) continue;

        uint16_t src_col = (ow - 1) - ((row * ow) / rot_h);

        for (uint16_t col = 0; col < rot_w; col++) {
            int16_t cur_x = start_x + col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_row = (col * oh) / rot_w;
            uint16_t px = ptr[src_row * ow + src_col];

            if (px == 0xFFFF || px == 0xDFFF || px == 0xBEF7 || px == 0xDFF7 ||
                px == 0xFBDE || px == 0xDEFF || px == 0xBFF7) {
                continue;
            }

            uint16_t color = (uint16_t)((px >> 8) | (px << 8));
            if (color == 0xFFFF || color == 0xDFFF || color == 0xF7BE || color == 0xF7DF) {
                continue;
            }

            Draw_SinglePixel_SPI5(cur_x, cur_y, color);
        }
    }
}

/* Рисует ТОЛЬКО ракету и пламя (БЕЗ перерисовки стартовой площадки, чтобы она не мерцала) */
static void Draw_ShipAndFlameOnly(uint8_t ship_idx, int16_t ship_bottom_y,
                                  uint16_t flame_w, uint16_t flame_h) {
    int16_t nozzle_cx = PAD_X + (PAD_W_150 / 2);
    Draw_VerticalShipOnPad_150(ship_idx, nozzle_cx, ship_bottom_y);

    if (flame_w > 0 && flame_h > 0 && ship_bottom_y < GROUND_Y - 2) {
        Draw_SpaceSprite_SPI5(image_data_plamia, PLAMIA_W, PLAMIA_H,
                              nozzle_cx - (int16_t)(flame_w / 2), ship_bottom_y - 2,
                              flame_w, flame_h, 1);
    }
}

/* Статичный фон космодрома + стартовая площадка рисуются ОДИН РАЗ */
static void Draw_SpaceportBackground(void) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, GROUND_Y, 0x000A);
    for (uint8_t s = 0; s < 40; s++) {
        uint16_t sx = (s * 47 + 19) % SCREEN_W;
        uint16_t sy = (s * 29 + 11) % 105;
        Draw_SinglePixel_SPI5(sx, sy, (s % 2 == 0) ? 0xFFFF : 0x07FF);
    }

    Draw_PlanetSprite_SPI5(image_data_saturn,   SATURN_W,   SATURN_H,   14,  62, 36, 22);
    Draw_PlanetSprite_SPI5(image_data_asteroid, ASTEROID_W, ASTEROID_H, 74,  76, 20, 16);
    Draw_PlanetSprite_SPI5(image_data_upiter,   UPITER_W,   UPITER_H,   216, 36, 30, 28);
    Draw_PlanetSprite_SPI5(image_data_eart,     EART_W,     EART_H,     276, 12, 32, 33);

    LCD_FillRect_SPI5(0, GROUND_Y, SCREEN_W, SCREEN_H - GROUND_Y, 0x4208);
    LCD_FillRect_SPI5(0, GROUND_Y, SCREEN_W, 2, 0x8410);

    /* Стартовая площадка и башня космопорта рисуются один раз */
    Draw_SpaceSprite_SPI5(image_data_Launch_pad, LAUNCH_PAD_W, LAUNCH_PAD_H,
                          PAD_X, PAD_Y, PAD_W_150, PAD_H_150, 0);
    Draw_SpaceSprite_SPI5(image_data_spaceport_tower, SPACEPORT_TOWER_W, SPACEPORT_TOWER_H,
                          TOWER_X, TOWER_Y, TOWER_W_150, TOWER_H_150, 1);
}

uint8_t Spaceport_RunScene(uint8_t champion_idx) {
    uint8_t selected_ship = 0;
    uint8_t prev_up = GPIO_PIN_SET, prev_down = GPIO_PIN_SET;
    uint8_t prev_b1 = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;

    int16_t ship_base_y = GROUND_Y - 18;
    int16_t pad_cx = PAD_X + (PAD_W_150 / 2);

    /* Фон и стартовая площадка рисуются ОДИН РАЗ */
    Draw_SpaceportBackground();
    Draw_ShipAndFlameOnly(selected_ship, ship_base_y, 10, 12);

    uint8_t p_idx = racers[champion_idx].player_idx;
    if (p_idx >= 7) p_idx = 0;

    char champ_buf[32];
    snprintf(champ_buf, sizeof(champ_buf), "CHAMPION: %s", player_names[p_idx]);
    DrawString_Small8x12(8, 4,  champ_buf, 0xFFE0, 0x000A);
    DrawString_Small8x12(8, 18, "PA1/PA2: ROCKET | B1: LAUNCH!", 0x07FF, 0x000A);
    DrawString_BigSPI(8, 34, ship_names[selected_ship], 0x07E0, 0x000A);

    /* 1. АСТРОНАВТ ИДЁТ СЛЕВА К СТАРТОВОЙ ПЛОЩАДКЕ */
    int16_t astro_x = 6;
    uint8_t step_toggle = 0;
    while (astro_x < 72) {
        LCD_FillRect_SPI5((astro_x > 2) ? (astro_x - 2) : 0, GROUND_Y - 68, 46, 68, 0x000A);
        astro_x += 6;
        step_toggle ^= 1;

        if (step_toggle == 0) {
            Draw_SpaceSprite_SPI5(image_data_astronaut_walk, ASTRONAUT_WALK_W, ASTRONAUT_WALK_H,
                                  astro_x, GROUND_Y - 66, 35, 66, 0);
        } else {
            Draw_SpaceSprite_SPI5(image_data_astronaut_walk_step, ASTRONAUT_WALK_STEP_W, ASTRONAUT_WALK_STEP_H,
                                  astro_x, GROUND_Y - 67, 40, 67, 0);
        }
        osDelay(110);
    }

    /* 2. АСТРОНАВТ ПРИВЕТСТВУЕТ */
    LCD_FillRect_SPI5(astro_x - 2, GROUND_Y - 68, 46, 68, 0x000A);
    Draw_SpaceSprite_SPI5(image_data_astronaut_wave, ASTRONAUT_WAVE_W, ASTRONAUT_WAVE_H,
                          astro_x, GROUND_Y - 64, 35, 64, 0);

    /* 3. ВЫБОР РАКЕТЫ: стираем и перерисовываем ТОЛЬКО саму ракету (стол не трогаем!) */
    uint8_t idle_flame_phase = 0;
    while (1) {
        uint8_t cur_up   = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
        uint8_t cur_down = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
        uint8_t cur_b1   = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;
        uint8_t changed  = 0;

        if (cur_up == GPIO_PIN_RESET && prev_up == GPIO_PIN_SET) {
            selected_ship = (selected_ship + 1) % 7;
            changed = 1;
        }
        if (cur_down == GPIO_PIN_RESET && prev_down == GPIO_PIN_SET) {
            selected_ship = (selected_ship + 6) % 7;
            changed = 1;
        }
        prev_up = cur_up;
        prev_down = cur_down;

        idle_flame_phase = (idle_flame_phase + 1) % 9;
        uint16_t fw = (idle_flame_phase < 3) ? 9  : ((idle_flame_phase < 6) ? 12 : 10);
        uint16_t fh = (idle_flame_phase < 3) ? 10 : ((idle_flame_phase < 6) ? 15 : 12);

        if (changed) {
            SoundFX_Play(SFX_MENU_BEEP);
            LCD_FillRect_SPI5(PAD_X + 12, 56, PAD_W_150 - 24, ship_base_y - 56 + 16, 0x000A);
            Draw_SpaceSprite_SPI5(image_data_Launch_pad, LAUNCH_PAD_W, LAUNCH_PAD_H,
                                  PAD_X, PAD_Y, PAD_W_150, PAD_H_150, 0);
            Draw_ShipAndFlameOnly(selected_ship, ship_base_y, fw, fh);

            LCD_FillRect_SPI5(8, 34, 150, 20, 0x000A);
            DrawString_BigSPI(8, 34, ship_names[selected_ship], 0x07E0, 0x000A);
        } else if (idle_flame_phase % 3 == 0) {
            LCD_FillRect_SPI5(pad_cx - 8, ship_base_y - 2, 16, 18, 0x000A);
            Draw_ShipAndFlameOnly(selected_ship, ship_base_y, fw, fh);
        }

        if (cur_b1 == 1 && prev_b1 == 0) {
            SoundFX_Play(SFX_MENU_BEEP);
            break;
        }
        prev_b1 = cur_b1;
        osDelay(50);
    }

    /* 4. ПОСАДКА В КОРАБЛЬ */
    LCD_FillRect_SPI5(8, 18, 205, 38, 0x000A);
    DrawString_Small8x12(8, 20, "BOARDING ROCKET...", 0xFFE0, 0x000A);
    osDelay(500);

    LCD_FillRect_SPI5(astro_x - 2, GROUND_Y - 68, 46, 68, 0x000A);
    Draw_ShipAndFlameOnly(selected_ship, ship_base_y, 12, 14);

    /* 5. ФОРСАЖ ДВИГАТЕЛЕЙ: бело-жёлтый туман (100 пикселей рандомно) на стартовой площадке */
    SoundFX_Play(SFX_ROCKET_LAUNCH);
    LCD_FillRect_SPI5(8, 18, 205, 22, 0x000A);
    DrawString_BigSPI(8, 20, "LIFT OFF!", 0xF800, 0x000A);

    for (uint8_t p = 0; p < 8; p++) {
        uint16_t fw = (p % 2 == 0) ? 16 : 20;
        uint16_t fh = (p % 2 == 0) ? 18 : 24;
        LCD_FillRect_SPI5(pad_cx - 12, ship_base_y - 2, 24, 24, 0x000A);
        Draw_ShipAndFlameOnly(selected_ship, ship_base_y, fw, fh);

        /* 100 рандомных бело-жёлтых пикселей тумана на стартовой площадке */
        for (uint8_t k = 0; k < 100; k++) {
            int16_t fx = PAD_X + (rand() % PAD_W_150);
            int16_t fy = GROUND_Y - 18 + (rand() % 18);
            uint16_t fcol = (k % 2 == 0) ? 0xFFFF : 0xFFE0;
            Draw_SinglePixel_SPI5(fx, fy, fcol);
        }
        osDelay(110);
    }

    /* 6. СТАРТ РАКЕТЫ ВВЕРХ: стартовую площадку НЕ перерисовываем — двигаем и стираем ТОЛЬКО ракету */
    uint16_t rw = 36, rh = 54;
    Get_VerticalShipSize_150(selected_ship, &rw, &rh);
    int16_t erase_x = pad_cx - (int16_t)(rw / 2) - 2;
    uint16_t erase_w = rw + 4;

    int16_t cur_bottom_y = ship_base_y;
    while (cur_bottom_y > -10) {
        int16_t top_y = cur_bottom_y - (int16_t)rh;
        int16_t bot_y = cur_bottom_y + 30;
        if (bot_y > ship_base_y) bot_y = ship_base_y;
        if (top_y < 0) top_y = 0;

        if (bot_y > top_y) {
            LCD_FillRect_SPI5(erase_x, top_y, erase_w, (uint16_t)(bot_y - top_y), 0x000A);
        }

        cur_bottom_y -= 9;
        Draw_ShipAndFlameOnly(selected_ship, cur_bottom_y, 24, 32);

        /* Поддерживаем бело-жёлтый туман (100 пикселей) на стартовой площадке */
        for (uint8_t k = 0; k < 100; k++) {
            int16_t fx = PAD_X + (rand() % PAD_W_150);
            int16_t fy = GROUND_Y - 18 + (rand() % 18);
            Draw_SinglePixel_SPI5(fx, fy, (k % 2 == 0) ? 0xFFFF : 0xFFE0);
        }
        osDelay(65);
    }

    osDelay(400);
    return selected_ship;
}
