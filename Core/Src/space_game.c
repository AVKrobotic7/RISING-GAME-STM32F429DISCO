/*
 * space_game.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: AVKrobotics
 *
 *      */
/*
 * space_game.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: AVKrobotics
 *
 *      */
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "space_game.h"
#include "race_common.h"
#include "plamia.h"
#include "upiter.h"
#include "saturn.h"
#include "eart.h"
#include "spiral_galactik.h"
#include "black_hole.h"
#include "astro_repair.h"
#include "ufo_rival.h"
#include "ufo_rival1.h"
#include "alien1.h"
#include "alien2.h"
#include "alien3.h"
#include "alien4.h"
#include "ship1.h"
#include "ship2.h"
#include "ship3.h"
#include "ship4.h"
#include "ship5.h"
#include "ship6.h"
#include "ship7.h"
#include "sound_fx.h"
#include "sd_menu.h"
#include "oblako1.h"
#include "tuman1.h"
#include "star.h"
#include "lavra1.h"

extern void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

#define SPACE_BG        0x0000
#define SPACE_TOP_Y     0
#define SPACE_BOT_Y     SCREEN_H

#define PLAYER_START_X  ((SCREEN_W / 2) - 14)
#define PLAYER_START_Y  (SCREEN_H - 40 - 30)

