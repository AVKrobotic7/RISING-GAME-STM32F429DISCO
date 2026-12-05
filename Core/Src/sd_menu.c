/*
 * sd_menu.c
 *
 *  Created on: 27 лист. 2026 р.
 *      Author: Fujitsu_PC
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "fatfs.h"
#include "sd_menu.h"
#include "race_common.h"
#include "sound_fx.h"
#include "main.h"

extern Diskio_drvTypeDef USER_Driver;
static uint8_t sd_driver_linked = 0U;


extern void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

GameLevelConfig_t g_level_cfg;
static FATFS sd_fs;
static FIL sd_fil;

/* Переменные сторожевого 20-секундного таймера диагностики SD */
volatile uint8_t      g_sd_wdg_active = 0U;
volatile uint16_t     g_sd_wdg_ms     = 0U;
extern volatile const char *g_sd_diag_step;
static   int16_t      g_sd_status_y   = 76;

#define MENU_ITEM_COUNT  5U

/* Вызывается каждую 1 мс из SysTick_Handler — сработает даже при зависании в драйвере! */
void SDMenu_WatchdogTick1ms(void) {
    if (!g_sd_wdg_active) return;

    g_sd_wdg_ms++;
    if (g_sd_wdg_ms >= 20000U) {
        g_sd_wdg_active = 0U;

        LCD_FillRect_SPI5(10, 60, SCREEN_W - 20, 110, 0x0000);
        LCD_FillRect_SPI5(10, 60, SCREEN_W - 20, 3, 0xF800);
        LCD_FillRect_SPI5(10, 167, SCREEN_W - 20, 3, 0xF800);

        DrawString_BigSPI(36, 72,  "TIME OUT (20 SEC)!", 0xF800, 0x0000);
        DrawString_BigSPI(20, 102, "HUNG AT FUNCTION:",  0xFFE0, 0x0000);
        DrawString_BigSPI(20, 128, (const char *)g_sd_diag_step, 0x07FF, 0x0000);

        for (volatile uint32_t d = 0; d < 25000000UL; d++) {
            __NOP();
        }
        NVIC_SystemReset();
    }
}

static void SDMenu_SetStep(const char *step_name) {
    g_sd_diag_step = step_name;
    LCD_FillRect_SPI5(40, g_sd_status_y - 2, SCREEN_W - 42, 22, 0x0008);
    DrawString_BigSPI(42, g_sd_status_y, step_name, 0xFFE0, 0x0008);
}

static const char * Get_MenuLabel(uint8_t idx) {
    switch (idx) {
        case 0:  return "DEFAULT (STANDARD START)";
        case 1:  return "RASING1.TXT";
        case 2:  return "RASING2.TXT";
        case 3:  return "RASING3.TXT";
        case 4:  return "RASING4.TXT";
        default: return "DEFAULT";
    }
}

static const char * Get_SDFilename(uint8_t idx) {
    switch (idx) {
        case 1:  return "RASING1.TXT";
        case 2:  return "RASING2.TXT";
        case 3:  return "RASING3.TXT";
        case 4:  return "RASING4.TXT";
        default: return "";
    }
}


static const char * Get_FatFsErrorName(FRESULT res) {
    switch (res) {
        case FR_OK:             return "OK";
        case FR_DISK_ERR:       return "ERR: DISK_ERR";
        case FR_INT_ERR:        return "ERR: INT_ERR";
        case FR_NOT_READY:      return "ERR: NO_SD_CARD";
        case FR_NO_FILE:        return "ERR: NO_FILE";
        case FR_NO_PATH:        return "ERR: NO_PATH";
        case FR_INVALID_NAME:   return "ERR: BAD_NAME";
        case FR_DENIED:         return "ERR: DENIED";
        case FR_EXIST:          return "ERR: EXIST";
        case FR_INVALID_OBJECT: return "ERR: BAD_OBJ";
        case FR_WRITE_PROTECTED:return "ERR: READ_ONLY";
        case FR_INVALID_DRIVE:  return "ERR: BAD_DRIVE";
        case FR_NOT_ENABLED:    return "ERR: NO_WORKAREA";
        case FR_NO_FILESYSTEM:  return "ERR: NOT_FAT32";
        default:                return "ERR: SD_UNKNOWN";
    }
}

