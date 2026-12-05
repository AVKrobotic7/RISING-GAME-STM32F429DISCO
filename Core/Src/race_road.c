/*
 * race_road.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */
#include <stdlib.h>
#include "race_road.h"
#include "grass_sprite.h"
#include "tree_sprite.h"
#include "sd_menu.h"

extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);

int8_t road_curve_shift = 0;




/* Возвращает цвет обочины для текущего сектора из загруженного файла SD-карты (или Default) */
uint16_t Road_GetSectorBgColor(void) {
    uint16_t col = g_level_cfg.sector1_color;
    if (racers[active_racer_idx].distance >= 3000)      col = g_level_cfg.sector4_color;
    else if (racers[active_racer_idx].distance >= 2000) col = g_level_cfg.sector3_color;
    else if (racers[active_racer_idx].distance >= 1000) col = g_level_cfg.sector2_color;

    return (col != 0) ? col : COLOR_BG_OUTSIDE;
}






/* ========================================================================= */
/* 1. ДВЕ ЖЁЛТЫЕ ПУНКТИРНЫЕ ЛИНИИ (БЕЗ МИГАНИЯ И ЗАТИРАНИЯ МАШИН)            */
/* ========================================================================= */
void Road_DrawDottedLines(int16_t offset) {
    const int16_t base_line1_y = 11;
    const int16_t base_line2_y = 23;
    static int8_t prev_curve_shift = 0;

    /* Зачищаем старый угол изгиба ТОЛЬКО в момент изменения самого угла (макс. 4 раза за поворот!), а не каждый кадр! */
    if (road_curve_shift != prev_curve_shift) {
        Draw_GameRect(0, 8, LOGICAL_W, 7, COLOR_ROAD);
        Draw_GameRect(0, 20, LOGICAL_W, 7, COLOR_ROAD);
        prev_curve_shift = road_curve_shift;
    }

    const int16_t period = 12;
    const int16_t dash_w = 2;

    for (int16_t u = 0; u < LOGICAL_W; u += period) {
        int16_t pos = (u + (LOGICAL_W - (offset % period))) % LOGICAL_W;
        int16_t gap = (pos + dash_w) % LOGICAL_W;

        int16_t bend = (road_curve_shift * pos) / LOGICAL_W;
        int16_t l1_y = base_line1_y + bend;
        int16_t l2_y = base_line2_y + bend;

        if (l1_y >= 2 && l1_y < LOGICAL_H - 2) {
            Draw_GameRect(pos, l1_y, dash_w, 1, COLOR_LINE);
            Draw_GameRect(gap, l1_y, dash_w, 1, COLOR_ROAD);
        }
        if (l2_y >= 2 && l2_y < LOGICAL_H - 2) {
            Draw_GameRect(pos, l2_y, dash_w, 1, COLOR_LINE);
            Draw_GameRect(gap, l2_y, dash_w, 1, COLOR_ROAD);
        }
    }
}

/* ========================================================================= */
/* 2. БЫСТРЫЕ КУСТЫ С ОБЕИХ СТОРОН (БЕЗ МЕРЦАНИЯ, ПРОПУСК ПУСТЫХ СТРОК)       */
/* ========================================================================= */
/* Стайка из 8 птичек-крестиков 3x3 в самом верху экрана (Y = 4..24) */
/* Стайка из 8 ярко-белых птичек-крестиков 3x3 в самом верху экрана (Y = 2..10) */
static void Road_UpdateTopBirds(uint16_t bg_col) {
    static int16_t bx0 = 25,  by0 = 4;
    static int16_t bx1 = 68,  by1 = 8;
    static int16_t bx2 = 112, by2 = 3;
    static int16_t bx3 = 155, by3 = 9;
    static int16_t bx4 = 198, by4 = 5;
    static int16_t bx5 = 240, by5 = 8;
    static int16_t bx6 = 275, by6 = 3;
    static int16_t bx7 = 305, by7 = 7;
    static uint8_t div = 0;

    if (++div < 3) return;
    div = 0;

    uint16_t bird_col = 0xFFFF; /* Ярко-белый цвет птичек */

    for (uint8_t i = 0; i < 8; i++) {
        int16_t *px = (i == 0) ? &bx0 : (i == 1) ? &bx1 : (i == 2) ? &bx2 : (i == 3) ? &bx3 :
                      (i == 4) ? &bx4 : (i == 5) ? &bx5 : (i == 6) ? &bx6 : &bx7;
        int16_t *py = (i == 0) ? &by0 : (i == 1) ? &by1 : (i == 2) ? &by2 : (i == 3) ? &by3 :
                      (i == 4) ? &by4 : (i == 5) ? &by5 : (i == 6) ? &by6 : &by7;

        int16_t cx = *px;
        int16_t cy = *py;

        /* Стираем старую птичку 3x3 цветом фона сектора */
        LCD_FillRect_SPI5(cx - 1, cy - 1, 3, 3, bg_col);

        /* Сдвигаем влево с лёгким покачиванием по высоте в верхнем коридоре Y = 2..10 */
        cx -= (int16_t)(2 + (i % 2));
        if (cx < 4) {
            cx = SCREEN_W - 6;
            cy = (int16_t)(2 + (rand() % 8));
        } else if ((rand() % 6) == 0) {
            cy += (int16_t)((rand() % 3) - 1);
            if (cy < 2)  cy = 2;
            if (cy > 10) cy = 10;
        }

        *px = cx;
        *py = cy;

        /* Рисуем ярко-белую птичку-крестик 3x3 */
        Draw_SinglePixel_SPI5(cx,     cy,     bird_col);
        Draw_SinglePixel_SPI5(cx - 1, cy - 1, bird_col);
        Draw_SinglePixel_SPI5(cx + 1, cy - 1, bird_col);
        Draw_SinglePixel_SPI5(cx - 1, cy + 1, bird_col);
        Draw_SinglePixel_SPI5(cx + 1, cy + 1, bird_col);
    }
}