static void Space_DrawSprite16(const uint16_t *data, uint16_t ow, uint16_t oh,
                               int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t swap_bytes) {
    if (dw == 0 || dh == 0) return;
    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + row;
        if (cy < SPACE_TOP_Y || cy >= SPACE_BOT_Y) continue;
        uint16_t sr = (row * oh) / dh;

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = (col * ow) / dw;

            uint16_t px = data[sr * ow + sc];
            if (px == 0xFFFF || px == 0xDFFF || px == 0xBEF7 || px == 0xDFF7 ||
                px == 0xFBDE || px == 0xDEFF || px == 0xBFF7 || px == 0x5EE7) continue;

            uint16_t color = swap_bytes ? (uint16_t)((px >> 8) | (px << 8)) : px;
            if (color == 0xFFFF || color == 0xDFFF || color == 0xF7BE || color == 0xF7DF) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

static void Space_DrawSprite8Pair(const uint16_t *data, uint16_t ow, uint16_t oh,
                                  int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t skip_black) {
    if (dw == 0 || dh == 0) return;
    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + row;
        if (cy < SPACE_TOP_Y || cy >= SPACE_BOT_Y) continue;
        uint16_t sr = (row * oh) / dh;

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = (col * ow) / dw;

            uint32_t idx = ((uint32_t)sr * ow + sc) * 2;
            uint16_t color = (data[idx] & 0xFF00) | (data[idx + 1] >> 8);

            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;
            if (skip_black && color == 0x0000) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

/* Полная зачистка области корабля вместе с пламенем сопла (убирает все хвосты траектории) */
static void Space_EraseShipArea(int16_t x, int16_t y, uint16_t dw, uint16_t dh) {
    int16_t ex = x - 3;
    int16_t ey = y - 3;
    int16_t ew = (int16_t)dw + 6;
    int16_t eh = (int16_t)dh + 12;

    if (ex < 0) { ew += ex; ex = 0; }
    if (ey < SPACE_TOP_Y) { eh -= (SPACE_TOP_Y - ey); ey = SPACE_TOP_Y; }
    if (ex + ew > SCREEN_W) ew = SCREEN_W - ex;
    if (ey + eh > SPACE_BOT_Y) eh = SPACE_BOT_Y - ey;

    if (ew > 0 && eh > 0) {
        LCD_FillRect_SPI5((uint16_t)ex, (uint16_t)ey, (uint16_t)ew, (uint16_t)eh, SPACE_BG);
    }
}

static void Space_DrawShipUp(uint8_t ship_idx, int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t tick) {
    if (dw == 0 || dh == 0) return;
    const uint16_t *ptr = image_data_ship1;
    uint16_t ow = SHIP1_W, oh = SHIP1_H;

    switch (ship_idx % 7) {
        case 0: ptr = image_data_ship1; ow = SHIP1_W; oh = SHIP1_H; break;
        case 1: ptr = image_data_ship2; ow = SHIP2_W; oh = SHIP2_H; break;
        case 2: ptr = image_data_ship3; ow = SHIP3_W; oh = SHIP3_H; break;
        case 3: ptr = image_data_ship4; ow = SHIP4_W; oh = SHIP4_H; break;
        case 4: ptr = image_data_ship5; ow = SHIP5_W; oh = SHIP5_H; break;
        case 5: ptr = image_data_ship6; ow = SHIP6_W; oh = SHIP6_H; break;
        case 6: ptr = image_data_ship7; ow = SHIP7_W; oh = SHIP7_H; break;
    }

    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + row;
        if (cy < SPACE_TOP_Y || cy >= SPACE_BOT_Y) continue;
        uint16_t src_col = (ow - 1) - ((row * ow) / dh);

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t src_row = (col * oh) / dw;

            uint16_t px = ptr[src_row * ow + src_col];
            if (px == 0xFFFF || px == 0xDFFF || px == 0xBEF7 || px == 0xDFF7 ||
                px == 0xFBDE || px == 0xDEFF || px == 0xBFF7) continue;

            uint16_t color = (uint16_t)((px >> 8) | (px << 8));
            if (color == 0xFFFF || color == 0xDFFF || color == 0xF7BE || color == 0xF7DF) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }

    if (dh >= 14) {
        int16_t cx = x + (int16_t)(dw / 2);
        int16_t by = y + (int16_t)dh;
        uint16_t fl = (tick % 2 == 0) ? 5 : 7;
        if (by + fl < SPACE_BOT_Y) {
            LCD_FillRect_SPI5(cx - 2, by, 4, fl, 0xFD20);
            LCD_FillRect_SPI5(cx - 1, by, 2, fl - 2, 0xFFE0);
        }
    }
}


static void Space_DrawTopStars30(uint16_t max_y, uint8_t as_circles) {
	static const uint16_t cols[6] = { 0xFFFF, 0xFFE0, 0x07FF, 0xFFFF, 0xFD20, 0x07E0 };

    for (uint8_t i = 0; i < 30; i++) {
        int16_t sx = 6 + ((i * 61 + 13) % (SCREEN_W - 14));
        int16_t sy = SPACE_TOP_Y + 4 + ((i * 37 + 7) % (max_y - SPACE_TOP_Y - 10));
        uint16_t c = cols[i % 6];
        if (as_circles) {
            LCD_FillRect_SPI5(sx + 1, sy,     2, 1, c);
            LCD_FillRect_SPI5(sx,     sy + 1, 4, 2, c);
            LCD_FillRect_SPI5(sx + 1, sy + 3, 2, 1, c);
        } else {
            Draw_SinglePixel_SPI5(sx, sy, c);
        }
    }
}

static void Space_HandlePlayerExplosionAndRepair(uint8_t ship_idx, int16_t ship_x, int16_t ship_y) {
    SoundFX_Play(SFX_CRASH_BOOM);
    static const uint16_t exp_cols[3] = { 0xFFFF, 0xFFE0, 0xF800 };

    for (uint8_t f = 0; f < 10; f++) {
        LCD_FillRect_SPI5(ship_x - 16, ship_y - 14, 62, 62, SPACE_BG);
        Space_DrawShipUp(ship_idx, ship_x, ship_y, 26, 30, f);

        for (uint8_t p = 0; p < 50; p++) {
            int16_t rx = (ship_x - 14) + (rand() % 56);
            int16_t ry = (ship_y - 12) + (rand() % 54);
            if (rx >= 0 && rx < SCREEN_W && ry >= SPACE_TOP_Y && ry < SPACE_BOT_Y) {
                LCD_FillRect_SPI5(rx, ry, 2, 2, exp_cols[rand() % 3]);
            }
        }
        osDelay(95);
    }

    const uint16_t rw = 18;
    const uint16_t rh = 20;

    for (uint8_t step = 0; step < 12; step++) {
        LCD_FillRect_SPI5(ship_x - 16, ship_y - 14, 72, 62, SPACE_BG);
        Space_DrawShipUp(ship_idx, ship_x, ship_y, 26, 30, step);

        int16_t rep_x = ship_x + 30;
        int16_t rep_y = ship_y + 4 + ((step % 2 == 0) ? 0 : 1);

        for (uint16_t row = 0; row < rh; row++) {
            int16_t cy = rep_y + row;
            if (cy < SPACE_TOP_Y || cy >= SPACE_BOT_Y) continue;
            uint16_t sr = (row * ASTRO_REPAIR_H) / rh;

            for (uint16_t col = 0; col < rw; col++) {
                int16_t cx = rep_x + col;
                if (cx < 0 || cx >= SCREEN_W) continue;

                uint16_t sc = (ASTRO_REPAIR_W - 1) - ((col * ASTRO_REPAIR_W) / rw);
                uint32_t idx = ((uint32_t)sr * ASTRO_REPAIR_W + sc) * 2;
                uint16_t color = (image_data_astro_repair[idx] & 0xFF00) | (image_data_astro_repair[idx + 1] >> 8);

                if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                    color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;

                Draw_SinglePixel_SPI5(cx, cy, color);
            }
        }

        uint16_t spark = (step % 2 == 0) ? 0xFFE0 : 0x07FF;
        LCD_FillRect_SPI5(rep_x - 3, rep_y + 6, 4, 4, spark);
        Draw_SinglePixel_SPI5(rep_x - 5, rep_y + 4 + (step % 4), 0xFFFF);
        osDelay(100);
    }

    LCD_FillRect_SPI5(ship_x - 16, ship_y - 14, 72, 62, SPACE_BG);
    Space_DrawShipUp(ship_idx, ship_x, ship_y, 26, 30, 0);
}

static void Space_DrawCloudSprite(const uint16_t *data, uint16_t orig_w, uint16_t orig_h,
                                  int16_t x, int16_t y, uint16_t draw_w, uint16_t draw_h) {
    for (uint16_t row = 0; row < draw_h; row++) {
        int16_t cur_y = y + (int16_t)row;
        if (cur_y < SPACE_TOP_Y || cur_y >= SPACE_BOT_Y) continue;

        uint16_t src_row = (row * orig_h) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            int16_t cur_x = x + (int16_t)col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t src_col = (col * orig_w) / draw_w;
            uint16_t raw = data[src_row * orig_w + src_col];

            if (raw == 0xFFFF || raw == 0xDFFF || raw == 0xBFF7 || raw == 0x7EEF || raw == 0x5EE7) {
                continue;
            }

            uint16_t px = (uint16_t)((raw >> 8) | (raw << 8));
            Draw_SinglePixel_SPI5(cur_x, cur_y, px);
        }
    }
}

