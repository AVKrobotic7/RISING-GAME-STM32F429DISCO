/*
 * display_task.c
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: AVKrobotics
 */
/* ========================================================================= */
/*                       DISPLAY_TASK.C — ЧАСТЬ 1 ИЗ 3                       */
/* ========================================================================= */
#include <stdio.h>
#include "display_task.h"
#include "font.h"
#include "ili9341_ltdc.h"
#include "racing_game.h"
#include "car_sprite.h"
#include "rival_sprite.h"
#include "car3_sprite.h"
#include "car4_sprite.h"
#include "car5_sprite.h"
#include "car6_sprite.h"
#include "car7_sprite.h"
#include "podium_sprite.h"
#include "spaceport_scene.h"
#include "sd_menu.h"


extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);
uint8_t current_sec_left = 92;



uint8_t current_screen = 1;
RacerEntry_t racers[3] = {
    {0, 0, 0, 0},
    {1, 1, 0, 0},
    {2, 2, 0, 0}
};
uint8_t active_racer_idx = 0;       /* Текущий гонщик на трассе (0..2) */
static uint8_t menu_setup_slot = 0; /* Кого настраиваем в меню (0..2)  */

const char * const player_names[7] = {
    "1-GENA",
    "2-ALEXEY ",
    "3-SASHA",
    "4-JONE BOY",
    "5-HO CHE MIN",
    "6-D'LAMUR",
    "7-TOLIK"
};