void SDMenu_InitDefaultConfig(void) {
    g_level_cfg.filename          = "DEFAULT";
    g_level_cfg.race_time_sec     = 92U;
    g_level_cfg.sector1_color     = 0x528AU;
    g_level_cfg.sector2_color     = 0xFD20U;
    g_level_cfg.sector3_color     = 0x041FU;
    g_level_cfg.sector4_color     = 0x2589U;
    g_level_cfg.car_speed         = 4U;
    g_level_cfg.barrel_freq       = 45U;
    g_level_cfg.rival_freq        = 70U;
    g_level_cfg.space_sectors     = 6U;
    g_level_cfg.space_enemy_speed = 4U;
    g_level_cfg.space_ally_count  = 2U;
    g_level_cfg.loaded_from_sd    = 0U;
}

static void Draw_RadioCircle(int16_t cx, int16_t cy, uint8_t selected) {
    uint16_t ring_col = selected ? 0x07E0 : 0xFFFF;
    uint16_t fill_col = selected ? 0xFFE0 : 0x0008;

    LCD_FillRect_SPI5(cx - 7, cy - 7, 14, 14, 0x0008);

    LCD_FillRect_SPI5(cx - 3, cy - 6, 7, 1, ring_col);
    LCD_FillRect_SPI5(cx - 3, cy + 6, 7, 1, ring_col);
    LCD_FillRect_SPI5(cx - 6, cy - 3, 1, 7, ring_col);
    LCD_FillRect_SPI5(cx + 6, cy - 3, 1, 7, ring_col);
    Draw_SinglePixel_SPI5(cx - 5, cy - 4, ring_col);
    Draw_SinglePixel_SPI5(cx - 4, cy - 5, ring_col);
    Draw_SinglePixel_SPI5(cx + 5, cy - 4, ring_col);
    Draw_SinglePixel_SPI5(cx + 4, cy - 5, ring_col);
    Draw_SinglePixel_SPI5(cx - 5, cy + 4, ring_col);
    Draw_SinglePixel_SPI5(cx - 4, cy + 5, ring_col);
    Draw_SinglePixel_SPI5(cx + 5, cy + 4, ring_col);
    Draw_SinglePixel_SPI5(cx + 4, cy + 5, ring_col);

    if (selected) {
        LCD_FillRect_SPI5(cx - 3, cy - 3, 7, 7, fill_col);
    }
}

static void Parse_ConfigLine(char *line) {
    char *eq = strchr(line, '=');
    if (!eq) return;
    *eq = '\0';
    char *key = line;
    char *val = eq + 1;

    if (strcmp(key, "RACE_TIME") == 0)              g_level_cfg.race_time_sec     = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SECTOR1_COLOR") == 0)     g_level_cfg.sector1_color     = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SECTOR2_COLOR") == 0)     g_level_cfg.sector2_color     = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SECTOR3_COLOR") == 0)     g_level_cfg.sector3_color     = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SECTOR4_COLOR") == 0)     g_level_cfg.sector4_color     = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "CAR_SPEED") == 0)         g_level_cfg.car_speed         = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "BARREL_FREQ") == 0)       g_level_cfg.barrel_freq       = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "RIVAL_FREQ") == 0)        g_level_cfg.rival_freq        = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SPACE_SECTORS") == 0)     g_level_cfg.space_sectors     = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SPACE_ENEMY_SPEED") == 0) g_level_cfg.space_enemy_speed = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SPACE_ALLY_COUNT") == 0)  g_level_cfg.space_ally_count  = (uint8_t)strtol(val, NULL, 0);
}

