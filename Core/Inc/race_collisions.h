/*
 * race_collisions.h
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __RACE_COLLISIONS_H
#define __RACE_COLLISIONS_H

#include "race_common.h"

uint8_t Col_CheckPlayer(void);
uint8_t Col_CheckRivalHitBarrel(void);

void Col_HandlePlayerCrash(void);
void Col_HandleEngineOverheat(void);
void Col_HandleFallenTree(void);
void Col_HandleFloodPuddle(void);
void Col_HandleAllFourWheelsLost(void);

#endif /* __RACE_COLLISIONS_H */