/* ========================================================================= */
/* АППАРАТНАЯ ЗАЛИВКА ФОНА 320x240                                           */
/* ========================================================================= */
void ILI9341_FillScreen_FastBlue(void) {
    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData(0x01); ILI9341_WriteData(0x3F);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0xEF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint32_t total_pixels = 320 * 240;
    for (uint32_t i = 0; i < total_pixels; i++) {
        SendByte_HardwareSPI5(0x00);
        SendByte_HardwareSPI5(0x1F);
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

static void Menu_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= 320 || y >= 240 || w == 0 || h == 0) return;
    if (x + w > 320) w = 320 - x;
    if (y + h > 240) h = 240 - y;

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

/* ========================================================================= */
/* ВЫВОД МЕЛКОГО ШРИФТА 1:1 (const Font_t Font_8x12)                         */
/* ========================================================================= */
static void DrawChar_Small8x12(uint16_t x, uint16_t y, char chr, uint16_t color, uint16_t bg_color) {
    if (chr < 32 || chr > 127) chr = ' ';
    uint32_t char_index = (chr - 32) * Font_8x12.height;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);       ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData((x + 7) >> 8); ILI9341_WriteData((x + 7) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);        ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData((y + 11) >> 8); ILI9341_WriteData((y + 11) & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t c_hi = (color >> 8) & 0xFF;    uint8_t c_low = color & 0xFF;
    uint8_t b_hi = (bg_color >> 8) & 0xFF; uint8_t b_low = bg_color & 0xFF;

    for (uint8_t i = 0; i < Font_8x12.height; i++) {
        uint8_t bit_line = Font_8x12.data[char_index + i];
        for (uint8_t j = 0; j < Font_8x12.width; j++) {
            if (bit_line & (0x80 >> j)) {
                SendByte_HardwareSPI5(c_hi); SendByte_HardwareSPI5(c_low);
            } else {
                SendByte_HardwareSPI5(b_hi); SendByte_HardwareSPI5(b_low);
            }
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color) {
    while (*str) {
        DrawChar_Small8x12(x, y, *str++, color, bg_color);
        x += 8;
        if (x + 8 > 320) break;
    }
}

/* ========================================================================= */
/*                       DISPLAY_TASK.C — ЧАСТЬ 2 ИЗ 3                       */
/* ========================================================================= */

static void DrawChar_Scale12x18(uint16_t x, uint16_t y, char chr, uint16_t color, uint16_t bg_color) {
    if (chr < 32 || chr > 127) chr = ' ';
    uint32_t char_index = (chr - 32) * Font_8x12.height;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);        ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData((x + 11) >> 8); ILI9341_WriteData((x + 11) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);        ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData((y + 17) >> 8); ILI9341_WriteData((y + 17) & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t c_high = (color >> 8) & 0xFF;    uint8_t c_low = color & 0xFF;
    uint8_t b_high = (bg_color >> 8) & 0xFF;  uint8_t b_low = bg_color & 0xFF;

    for (uint8_t i = 0; i < Font_8x12.height; i++) {
        uint8_t bit_line = Font_8x12.data[char_index + i];
        uint8_t repeat_vertical = ((i % 2) == 0) ? 2 : 1;

        for (uint8_t k = 0; k < repeat_vertical; k++) {
            for (uint8_t j = 0; j < Font_8x12.width; j += 2) {
                uint8_t p1 = (bit_line & (0x80 >> j)) ? 1 : 0;
                uint8_t p2 = (bit_line & (0x80 >> (j + 1))) ? 1 : 0;

                for (uint8_t p = 0; p < 3; p++) {
                    uint8_t active = (p == 0) ? p1 : ((p == 2) ? p2 : (p1 | p2));
                    if (active) {
                        SendByte_HardwareSPI5(c_high); SendByte_HardwareSPI5(c_low);
                    } else {
                        SendByte_HardwareSPI5(b_high); SendByte_HardwareSPI5(b_low);
                    }
                }
            }
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color) {
    while (*str) {
        DrawChar_Scale12x18(x, y, *str++, color, bg_color);
        x += 12;
        if (x + 12 > 320) break;
    }
}

/* ========================================================================= */
/* ОТРИСОВКА ФОТО МАШИНЫ ДЛЯ КАЖДОГО ИЗ 7 ПИЛОТОВ                            */
/* ========================================================================= */
static void Menu_DrawCarPreview(uint8_t car_idx) {
    uint16_t box_x = 202;
    uint16_t box_y = 78;
    uint16_t box_w = 110;
    uint16_t box_h = 62;

    Menu_FillRect(box_x - 2, box_y - 2, box_w + 4, box_h + 4, RGB_WHITE);
    /* 1. Фон стенда превью машины в меню */
    Menu_FillRect(box_x, box_y, box_w, box_h, 0x3186);

    const uint16_t *car_ptr = image_data_gon3;
    uint16_t orig_w = 64;
    uint16_t orig_h = 35;

    uint8_t swap_bytes = (car_idx == 3 || car_idx == 4 || car_idx == 5) ? 1 : 0;

    switch (car_idx) {
        case 0: car_ptr = image_data_gon3; orig_w = 64;              orig_h = 35;               break;
        case 1: car_ptr = image_data_gon;  orig_w = 102;             orig_h = 38;               break;
        case 2: car_ptr = image_data_gon7; orig_w = CAR3_ORIG_WIDTH; orig_h = CAR3_ORIG_HEIGHT; break;
        case 3: car_ptr = image_data_car4; orig_w = CAR4_ORIG_WIDTH; orig_h = CAR4_ORIG_HEIGHT; break;
        case 4: car_ptr = image_data_car5; orig_w = CAR5_ORIG_WIDTH; orig_h = CAR5_ORIG_HEIGHT; break;
        case 5: car_ptr = image_data_car6; orig_w = CAR6_ORIG_WIDTH; orig_h = CAR6_ORIG_HEIGHT; break;
        case 6: car_ptr = image_data_car7; orig_w = CAR7_ORIG_WIDTH; orig_h = CAR7_ORIG_HEIGHT; break;
    }

    /* Ограничиваем размеры превью, если исходник больше рамки 106x58 */
    uint16_t draw_w = (orig_w > 106) ? 106 : orig_w;
    uint16_t draw_h = (orig_h > 58)  ? 58  : orig_h;
    uint16_t sx = box_x + (box_w - draw_w) / 2;
    uint16_t sy = box_y + (box_h - draw_h) / 2;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(sx >> 8);              ILI9341_WriteData(sx & 0xFF);
    ILI9341_WriteData((sx + draw_w - 1) >> 8); ILI9341_WriteData((sx + draw_w - 1) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(sy >> 8);              ILI9341_WriteData(sy & 0xFF);
    ILI9341_WriteData((sy + draw_h - 1) >> 8); ILI9341_WriteData((sy + draw_h - 1) & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    for (uint16_t row = 0; row < draw_h; row++) {
        uint16_t src_row = (row * orig_h) / draw_h;
        for (uint16_t col = 0; col < draw_w; col++) {
            uint16_t src_col = (col * orig_w) / draw_w;
            uint16_t px = car_ptr[src_row * orig_w + src_col];
            if (px == 0xFFFF || px == 0xDFFF || px == 0xFFF7 || px == 0xBFF7 || px == 0x7EEF || px == 0x5EE7) {
                px = 0x3186;
            } else if (swap_bytes) {
                px = (uint16_t)((px >> 8) | (px << 8));
                if (px == 0xFFFF || px == 0xDFFF || px == 0xF7BD) {
                    px = 0x3186;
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
/*                       DISPLAY_TASK.C — ЧАСТЬ 3 ИЗ 3                       */
/* ========================================================================= */

static const char * const car_labels[7] = {
    "CAR #1 (RED F1)  ",
    "CAR #2 (BLUE GT) ",
    "CAR #3 (TURBO X) ",
    "CAR #4 (GREEN F1)",
    "CAR #5 (VIOLET)  ",
    "CAR #6 (ORANGE)  ",
    "CAR #7 (GOLD GT) "
};

static void Menu_RefreshRosterLine(void) {
    char buf[40];
    snprintf(buf, sizeof(buf), "1:%s  2:%s",
             player_names[racers[0].player_idx],
             player_names[racers[1].player_idx]);
    DrawString_Small8x12(8, 198, buf, RGB_WHITE, 0x001F);

    snprintf(buf, sizeof(buf), "3:%s  | B1(PA0):OK/GO",
             player_names[racers[2].player_idx]);
    DrawString_Small8x12(8, 214, buf, RGB_YELLOW, 0x001F);
}

void Display_Init_Screen1(void) {
    uint16_t bg = 0x001F;
    current_screen = 1;
    menu_setup_slot = 0;
    active_racer_idx = 0;

    for (uint8_t i = 0; i < 3; i++) {
        racers[i].car_idx = i;
        racers[i].player_idx = i;
        racers[i].distance = 0;
        racers[i].crashes = 0;
    }

    ILI9341_FillScreen_FastBlue();

    DrawString_Small8x12(95, 4, "RACING MENU", RGB_YELLOW, bg);
    DrawString_Small8x12(8, 26, "TASK: DODGE BARRELS & CARS WITH 2 BTNS", RGB_WHITE, bg);
    DrawString_Small8x12(8, 39, "ENTER TURNS CAREFULLY - DO NOT CRASH!", RGB_WHITE, bg);
    Menu_FillRect(8, 54, 304, 2, RGB_WHITE);

    char slot_hdr[36];
    snprintf(slot_hdr, sizeof(slot_hdr), "SETUP RACER #%d OF 3 (PA1/PA2):", menu_setup_slot + 1);
    DrawString_Small8x12(8, 60, slot_hdr, RGB_GREEN, bg);

    DrawString_Small8x12(8, 78,  "VEHICLE:", RGB_YELLOW, bg);
    DrawString_Small8x12(8, 93,  car_labels[racers[menu_setup_slot].car_idx], RGB_WHITE, bg);

    //DrawString_Small8x12(8, 114, "ASSIGNED PILOT:", RGB_YELLOW, bg);
    //DrawString_Small8x12(8, 129, player_names[racers[menu_setup_slot].player_idx], RGB_GREEN, bg);
    DrawString_Small8x12(8, 114, "ASSIGNED PILOT:", RGB_YELLOW, bg);

    uint8_t p_idx = racers[menu_setup_slot].player_idx;
    if (p_idx >= 7) p_idx = 0;

    /* Выводим фиксированную тестовую надпись и имя из массива рядом */
    DrawString_Small8x12(8, 130, "TEST:", RGB_WHITE, bg);
    DrawString_Small8x12(56, 130, player_names[p_idx], RGB_GREEN, bg);


    Menu_FillRect(8, 178, 304, 2, RGB_WHITE);
    DrawString_Small8x12(8, 183, "RACE LINEUP (3 PARTICIPANTS):", RGB_GREEN, bg);

    Menu_RefreshRosterLine();
    Menu_DrawCarPreview(racers[menu_setup_slot].car_idx);
}

uint8_t Display_Menu_ProcessButtons(void) {
    static uint8_t prev_pa1 = GPIO_PIN_SET;
    static uint8_t prev_pa2 = GPIO_PIN_SET;
    static uint8_t prev_b1  = GPIO_PIN_RESET;

    uint8_t curr_pa1 = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
    uint8_t curr_pa2 = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
    uint8_t curr_b1  = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;
    uint8_t changed  = 0;

    if (curr_pa1 == GPIO_PIN_RESET && prev_pa1 == GPIO_PIN_SET) {
        racers[menu_setup_slot].car_idx = (racers[menu_setup_slot].car_idx + 1) % 7;
        racers[menu_setup_slot].player_idx = racers[menu_setup_slot].car_idx;
        changed = 1;
    }
    prev_pa1 = curr_pa1;

    if (curr_pa2 == GPIO_PIN_RESET && prev_pa2 == GPIO_PIN_SET) {
        racers[menu_setup_slot].car_idx = (racers[menu_setup_slot].car_idx + 6) % 7;
        racers[menu_setup_slot].player_idx = racers[menu_setup_slot].car_idx;
        changed = 1;
    }
    prev_pa2 = curr_pa2;

    if (changed) {
        uint8_t c_idx = racers[menu_setup_slot].car_idx;
        DrawString_Small8x12(8, 93, car_labels[c_idx], RGB_WHITE, 0x001F);
        DrawString_Small8x12(8, 129, player_names[c_idx], RGB_GREEN, 0x001F);
        Menu_DrawCarPreview(c_idx);
        Menu_RefreshRosterLine();
    }

    if (curr_b1 == 1 && prev_b1 == 0) {
        prev_b1 = curr_b1;
        if (menu_setup_slot < 2) {
            menu_setup_slot++;
            uint8_t c_idx = racers[menu_setup_slot].car_idx;
            char slot_hdr[36];
            snprintf(slot_hdr, sizeof(slot_hdr), "SETUP RACER #%d OF 3 (PA1/PA2):", menu_setup_slot + 1);
            DrawString_Small8x12(8, 60, slot_hdr, RGB_GREEN, 0x001F);
            DrawString_Small8x12(8, 93, car_labels[c_idx], RGB_WHITE, 0x001F);
            DrawString_BigSPI(8, 129, player_names[c_idx], RGB_GREEN, 0x001F);
            Menu_DrawCarPreview(c_idx);
            return 0;
        } else {
            return 1;
        }
    }
    prev_b1 = curr_b1;
    return 0;
}

uint8_t tournament_winner_idx = 0;

void Display_Init_Screen2(const char *file_data) {
    current_sec_left = (uint8_t)g_level_cfg.race_time_sec;
    (void)file_data;
    current_screen = 2;
    RacingGame_Init();

    /* Заливаем весь верх и низ экрана цветом 1-го сектора из файла SD-карты */
    uint16_t bg_col = (g_level_cfg.sector1_color != 0) ? g_level_cfg.sector1_color : 0x001F;
    Menu_FillRect(0, 0, 320, 68, bg_col);
    Menu_FillRect(0, 208, 320, 32, bg_col);

    /* Нижняя плашка под таймер (Y = 216..234) */
    Menu_FillRect(0, 216, 320, 18, 0x001F);
}

void Display_Update_RaceHUD(uint8_t sec_left, uint16_t dist, uint8_t crashes) {
    current_sec_left = sec_left;
    if (current_screen != 2) return;

    static char hud_buf[44];
    snprintf(hud_buf, sizeof(hud_buf), "%s  T:%02ds  DIST:%03d  CRASH:%d",
             player_names[racers[active_racer_idx].player_idx], sec_left, dist, crashes);
    DrawString_Small8x12(8, 218, hud_buf, RGB_YELLOW, 0x001F);
}



/* ========================================================================= */
/* ЭКРАН 3: ПЬЕДЕСТАЛ ПОБЕДИТЕЛЕЙ (С ВАШИМ СПРАЙТОМ image_data_podium)       */
/* ========================================================================= */
void Display_Init_Screen3_Podium(void) {
    current_screen = 3;
    uint16_t bg = 0x001F;
    ILI9341_FillScreen_FastBlue();

    DrawString_Small8x12(96, 6, "CHAMPIONS PODIUM", RGB_YELLOW, bg);

    /* Сортировка 3 участников: 1) меньше crashes, 2) больше distance */
    uint8_t order[3] = {0, 1, 2};

    for (uint8_t i = 0; i < 2; i++) {
        for (uint8_t j = i + 1; j < 3; j++) {
            RacerEntry_t a = racers[order[i]];
            RacerEntry_t b = racers[order[j]];
            if (b.crashes < a.crashes || (b.crashes == a.crashes && b.distance > a.distance)) {
                uint8_t tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    uint8_t p1 = order[0]; /* 1 место (центр) */
    uint8_t p2 = order[1]; /* 2 место (слева) */
    uint8_t p3 = order[2]; /* 3 место (справа) */

    tournament_winner_idx = p1; /* Сохраняем чемпиона для перехода в Космопорт */

    /* Отрисовка спрайта подиума 200x133 по центру экрана (X = 60, Y = 74) */
    uint16_t pod_x = (320 - PODIUM_ORIG_WIDTH) / 2; /* 60 */
    uint16_t pod_y = 74;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(pod_x >> 8);                           ILI9341_WriteData(pod_x & 0xFF);
    ILI9341_WriteData((pod_x + PODIUM_ORIG_WIDTH - 1) >> 8); ILI9341_WriteData((pod_x + PODIUM_ORIG_WIDTH - 1) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(pod_y >> 8);                            ILI9341_WriteData(pod_y & 0xFF);
    ILI9341_WriteData((pod_y + PODIUM_ORIG_HEIGHT - 1) >> 8); ILI9341_WriteData((pod_y + PODIUM_ORIG_HEIGHT - 1) & 0xFF);

    ILI9341_WriteCommand(0x2C);
    LCD_DC_DATA();
    LCD_CS_LOW();

    uint32_t total = (uint32_t)PODIUM_ORIG_WIDTH * PODIUM_ORIG_HEIGHT;
    for (uint32_t i = 0; i < total; i++) {
        uint16_t px = image_data_podium[i];
        if (px == 0xFFFF || px == 0xDFFF || px == 0xF7BD) {
            px = bg;
        }
        SendByte_HardwareSPI5((px >> 8) & 0xFF);
        SendByte_HardwareSPI5(px & 0xFF);
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();

    /* Имена и статистика победителей над ступеньками подиума */
    char stat_buf[24];

    /* 1 место (по центру над верхней ступенькой, Y = 26..50) */
    DrawString_Small8x12(132, 26, player_names[racers[p1].player_idx], RGB_YELLOW, bg);
    snprintf(stat_buf, sizeof(stat_buf), "CR:%d D:%d", racers[p1].crashes, racers[p1].distance);
    DrawString_Small8x12(126, 40, stat_buf, RGB_WHITE, bg);

    /* 2 место (слева над второй ступенькой, X = 18, Y = 46..70) */
    DrawString_Small8x12(22, 46, player_names[racers[p2].player_idx], RGB_WHITE, bg);
    snprintf(stat_buf, sizeof(stat_buf), "CR:%d D:%d", racers[p2].crashes, racers[p2].distance);
    DrawString_Small8x12(16, 60, stat_buf, RGB_GREEN, bg);

    /* 3 место (справа над третьей ступенькой, X = 236, Y = 46..70) */
    DrawString_Small8x12(238, 46, player_names[racers[p3].player_idx], RGB_WHITE, bg);
    snprintf(stat_buf, sizeof(stat_buf), "CR:%d D:%d", racers[p3].crashes, racers[p3].distance);
    DrawString_Small8x12(232, 60, stat_buf, RGB_GREEN, bg);

    DrawString_Small8x12(36, 218, "PRESS B1 (PA0) TO GO TO COSMODROME!", RGB_YELLOW, bg);
}
