/*
 * race_objects.h
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __RACE_OBJECTS_H
#define __RACE_OBJECTS_H

#include "race_common.h"

/* Отрисовка болида игрока и выхлопных газов */
void Obj_DrawPlayerCar(int16_t ly, uint16_t body_color);
void Obj_UpdatePlayerExhaust(void);

/* Отрисовка препятствий, соперника и взрыва */
void Obj_DrawBarrel(int16_t x, uint16_t y);
void Obj_DrawRivalCar(int16_t x, uint16_t y);
void Obj_UpdateRivalExhaust(void);
void Obj_DrawExplosionFrame(int16_t x, uint16_t y, uint8_t frame_idx);

/* Отрисовка колеса и механика для коллизий */
void Obj_DrawWheel(int16_t x, int16_t y, uint16_t bg_color);
void Obj_DrawMechanic(int16_t x, int16_t y);
void Obj_EraseMechanicArea(int16_t x, int16_t y, uint16_t w, uint16_t h);

#endif /* __RACE_OBJECTS_H */