static FRESULT Load_ConfigFromSD(uint8_t item_idx) {
    SDMenu_InitDefaultConfig();
    if (item_idx == 0) return FR_OK;

    /* Запускаем 20-секундный сторожевой таймер перед обращением к SD */
    g_sd_wdg_ms     = 0U;
    g_sd_wdg_active = 1U;

    SDMenu_SetStep("STEP 1: F_MOUNT");
    FRESULT res = f_mount(&sd_fs, (TCHAR const *)USERPath, 0);
    if (res != FR_OK) {
        g_sd_wdg_active = 0U;
        return res;
    }

    /* Собираем полный путь: USERPath (например "0:/" или "1:/") + "RASING1.TXT" */
    /* Собираем полный путь: USERPath (например "0:/" или "1:/") + "RASING1.TXT" */
    char *full_path = (char *)pvPortMalloc(32);
    if (!full_path) {
        f_mount(NULL, (TCHAR const *)USERPath, 0);
        g_sd_wdg_active = 0U;
        return FR_INT_ERR;
    }
    snprintf(full_path, 32, "%s%s", USERPath, Get_SDFilename(item_idx));

    SDMenu_SetStep("STEP 6: F_OPEN");
    res = f_open(&sd_fil, full_path, FA_READ);
    vPortFree(full_path);

    if (res != FR_OK) {
        f_mount(NULL, (TCHAR const *)USERPath, 0);
        g_sd_wdg_active = 0U;
        return res;
    }


    SDMenu_SetStep("STEP 7: F_GETS");
    char *line_buf = (char *)pvPortMalloc(96);
    if (line_buf != NULL) {
        g_level_cfg.filename = Get_MenuLabel(item_idx);
        while (f_gets(line_buf, 96, &sd_fil) != NULL) {
            char first = *line_buf;
            if (first == '#' || first == '\r' || first == '\n' || first == '\0') continue;
            Parse_ConfigLine(line_buf);
        }
        vPortFree(line_buf);
    }

    SDMenu_SetStep("STEP 8: F_CLOSE");
    f_close(&sd_fil);
    f_mount(NULL, (TCHAR const *)USERPath, 0);

    g_sd_wdg_active = 0U;
    g_level_cfg.loaded_from_sd = 1U;
    return FR_OK;
}



void SDMenu_RunSelectScreen(void) {
    uint8_t selected = 0;
    uint8_t prev_up  = GPIO_PIN_SET;
    uint8_t prev_dn  = GPIO_PIN_SET;
    uint8_t prev_b1  = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;

    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0008);
    LCD_FillRect_SPI5(0, 0, SCREEN_W, 28, 0x001F);
    DrawString_BigSPI(16, 6, "SELECT LEVEL FILE (SD)", 0xFFE0, 0x001F);

    for (uint8_t i = 0; i < MENU_ITEM_COUNT; i++) {
        int16_t y = 44 + i * 32;
        Draw_RadioCircle(24, y + 7, (i == selected) ? 1 : 0);
        uint16_t txt_col = (i == selected) ? 0x07E0 : 0xFFFF;
        DrawString_BigSPI(42, y, Get_MenuLabel(i), txt_col, 0x0008);
    }

    LCD_FillRect_SPI5(0, 212, SCREEN_W, 28, 0x001F);
    DrawString_BigSPI(10, 218, "PA1/PA2: MOVE | PA0: GO", 0x07FF, 0x001F);

    while (1) {
        uint8_t cur_up = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
        uint8_t cur_dn = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
        uint8_t cur_b1 = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;
        uint8_t old_sel = selected;

        if (cur_up == GPIO_PIN_RESET && prev_up == GPIO_PIN_SET) {
            selected = (selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
        }
        if (cur_dn == GPIO_PIN_RESET && prev_dn == GPIO_PIN_SET) {
            selected = (selected + 1) % MENU_ITEM_COUNT;
        }
        prev_up = cur_up;
        prev_dn = cur_dn;

        if (selected != old_sel) {
            SoundFX_Play(SFX_MENU_BEEP);
            int16_t old_y = 44 + old_sel * 32;
            int16_t new_y = 44 + selected * 32;

            Draw_RadioCircle(24, old_y + 7, 0);
            DrawString_BigSPI(42, old_y, Get_MenuLabel(old_sel), 0xFFFF, 0x0008);

            Draw_RadioCircle(24, new_y + 7, 1);
            DrawString_BigSPI(42, new_y, Get_MenuLabel(selected), 0x07E0, 0x0008);
        }

        if (cur_b1 == 1 && prev_b1 == 0) {
            SoundFX_Play(SFX_MENU_BEEP);
            g_sd_status_y = 44 + selected * 32;

            FRESULT res = Load_ConfigFromSD(selected);
            LCD_FillRect_SPI5(40, g_sd_status_y - 2, SCREEN_W - 42, 22, 0x0008);

            if (res == FR_OK) {
                DrawString_BigSPI(42, g_sd_status_y, "OK! STARTING", 0x07E0, 0x0008);
                osDelay(650);
                break;
            } else {
                DrawString_BigSPI(42, g_sd_status_y, Get_FatFsErrorName(res), 0xF800, 0x0008);
                osDelay(2500);
                break;
            }
        }
        prev_b1 = cur_b1;
        osDelay(40);
    }
}