static void Space_DrawStarSprite(int16_t x, int16_t y) {
    for (uint16_t row = 0; row < STAR_H; row++) {
        int16_t cur_y = y + (int16_t)row;
        if (cur_y < SPACE_TOP_Y || cur_y >= SPACE_BOT_Y) continue;

        for (uint16_t col = 0; col < STAR_W; col++) {
            int16_t cur_x = x + (int16_t)col;
            if (cur_x < 0 || cur_x >= SCREEN_W) continue;

            uint16_t raw = image_data_star[row * STAR_W + col];
            if (raw == 0xFFFF || raw == 0xFFEF || raw == 0xBFFF || raw == 0xFDFF || raw == 0xFAFF) {
                continue;
            }
            uint16_t px = (uint16_t)((raw >> 8) | (raw << 8));
            Draw_SinglePixel_SPI5(cur_x, cur_y, px);
        }
    }
}

static void Space_DrawGradientStars(int16_t max_y) {
    if (max_y <= SPACE_TOP_Y + 8) return;
    int16_t span_y = max_y - SPACE_TOP_Y;

    for (int16_t y = SPACE_TOP_Y + 2; y < max_y - STAR_H; y += 8) {
        int16_t rel = ((y - SPACE_TOP_Y) * 100) / span_y;
        uint8_t stars_in_row = (uint8_t)(1 + ((100 - rel) * 10) / 100);

        for (uint8_t s = 0; s < stars_in_row; s++) {
            int16_t sx = (int16_t)(2 + (rand() % (SCREEN_W - STAR_W - 4)));
            int16_t sy = (int16_t)(y + (rand() % 6) - 2);
            if (sy >= SPACE_TOP_Y && sy + STAR_H < max_y) {
                Space_DrawStarSprite(sx, sy);
            }
        }
    }
}

static void Space_UpdateThreeMeteors(uint8_t t, int16_t max_y) {
	static const int16_t base_x[3] = { 78,  185, 295 };
	static const int16_t base_y[3] = { 14,  28,  10  };
	static const uint8_t phase[3]  = { 0,   14,  26  };


    for (uint8_t m = 0; m < 3; m++) {
        uint8_t local_t = (uint8_t)((t + phase[m]) % 32);

        if (local_t > 0 && local_t <= 14) {
            uint8_t prev = local_t - 1;
            int16_t px = base_x[m] - (int16_t)(prev * 4);
            int16_t py = base_y[m] + (int16_t)(prev * 3);
            for (uint8_t tail = 0; tail < 6; tail++) {
                int16_t tx = px + tail;
                int16_t ty = py - tail;
                if (tx >= 0 && tx < SCREEN_W && ty >= SPACE_TOP_Y && ty < max_y) {
                    Draw_SinglePixel_SPI5(tx, ty, SPACE_BG);
                }
            }
        }

        if (local_t < 14) {
            int16_t mx = base_x[m] - (int16_t)(local_t * 4);
            int16_t my = base_y[m] + (int16_t)(local_t * 3);
            if (my + 2 < max_y) {
                for (uint8_t tail = 0; tail < 6; tail++) {
                    int16_t tx = mx + tail;
                    int16_t ty = my - tail;
                    if (tx >= 0 && tx < SCREEN_W && ty >= SPACE_TOP_Y && ty < max_y) {
                        uint16_t col = (tail == 0) ? 0xFFFF : ((tail < 3) ? 0xFFE0 : 0x07FF);
                        Draw_SinglePixel_SPI5(tx, ty, col);
                    }
                }
            }
        }
    }
}

