/*
 * sd_menu.h
 *
 *  Created on: 27 лист. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef INC_SD_MENU_H_
#define INC_SD_MENU_H_

#include <stdint.h>

typedef struct {
    const char *filename;
    uint16_t race_time_sec;
    uint16_t sector1_color;
    uint16_t sector2_color;
    uint16_t sector3_color;
    uint16_t sector4_color;
    uint8_t  car_speed;
    uint8_t  barrel_freq;
    uint8_t  rival_freq;
    uint8_t  space_sectors;
    uint8_t  space_enemy_speed;
    uint8_t  space_ally_count;
    uint8_t  loaded_from_sd;
} GameLevelConfig_t;

extern GameLevelConfig_t g_level_cfg;

void SDMenu_InitDefaultConfig(void);
void SDMenu_RunSelectScreen(void);

#endif /* INC_SD_MENU_H_ */
