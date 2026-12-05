/*
 * sector_8.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */


#include "cmsis_os.h"
#include "race_sectors.h"
#include "race_common.h"
#include "spaceport_scene.h"
#include "space_game.h"

extern uint8_t tournament_winner_idx;

void Sector8_Podium(void) {
    Display_Init_Screen3_Podium();

    uint8_t prev_b1 = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;
    for (uint16_t t = 0; t < 100; t++) {
        uint8_t cur_b1 = (GPIOA->IDR & GPIO_PIN_0) ? 1 : 0;
        if (cur_b1 == 1 && prev_b1 == 0) break;
        prev_b1 = cur_b1;
        osDelay(50);
    }

    /* 1. Чемпион выходит в Космопорт, выбирает 1 из 7 ракет и стартует в космос */
    uint8_t chosen_ship = Spaceport_RunScene(tournament_winner_idx);

    /* 2. На этом же выбранном звездолёте проходит 60-секундную космическую экспедицию! */
    SpaceGame_Run(tournament_winner_idx, chosen_ship);
}