static void Space_RunSector1_Start(uint8_t ship_idx, int16_t *ship_x, int16_t ship_y, uint16_t *score) {
    LCD_FillRect_SPI5(0, SPACE_TOP_Y, SCREEN_W, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);

    int16_t cloud_y = SPACE_BOT_Y - 58;
    int16_t fog_y   = SPACE_BOT_Y - 34;

    Space_DrawGradientStars(cloud_y - 2);

    for (uint8_t t = 0; t < 45; t++) {
        Space_EraseShipArea(*ship_x, ship_y, 26, 30);
        if (cloud_y < SPACE_BOT_Y) {
            LCD_FillRect_SPI5(0, cloud_y, SCREEN_W, SPACE_BOT_Y - cloud_y, SPACE_BG);
        }

        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET && *ship_x > 8) {
            *ship_x -= 6;
        }
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET && *ship_x < SCREEN_W - 34) {
            *ship_x += 6;
        }

        if (t < 26) {
            cloud_y += 2;
            fog_y   += 3;

            for (uint8_t c = 0; c < 6; c++) {
                int16_t cx = (int16_t)(c * 54 + 4);
                int16_t cy = cloud_y + ((c % 2 == 0) ? 0 : 8);
                Space_DrawCloudSprite(image_data_oblako1, OBLAKO1_W, OBLAKO1_H, cx, cy, 44, 23);
            }

            for (uint8_t f = 0; f < 7; f++) {
                int16_t fx = (int16_t)(f * 46 - 4);
                Space_DrawCloudSprite(image_data_tuman1, TUMAN1_W, TUMAN1_H, fx, fog_y, 48, 30);
            }
        } else if (t == 26) {
            LCD_FillRect_SPI5(0, SPACE_TOP_Y, SCREEN_W, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);
            Space_DrawGradientStars(SPACE_BOT_Y - 6);
        }

        int16_t sky_limit = (t < 26) ? (cloud_y - 2) : (SPACE_BOT_Y - 6);
        Space_UpdateThreeMeteors(t, sky_limit);

        if (t < 20) {
            DrawString_BigSPI(116, 118, "START", 0xFFE0, SPACE_BG);
        } else if (t == 20) {
            LCD_FillRect_SPI5(116, 118, 95, 20, SPACE_BG);
        }

        Space_DrawShipUp(ship_idx, *ship_x, ship_y, 26, 30, t);
        (*score) += 2;
        osDelay(75);
    }
}

static void Space_DrawSmallAlien(uint8_t idx, int16_t x, int16_t y, uint16_t dw, uint16_t dh) {
    const uint16_t *ptr = image_data_alien1;
    uint16_t ow = ALIEN1_W, oh = ALIEN1_H;

    switch (idx & 3U) {
        case 0: ptr = image_data_alien1; ow = ALIEN1_W; oh = ALIEN1_H; break;
        case 1: ptr = image_data_alien2; ow = ALIEN2_W; oh = ALIEN2_H; break;
        case 2: ptr = image_data_alien3; ow = ALIEN3_W; oh = ALIEN3_H; break;
        case 3: ptr = image_data_alien4; ow = ALIEN4_W; oh = ALIEN4_H; break;
    }
    Space_DrawSprite16(ptr, ow, oh, x, y, dw, dh, 1);
}

