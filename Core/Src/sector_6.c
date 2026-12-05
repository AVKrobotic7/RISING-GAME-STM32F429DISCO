/*
 * sector_6.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */


#include "race_common.h"
#include "race_sectors.h"
#include "race_road.h"
#include "race_collisions.h"

static uint8_t s6_tree_checked = 0;

void Sector6_Step(void) {
    /* Сброс флага в начале нового заезда */
    if (current_sec_left > 25) {
        s6_tree_checked = 0;
    }

    /* 1. Выравниваем дугу обратно в ровную прямую перед финишем */
    if (road_curve_shift > 0) road_curve_shift--;
    else if (road_curve_shift < 0) road_curve_shift++;

    /* 2. Коллизия с деревом и дровосеком на прямой перед финишем (окно 18..12 сек) */
    if (!s6_tree_checked && current_sec_left <= 18 && current_sec_left >= 12) {
        s6_tree_checked = 1;
        Col_HandleFallenTree();
    }
}

