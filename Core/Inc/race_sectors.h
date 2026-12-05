/*
 * race_sectors.h
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __RACE_SECTORS_H
#define __RACE_SECTORS_H

#include "race_common.h"

/* Сброс состояния всех секторов перед стартом заезда */
void Sectors_ResetAll(void);

/* Шаг отрисовки и логики каждого из 8 секторов */
void Sector1_Step(void); /* Прямая старт + надпись START */
void Sector2_Step(void); /* Влево круг дугой вниз       */
void Sector3_Step(void); /* Вправо круг дугой           */
void Sector4_Step(void); /* Влево круг дугой вверх      */
void Sector5_Step(void); /* Вправо круг дугой вниз      */
void Sector6_Step(void); /* Прямая скоростная           */
void Sector7_Step(void); /* Прямая финиш + флаг FINISH  */
void Sector8_Podium(void); /* Пьедестал славы (3 ступени) */

#endif /* __RACE_SECTORS_H */