void Road_DrawBottomGrass(uint16_t scroll_x) {
    static int8_t last_top_shift = 99;
    static int8_t last_bot_shift = 99;
    static uint16_t last_bg_col  = 0xFFFF;
    static uint8_t last_racer    = 99;

    uint16_t bg_col = Road_GetSectorBgColor();
    if (bg_col != last_bg_col || active_racer_idx != last_racer) {
        /* Заливаем ВЕСЬ верх экрана (Y=0..GAME_OFFSET_Y) и нижнюю обочину до таймера (Y=208..216) */
        LCD_FillRect_SPI5(0, 0, SCREEN_W, GAME_OFFSET_Y, bg_col);
        const uint16_t full_bot_y = GAME_OFFSET_Y + (LOGICAL_H * SCALE_Y);
        if (216 > full_bot_y) {
            LCD_FillRect_SPI5(0, full_bot_y, SCREEN_W, 216 - full_bot_y, bg_col);
        }

        last_top_shift = 99;
        last_bot_shift = 99;
        last_bg_col = bg_col;
        last_racer = active_racer_idx;
    }

    /* В самом верху экрана летают птички-крестики 3x3 */
    Road_UpdateTopBirds(bg_col);

    /* 1. ВЕРХНИЕ КУСТЫ (Y = 44..67) */
    const uint16_t top_max_h = 34;
    const uint16_t top_start_y = GAME_OFFSET_Y - top_max_h;

    if (road_curve_shift != last_top_shift) {
        LCD_FillRect_SPI5(0, top_start_y, SCREEN_W, top_max_h, bg_col);
        last_top_shift = road_curve_shift;
    }

    uint16_t active_top_h = (road_curve_shift > 0) ? (22 + road_curve_shift * 3) : 22;
    if (active_top_h > top_max_h) active_top_h = top_max_h;
    uint16_t draw_top_y = GAME_OFFSET_Y - active_top_h;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData((SCREEN_W - 1) >> 8); ILI9341_WriteData((SCREEN_W - 1) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(draw_top_y >> 8);          ILI9341_WriteData(draw_top_y & 0xFF);
    ILI9341_WriteData((GAME_OFFSET_Y - 1) >> 8); ILI9341_WriteData((GAME_OFFSET_Y - 1) & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t r = 0; r < active_top_h; r++) {
        for (uint16_t col = 0; col < SCREEN_W; col++) {
            int16_t bend_px = ((int16_t)road_curve_shift * 3 * (int16_t)col) / SCREEN_W;
            int16_t cur_top_h = 22 + bend_px;
            if (cur_top_h < 8)  cur_top_h = 8;
            if (cur_top_h > (int16_t)active_top_h) cur_top_h = active_top_h;

            uint16_t px = bg_col;
            if (r >= (active_top_h - cur_top_h)) {
                uint16_t local_r = r - (active_top_h - cur_top_h);
                uint16_t src_row = (local_r * GRASS_ORIG_HEIGHT) / cur_top_h;
                if (src_row >= GRASS_ORIG_HEIGHT) src_row = GRASS_ORIG_HEIGHT - 1;

                uint16_t src_col = ((col / 2) + scroll_x) % GRASS_ORIG_WIDTH;
                uint16_t raw = image_data_trava2[src_row * GRASS_ORIG_WIDTH + src_col];
                if (!(raw == 0xFFFF || raw == 0xDFFF || raw == 0xDEFF || raw == 0xFEFF || raw == 0xDEF7)) {
                    px = raw;
                }
            }
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();

    /* 2. НИЖНИЕ КУСТЫ (Y = 208..215 — строго над строкой таймера Y = 216) */
    const uint16_t bot_start_y = GAME_OFFSET_Y + (LOGICAL_H * SCALE_Y);
    const uint16_t bot_max_h   = 8;

    if (road_curve_shift != last_bot_shift) {
        LCD_FillRect_SPI5(0, bot_start_y, SCREEN_W, bot_max_h, bg_col);
        last_bot_shift = road_curve_shift;
    }

    uint16_t active_bot_h = (road_curve_shift < 0) ? (8 - road_curve_shift) : 8;
    if (active_bot_h > bot_max_h) active_bot_h = bot_max_h;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData((SCREEN_W - 1) >> 8); ILI9341_WriteData((SCREEN_W - 1) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(bot_start_y >> 8);                    ILI9341_WriteData(bot_start_y & 0xFF);
    ILI9341_WriteData((bot_start_y + active_bot_h - 1) >> 8); ILI9341_WriteData((bot_start_y + active_bot_h - 1) & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t r = 0; r < active_bot_h; r++) {
        for (uint16_t col = 0; col < SCREEN_W; col++) {
            int16_t bend_px = ((int16_t)road_curve_shift * (int16_t)col) / SCREEN_W;
            int16_t cur_bot_h = 8 - bend_px;
            if (cur_bot_h < 4)  cur_bot_h = 4;
            if (cur_bot_h > (int16_t)active_bot_h) cur_bot_h = active_bot_h;

            uint16_t px = bg_col;
            if (r < cur_bot_h) {
                uint16_t src_row = (r * GRASS_ORIG_HEIGHT) / cur_bot_h;
                if (src_row >= GRASS_ORIG_HEIGHT) src_row = GRASS_ORIG_HEIGHT - 1;

                uint16_t src_col = ((col / 2) + scroll_x) % GRASS_ORIG_WIDTH;
                uint16_t raw = image_data_trava2[src_row * GRASS_ORIG_WIDTH + src_col];
                if (!(raw == 0xFFFF || raw == 0xDFFF || raw == 0xDEFF || raw == 0xFEFF || raw == 0xDEF7)) {
                    px = raw;
                }
            }
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}


/* ========================================================================= */
/* 3. ДВИЖЕНИЕ 4 ДЕРЕВЬЕВ ВДОЛЬ ВЕРХНЕЙ ОБОЧИНЫ (ТОЧНЫЙ РАЗМЕР 62x84 -> 31x42)*/
/* ========================================================================= */
#define TREE_SCALED_W     (TREE_WIDTH / 2)   /* 31 пикс. */
#define TREE_SCALED_H     (TREE_HEIGHT / 2)  /* 42 пикс. */

static void Draw_Tree_Half_SPI5(int16_t x, uint16_t y) {
    if (x >= SCREEN_W || x + TREE_SCALED_W <= 0) return;

    uint16_t bg_col = Road_GetSectorBgColor();

    int16_t start_col = (x < 0) ? -x : 0;
    int16_t end_col   = (x + TREE_SCALED_W > SCREEN_W) ? (SCREEN_W - x) : TREE_SCALED_W;
    uint16_t draw_w   = end_col - start_col;
    if (draw_w == 0) return;

    uint16_t x1 = x + start_col;
    uint16_t x2 = x1 + draw_w - 1;
    uint16_t y2 = y + TREE_SCALED_H - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x1 >> 8); ILI9341_WriteData(x1 & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t row = 0; row < TREE_SCALED_H; row++) {
        uint16_t src_row = row * 2;
        for (int16_t col = start_col; col < end_col; col++) {
            uint16_t src_col = col * 2;
            uint16_t px = image_data_derevo[src_row * TREE_WIDTH + src_col];

            /* Отсекаем белый и светло-голубой фон вокруг дерева и заменяем на цвет сектора из SD */
            uint8_t r = (px >> 11) & 0x1F;
            uint8_t g = (px >> 5)  & 0x3F;
            uint8_t b =  px        & 0x1F;

            if (px == 0xFFFF || px == 0xDFF7 || px == 0xBFF7 || px == 0xDFFF ||
                (r >= 22 && g >= 44 && b >= 22)) {
                px = bg_col;
            }
            SendByte_HardwareSPI5((px >> 8) & 0xFF);
            SendByte_HardwareSPI5(px & 0xFF);
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}


void Road_UpdateTrees(void) {
    uint16_t bg_col = Road_GetSectorBgColor();
    uint16_t tree_y = 12; /* Деревья едут на Y = 12..54, оставляя самый верх Y = 0..11 для белых птичек 3x3 */

    for (uint8_t i = 0; i < 4; i++) {
        tree_x[i] -= TREE_SPEED;

        if (tree_x[i] <= -TREE_SCALED_W) {
            LCD_FillRect_SPI5(0, tree_y, TREE_SPEED + 2, TREE_SCALED_H, bg_col);
            tree_x[i] = SCREEN_W;
        } else {
            Draw_Tree_Half_SPI5(tree_x[i], tree_y);
            int16_t trail_x = tree_x[i] + TREE_SCALED_W;
            if (trail_x < SCREEN_W) {
                int16_t trail_w = (trail_x + TREE_SPEED > SCREEN_W) ? (SCREEN_W - trail_x) : TREE_SPEED;
                LCD_FillRect_SPI5(trail_x, tree_y, trail_w, TREE_SCALED_H, bg_col);
            }
        }
    }
}



/* ========================================================================= */
/* 4. ШАХМАТНАЯ ПОЛОСА СТАРТА / ФИНИША                                       */
/* ========================================================================= */
void Road_DrawCheckeredStrip(int16_t x) {
    if (x >= SCREEN_W || x + CHECKER_W <= 0) return;

    uint16_t road_h = LOGICAL_H * SCALE_Y;
    uint8_t rows = road_h / CHECKER_SIZE;

    for (uint8_t r = 0; r < rows; r++) {
        for (uint8_t c = 0; c < CHECKER_COLS; c++) {
            int16_t sq_x = x + c * CHECKER_SIZE;
            if (sq_x + CHECKER_SIZE <= 0 || sq_x >= SCREEN_W) continue;

            uint16_t draw_x = (sq_x < 0) ? 0 : sq_x;
            uint16_t draw_w = (sq_x < 0) ? (CHECKER_SIZE + sq_x) : CHECKER_SIZE;
            if (draw_x + draw_w > SCREEN_W) draw_w = SCREEN_W - draw_x;

            uint16_t col = ((r + c) % 2 == 0) ? 0xFFFF : 0x0000;
            LCD_FillRect_SPI5(draw_x, GAME_OFFSET_Y + r * CHECKER_SIZE, draw_w, CHECKER_SIZE, col);
        }
    }
}

/* ========================================================================= */
/* 5. КРУПНЫЕ НАДПИСИ НА АСФАЛЬТЕ ("START", "FINISH")                        */
/* ========================================================================= */
static void Get_Glyph5x7(char ch, uint8_t out[7]) {
    switch (ch) {
        case 'S': { uint8_t g[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'T': { uint8_t g[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'A': { uint8_t g[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'R': { uint8_t g[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'F': { uint8_t g[7] = {0x1F,0x10,0x1E,0x10,0x10,0x10,0x10}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'I': { uint8_t g[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'N': { uint8_t g[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        case 'H': { uint8_t g[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}; for(int i=0;i<7;i++) out[i]=g[i]; break; }
        default:  { for(int i=0;i<7;i++) out[i]=0; break; }
    }
}

void Road_DrawAsphaltText(int16_t x, uint16_t y, const char *word) {
    const uint8_t px_scale = 2;
    uint8_t idx = 0;

    while (word[idx] != '\0') {
        int16_t char_x = x + idx * 12;
        if (char_x + 10 > 0 && char_x < SCREEN_W) {
            uint8_t glyph[7];
            Get_Glyph5x7(word[idx], glyph);
            for (uint8_t row = 0; row < 7; row++) {
                for (uint8_t col = 0; col < 5; col++) {
                    if (glyph[row] & (0x10 >> col)) {
                        int16_t px = char_x + col * px_scale;
                        if (px >= 0 && px + px_scale <= SCREEN_W) {
                            LCD_FillRect_SPI5(px, y + row * px_scale, px_scale, px_scale, 0xFFFF);
                        }
                    }
                }
            }
        }
        idx++;
    }
}

/* ========================================================================= */
/* 6. КЛЕТЧАТЫЙ ФИНИШНЫЙ ФЛАГ НА ОБОЧИНЕ                                     */
/* ========================================================================= */
void Road_DrawFinishFlag(int16_t x, uint16_t y) {
    if (x < 0 || x + 22 > SCREEN_W) return;
    /* Флагшток */
    LCD_FillRect_SPI5(x, y, 2, 24, 0xFFFF);
    /* Полотнище 5x3 клетки (по 4x4 пикс.) */
    for (uint8_t r = 0; r < 3; r++) {
        for (uint8_t c = 0; c < 5; c++) {
            uint16_t col = ((r + c) % 2 == 0) ? 0xFFFF : 0x0000;
            LCD_FillRect_SPI5(x + 2 + c * 4, y + r * 4, 4, 4, col);
        }
    }
}

