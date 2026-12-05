/*
 * spaceport_scene.h
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef INC_SPACEPORT_SCENE_H_
#define INC_SPACEPORT_SCENE_H_

#include <stdint.h>

/* Запускает сцену Космопорта после пьедестала:
   победитель чемпионата выбирает 1 из 7 звездолётов,
   идёт к стартовому столу, садится в корабль и улетает в космос! */
uint8_t Spaceport_RunScene(uint8_t champion_idx);

#endif /* INC_SPACEPORT_SCENE_H_ */