static void Space_RunCombatSector(uint8_t sector_num, uint8_t ship_idx, int16_t *ship_x, int16_t ship_y,
                                  uint8_t *ally1_alive, uint8_t *ally2_alive, uint16_t *score) {
    LCD_FillRect_SPI5(0, SPACE_TOP_Y, SCREEN_W, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);

    *ally1_alive = (g_level_cfg.space_ally_count >= 1) ? 1 : 0;
    *ally2_alive = (g_level_cfg.space_ally_count >= 2) ? 1 : 0;

    uint8_t ally1_ship = (ship_idx + 1) % 7;
    uint8_t ally2_ship = (ship_idx + 2) % 7;
    int16_t a1_x = 135, a1_y = SPACE_BOT_Y - 26;
    int16_t a2_x = 245, a2_y = SPACE_BOT_Y + 20;

    #define MAX_P_ROK 10
    int16_t prok_x[MAX_P_ROK];
    int16_t prok_y[MAX_P_ROK];
    for (uint8_t k = 0; k < MAX_P_ROK; k++) prok_y[k] = -20;

    int8_t base_spd = (g_level_cfg.space_enemy_speed > 0) ? (int8_t)g_level_cfg.space_enemy_speed : 4;

    uint8_t enemy_cnt = (sector_num == 5) ? 1 : 2;
    int16_t ex[2]      = { 190, 265 };
    int16_t ey[2]      = { 34,  62 };
    int8_t  evx[2]     = { base_spd, (int8_t)(-base_spd) };
    uint8_t e_alive[2] = { 1, (sector_num == 5) ? 0 : 1 };
    uint8_t small_wave_active = 0;
    int16_t sx[4]      = { SCREEN_W + 10, SCREEN_W + 52, SCREEN_W + 94, SCREEN_W + 136 };
    int16_t sy[4]      = { 24,            48,            72,            96 };
    uint8_t s_alive[4] = { 0,             0,             0,             0 };

    #define MAX_E_SHOT 12
    int16_t eshot_x[MAX_E_SHOT];
    int16_t eshot_y[MAX_E_SHOT];
    uint8_t eshot_is_rocket[MAX_E_SHOT];
    for (uint8_t k = 0; k < MAX_E_SHOT; k++) eshot_y[k] = -20;

    uint16_t ticks_total = 210;
    for (uint16_t t = 0; t < ticks_total; t++) {
        Space_EraseShipArea(*ship_x, ship_y, 26, 30);
        if (*ally1_alive) Space_EraseShipArea(a1_x, a1_y, 22, 26);
        if (*ally2_alive) Space_EraseShipArea(a2_x, a2_y, 22, 26);

        for (uint8_t e = 0; e < enemy_cnt; e++) {
            if (e_alive[e]) LCD_FillRect_SPI5(ex[e] - 2, ey[e] - 2, 28, 28, SPACE_BG);
        }

        for (uint8_t s = 0; s < 4; s++) {
            if (s_alive[s] && sx[s] < SCREEN_W && sx[s] + 24 > 0) {
                int16_t clr_x = (sx[s] < 0) ? 0 : sx[s];
                int16_t clr_w = (sx[s] + 24 > SCREEN_W) ? (SCREEN_W - clr_x) : 24;
                if (clr_w > 0) LCD_FillRect_SPI5(clr_x, sy[s], clr_w, 16, SPACE_BG);
            }
        }

        for (uint8_t k = 0; k < MAX_P_ROK; k++) {
            if (prok_y[k] > 0) LCD_FillRect_SPI5(prok_x[k], prok_y[k], 2, 8, SPACE_BG);
        }
        for (uint8_t k = 0; k < MAX_E_SHOT; k++) {
            if (eshot_y[k] > 0) LCD_FillRect_SPI5(eshot_x[k] - 1, eshot_y[k], 4, 10, SPACE_BG);
        }

        if (t % 4 == 0) Space_DrawTopStars30(SPACE_BOT_Y - 6, 0);
        if (sector_num == 2) {
            Space_DrawSprite8Pair(image_data_upiter, UPITER_W, UPITER_H, 8, SPACE_TOP_Y + 4, 68, 64, 0);
        } else if (sector_num == 3) {
            Space_DrawSprite8Pair(image_data_saturn, SATURN_W, SATURN_H, 6, SPACE_TOP_Y + 8, 78, 48, 0);
        } else {
            Space_DrawSprite16(image_data_spiral_galactik1, SPIRAL_GALAKTIK_W, SPIRAL_GALAKTIK_H,
                               4, SPACE_TOP_Y + 2, 96, 94, 1);
        }

        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET && *ship_x > 8) *ship_x -= 6;
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET && *ship_x < SCREEN_W - 34) *ship_x += 6;

        if (t % 12 == 0) {
            for (uint8_t k = 0; k < MAX_P_ROK; k++) {
                if (prok_y[k] < 0) {
                    prok_x[k] = *ship_x + 12;
                    prok_y[k] = ship_y - 8;
                    SoundFX_Play(SFX_SPACE_LASER);
                    break;
                }
            }
        }

        if (*ally1_alive) {
            a1_y -= 4;
            if (a1_y < SPACE_TOP_Y - 36) { a1_y = SPACE_BOT_Y + 10; a1_x = 115 + (rand() % 60); }
            if (t % 26 == 10 && a1_y > SPACE_TOP_Y + 30 && a1_y < SPACE_BOT_Y - 10) {
                for (uint8_t k = 0; k < MAX_P_ROK; k++) {
                    if (prok_y[k] < 0) { prok_x[k] = a1_x + 10; prok_y[k] = a1_y - 8; break; }
                }
            }
        }
        if (*ally2_alive) {
            a2_y -= 5;
            if (a2_y < SPACE_TOP_Y - 36) { a2_y = SPACE_BOT_Y + 25; a2_x = 200 + (rand() % 80); }
            if (t % 26 == 22 && a2_y > SPACE_TOP_Y + 30 && a2_y < SPACE_BOT_Y - 10) {
                for (uint8_t k = 0; k < MAX_P_ROK; k++) {
                    if (prok_y[k] < 0) { prok_x[k] = a2_x + 10; prok_y[k] = a2_y - 8; break; }
                }
            }
        }

        uint8_t big_alive = 0;
        for (uint8_t e = 0; e < enemy_cnt; e++) {
            if (e_alive[e]) big_alive++;
        }
        if (big_alive == 0 && !small_wave_active) {
            small_wave_active = 1;
            for (uint8_t s = 0; s < 4; s++) {
                sx[s] = (int16_t)(SCREEN_W + 6 + s * 46);
                sy[s] = (int16_t)(22 + s * 22);
                s_alive[s] = 1;
            }
        }

        for (uint8_t e = 0; e < enemy_cnt; e++) {
            if (!e_alive[e]) continue;
            ex[e] += evx[e];
            int8_t cur_spd = (int8_t)(base_spd - 1 + (rand() % 3));
            if (cur_spd < 2) cur_spd = 2;

            if (ex[e] <= 112) { ex[e] = 112; evx[e] = cur_spd; }
            else if (ex[e] >= SCREEN_W - 28) { ex[e] = SCREEN_W - 28; evx[e] = (int8_t)(-cur_spd); }
            else if ((rand() % 18) == 0) evx[e] = (int8_t)(-evx[e]);

            if (t % 15 == (e * 7)) {
                for (uint8_t k = 0; k < MAX_E_SHOT; k++) {
                    if (eshot_y[k] < 0) { eshot_x[k] = ex[e] + 11; eshot_y[k] = ey[e] + 24; eshot_is_rocket[k] = 0; break; }
                }
            }
        }

        if (small_wave_active) {
            int16_t s_spd = (base_spd > 2) ? (base_spd - 1) : 2;
            for (uint8_t s = 0; s < 4; s++) {
                if (!s_alive[s]) continue;
                sx[s] -= s_spd;
                if (sx[s] <= -24) {
                    sx[s] = SCREEN_W + 16;
                    sy[s] = (int16_t)(20 + (rand() % 78));
                }
                if (sx[s] > 10 && sx[s] < SCREEN_W - 20 && (t % 20 == (s * 5))) {
                    for (uint8_t k = 0; k < MAX_E_SHOT; k++) {
                        if (eshot_y[k] < 0) {
                            eshot_x[k] = sx[s] + 11;
                            eshot_y[k] = sy[s] + 16;
                            eshot_is_rocket[k] = (s % 2);
                            break;
                        }
                    }
                }
            }
        }

        for (uint8_t k = 0; k < MAX_P_ROK; k++) {
            if (prok_y[k] > 0) {
                prok_y[k] -= 9;
                if (prok_y[k] <= SPACE_TOP_Y) { prok_y[k] = -20; continue; }

                for (uint8_t e = 0; e < enemy_cnt; e++) {
                    if (e_alive[e] && prok_x[k] >= ex[e] - 2 && prok_x[k] <= ex[e] + 24 &&
                        prok_y[k] >= ey[e] && prok_y[k] <= ey[e] + 24) {
                        e_alive[e] = 0;
                        prok_y[k] = -20;
                        SoundFX_Play(SFX_CRASH_BOOM);
                        LCD_FillRect_SPI5(ex[e] - 2, ey[e] - 2, 28, 28, SPACE_BG);
                        (*score) += 150;
                        break;
                    }
                }

                if (prok_y[k] > 0 && small_wave_active) {
                    for (uint8_t s = 0; s < 4; s++) {
                        if (s_alive[s] && prok_x[k] >= sx[s] - 2 && prok_x[k] <= sx[s] + 24 &&
                            prok_y[k] >= sy[s] && prok_y[k] <= sy[s] + 16) {
                            s_alive[s] = 0;
                            prok_y[k] = -20;
                            SoundFX_Play(SFX_CRASH_BOOM);
                            if (sx[s] >= 0 && sx[s] < SCREEN_W) {
                                int16_t cw = (sx[s] + 24 > SCREEN_W) ? (SCREEN_W - sx[s]) : 24;
                                LCD_FillRect_SPI5(sx[s], sy[s], cw, 16, SPACE_BG);
                            }
                            (*score) += 100;
                            break;
                        }
                    }
                }

                if (prok_y[k] > 0) LCD_FillRect_SPI5(prok_x[k], prok_y[k], 2, 8, 0xF800);
            }
        }

        for (uint8_t k = 0; k < MAX_E_SHOT; k++) {
            if (eshot_y[k] > 0) {
                eshot_y[k] += eshot_is_rocket[k] ? 8 : 6;
                if (eshot_y[k] >= SPACE_BOT_Y - 10) { eshot_y[k] = -20; continue; }
                if (*ally1_alive && eshot_x[k] >= a1_x && eshot_x[k] <= a1_x + 22 &&
                    eshot_y[k] >= a1_y && eshot_y[k] <= a1_y + 26) {
                    *ally1_alive = 0; eshot_y[k] = -20;
                    Space_EraseShipArea(a1_x, a1_y, 22, 26); continue;
                }
                if (*ally2_alive && eshot_x[k] >= a2_x && eshot_x[k] <= a2_x + 22 &&
                    eshot_y[k] >= a2_y && eshot_y[k] <= a2_y + 26) {
                    *ally2_alive = 0; eshot_y[k] = -20;
                    Space_EraseShipArea(a2_x, a2_y, 22, 26); continue;
                }
                if (eshot_x[k] >= *ship_x + 2 && eshot_x[k] <= *ship_x + 24 &&
                    eshot_y[k] >= ship_y + 2 && eshot_y[k] <= ship_y + 28) {
                    eshot_y[k] = -20;
                    Space_HandlePlayerExplosionAndRepair(ship_idx, *ship_x, ship_y);
                    continue;
                }
                if (eshot_is_rocket[k]) {
                    LCD_FillRect_SPI5(eshot_x[k] - 1, eshot_y[k], 4, 7, 0xFD20);
                    LCD_FillRect_SPI5(eshot_x[k], eshot_y[k] + 7, 2, 3, 0xF800);
                } else {
                    LCD_FillRect_SPI5(eshot_x[k], eshot_y[k], 2, 8, 0x07FF);
                }
            }
        }

        if (*ally1_alive && a1_y >= SPACE_TOP_Y - 26 && a1_y < SPACE_BOT_Y)
            Space_DrawShipUp(ally1_ship, a1_x, a1_y, 22, 26, t);
        if (*ally2_alive && a2_y >= SPACE_TOP_Y - 26 && a2_y < SPACE_BOT_Y)
            Space_DrawShipUp(ally2_ship, a2_x, a2_y, 22, 26, t);
        Space_DrawShipUp(ship_idx, *ship_x, ship_y, 26, 30, t);

        for (uint8_t e = 0; e < enemy_cnt; e++) {
            if (!e_alive[e]) continue;
            if (e == 0) Space_DrawSprite8Pair(image_data_ufo_rival, UFO_RIVAL_W, UFO_RIVAL_H, ex[e], ey[e], 24, 24, 0);
            else        Space_DrawSprite8Pair(image_data_ufo_rival1, UFO_RIVAL1_W, UFO_RIVAL1_H, ex[e], ey[e], 24, 16, 0);
        }

        if (small_wave_active) {
            for (uint8_t s = 0; s < 4; s++) {
                if (s_alive[s]) {
                    Space_DrawSmallAlien(s, sx[s], sy[s], 24, 16);
                }
            }
        }

        (*score) += 2;
        osDelay(70);
    }
}

