/*
 * race_road.h
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __RACE_ROAD_H
#define __RACE_ROAD_H

#include "race_common.h"

/* Сдвиг дороги на дуговых поворотах (в логических строках, -4..+4) */
extern int8_t road_curve_shift;

/* Отрисовка разметки и элементов трассы */
void Road_DrawDottedLines(int16_t offset);
void Road_DrawBottomGrass(uint16_t scroll_x);
void Road_UpdateTrees(void);
void Road_DrawCheckeredStrip(int16_t x);
void Road_DrawAsphaltText(int16_t x, uint16_t y, const char *word);
void Road_DrawFinishFlag(int16_t x, uint16_t y);
uint16_t Road_GetSectorBgColor(void);


#endif /* __RACE_ROAD_H */
