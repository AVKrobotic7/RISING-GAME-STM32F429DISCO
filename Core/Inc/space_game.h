/*
 * space_game.h
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef INC_SPACE_GAME_H_
#define INC_SPACE_GAME_H_

#include <stdint.h>

/* Запускает 60-секундную космическую экспедицию на выбранном в Космопорте звездолёте */
void SpaceGame_Run(uint8_t champion_idx, uint8_t ship_idx);

#endif /* INC_SPACE_GAME_H_ */