static void Space_RunSector4_BlackHole(uint8_t ship_idx, int16_t *ship_x, int16_t ship_y) {
    LCD_FillRect_SPI5(0, SPACE_TOP_Y, SCREEN_W, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);

    int16_t bh_cx = SCREEN_W / 2;
    int16_t bh_cy = (SPACE_TOP_Y + SPACE_BOT_Y) / 2;

    uint8_t ally1 = (ship_idx + 1) % 7;
    uint8_t ally2 = (ship_idx + 2) % 7;

    int16_t obj_x[8] = { 30,  280, 45,  270, 90,  230, 110, 210 };
    int16_t obj_y[8] = { 190, 185, 42,  45,  160, 155, 65,  70  };

    for (uint8_t step = 0; step < 34; step++) {
        LCD_FillRect_SPI5(10, SPACE_TOP_Y, SCREEN_W - 20, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);
        Space_DrawTopStars30(SPACE_BOT_Y - 6, 0);

        uint16_t bhw = (step % 2 == 0) ? 64 : 60;
        uint16_t bhh = (bhw * 37) / 58;
        Space_DrawSprite8Pair(image_data_black_hole, BLACK_HOLE_W, BLACK_HOLE_H,
                              bh_cx - (int16_t)(bhw / 2), bh_cy - (int16_t)(bhh / 2), bhw, bhh, 1);

        for (uint8_t k = 0; k < 8; k++) {
            uint8_t delay_start = k * 2;
            if (step >= delay_start) {
                uint8_t age = step - delay_start;
                if (age < 16) {
                    int16_t cx = obj_x[k] + ((bh_cx - obj_x[k]) * age) / 15;
                    int16_t cy = obj_y[k] + ((bh_cy - obj_y[k]) * age) / 15;
                    uint16_t sz = (age < 12) ? (uint16_t)(22 - (age * 20) / 12) : 2;

                    if (k == 0)      Space_DrawShipUp(ally1, cx - sz / 2, cy - sz / 2, sz, sz, step);
                    else if (k == 1) Space_DrawShipUp(ally2, cx - sz / 2, cy - sz / 2, sz, sz, step);
                    else if (k == 2) Space_DrawSprite8Pair(image_data_ufo_rival, UFO_RIVAL_W, UFO_RIVAL_H, cx - sz / 2, cy - sz / 2, sz, sz, 0);
                    else if (k == 3) Space_DrawSprite8Pair(image_data_ufo_rival1, UFO_RIVAL1_W, UFO_RIVAL1_H, cx - sz / 2, cy - sz / 2, sz, (sz * 2) / 3, 0);
                    else {
                        uint16_t sc = (k < 6) ? 0xF800 : 0x07FF;
                        LCD_FillRect_SPI5(cx, cy, (age < 10) ? 3 : 1, (age < 10) ? 5 : 1, sc);
                    }
                }
            }
        }

        int16_t px, py;
        uint16_t pw, ph;
        if (step < 18) {
            px = *ship_x + (((bh_cx - 12) - *ship_x) * step) / 18;
            py = ship_y + (((bh_cy - 12) - ship_y) * step) / 18;
            pw = (uint16_t)(26 - step);
            ph = (uint16_t)(30 - step);
        } else {
            uint8_t esc = step - 18;
            px = (bh_cx - 12) + (((*ship_x) - (bh_cx - 12)) * esc) / 15;
            py = (bh_cy - 12) + ((ship_y - (bh_cy - 12)) * esc) / 15;
            pw = (uint16_t)(8 + esc);
            ph = (uint16_t)(12 + esc);
        }
        Space_DrawShipUp(ship_idx, px, py, pw, ph, step);
        osDelay(80);
    }
}

static void Space_DrawLavra240x80(int16_t dst_x, int16_t dst_y) {
    const uint16_t draw_w = 240;
    const uint16_t draw_h = 80;

    LCD_FillRect_SPI5(dst_x - 3, dst_y - 3, draw_w + 6, 2, 0x041F);
    LCD_FillRect_SPI5(dst_x - 3, dst_y + draw_h + 1, draw_w + 6, 2, 0xFFE0);

    Space_DrawSprite8Pair(image_data_lavra1, LAVRA1_W, LAVRA1_H, dst_x, dst_y, draw_w, draw_h, 0);
}

static void Space_ShowFinalCreditsScreen(void) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0008);

    LCD_FillRect_SPI5(0, 0, SCREEN_W, 4, 0x041F);
    LCD_FillRect_SPI5(0, 4, SCREEN_W, 4, 0xFFE0);

    DrawString_BigSPI(62,  16, "RASING GAME V1.1", 0xFFE0, 0x0008);
    LCD_FillRect_SPI5(28, 42, SCREEN_W - 56, 2, 0x041F);

    DrawString_BigSPI(94,  52,  "AVKROBOTICS",  0x07E0, 0x0008);
    DrawString_BigSPI(88,  78,  "UKRAINE 2026", 0xFFE0, 0x0008);
    DrawString_BigSPI(136, 104, "KYIV",         0xFFFF, 0x0008);

    Space_DrawLavra240x80((SCREEN_W - 240) / 2, 138);

    osDelay(5000);
    NVIC_SystemReset();
}

static void Space_RunSector7_Finish(uint8_t ship_idx, int16_t ship_x, int16_t ship_y) {
    LCD_FillRect_SPI5(0, SPACE_TOP_Y, SCREEN_W, SPACE_BOT_Y - SPACE_TOP_Y, SPACE_BG);

    for (uint8_t s = 0; s < 100; s++) {
        int16_t sx = (int16_t)(4 + (rand() % (SCREEN_W - 8)));
        int16_t sy = (int16_t)(SPACE_TOP_Y + 4 + (rand() % (SPACE_BOT_Y - SPACE_TOP_Y - 10)));
        if (sx >= 168 && sx <= 278 && sy >= 50 && sy <= 82) continue;

        LCD_FillRect_SPI5(sx + 1, sy,     1, 4, 0xFFFF);
        LCD_FillRect_SPI5(sx,     sy + 1, 3, 1, 0xFFFF);
    }

    Space_DrawSprite8Pair(image_data_eart, EART_W, EART_H, 12, SPACE_TOP_Y + 6, 68, 70, 0);
    DrawString_BigSPI(175, 58, "FINISH", 0xFFE0, SPACE_BG);

    int16_t cur_y = ship_y;
    for (uint8_t f = 0; f < 36; f++) {
        Space_EraseShipArea(ship_x, cur_y, 26, 30);
        if (cur_y > SPACE_TOP_Y + 55) cur_y -= 3;
        Space_DrawShipUp(ship_idx, ship_x, cur_y, 26, 30, f);

        int16_t sx = (int16_t)(88 + (rand() % (SCREEN_W - 96)));
        int16_t sy = (int16_t)(SPACE_TOP_Y + 6 + (rand() % (SPACE_BOT_Y - SPACE_TOP_Y - 14)));
        if (!(sx >= 168 && sx <= 278 && sy >= 50 && sy <= 82)) {
            LCD_FillRect_SPI5(sx + 1, sy,     1, 4, 0xFFFF);
            LCD_FillRect_SPI5(sx,     sy + 1, 3, 1, 0xFFFF);
        }

        osDelay(75);
    }
}

void SpaceGame_Run(uint8_t champion_idx, uint8_t ship_idx) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, SPACE_BG);
    LCD_FillRect_SPI5(0, SPACE_BOT_Y, SCREEN_W, SCREEN_H - SPACE_BOT_Y, 0x001F);

    uint8_t p_idx = racers[champion_idx].player_idx;
    if (p_idx >= 7) p_idx = 0;

    char bot_buf[48];
    snprintf(bot_buf, sizeof(bot_buf), "PILOT: %s | PA1/PA2: MOVE", player_names[p_idx]);
    DrawString_Small8x12(8, SPACE_BOT_Y + 5, bot_buf, 0xFFFF, 0x001F);

    int16_t ship_x = PLAYER_START_X;
    int16_t ship_y = PLAYER_START_Y;
    uint8_t ally1_alive = 1;
    uint8_t ally2_alive = 1;
    uint16_t score = 0;

    Space_RunSector1_Start(ship_idx, &ship_x, ship_y, &score);
    Space_RunCombatSector(2, ship_idx, &ship_x, ship_y, &ally1_alive, &ally2_alive, &score);
    Space_RunCombatSector(3, ship_idx, &ship_x, ship_y, &ally1_alive, &ally2_alive, &score);
    Space_RunSector4_BlackHole(ship_idx, &ship_x, ship_y);
    Space_RunCombatSector(5, ship_idx, &ship_x, ship_y, &ally1_alive, &ally2_alive, &score);
    Space_RunCombatSector(6, ship_idx, &ship_x, ship_y, &ally1_alive, &ally2_alive, &score);
    Space_RunSector7_Finish(ship_idx, ship_x, ship_y);

    SoundFX_Play(SFX_WIN_FANFARE);
    LCD_FillRect_SPI5(30, 88, 260, 56, 0x001F);
    LCD_FillRect_SPI5(32, 90, 256, 52, SPACE_BG);
    DrawString_BigSPI(48, 98, "MISSION COMPLETE!", 0x07E0, SPACE_BG);
    DrawString_Small8x12(68, 122, "EARTH REACHED SAFELY!", 0xFFE0, SPACE_BG);
    osDelay(5000);

    Space_ShowFinalCreditsScreen();
}
