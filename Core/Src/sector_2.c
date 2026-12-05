/*
 * sector_2.c
 *
 *  Created on: 22 лист. 2026 р.
 *     Author: AVKrobotics
 */

#include "race_common.h"
#include "race_sectors.h"
#include "race_road.h"
#include "race_collisions.h"

static uint8_t s2_tree_checked = 0;

void Sector2_Step(void) {
    road_curve_shift = 0;

    /* Сброс флага в начале нового заезда */
    if (current_sec_left > 80) {
        s2_tree_checked = 0;
    }

    uint8_t cid = racers[active_racer_idx].car_idx;

    /* Срабатывает для 1-GENA (0) и 4-JONE BOY (3) в окне 76..70 сек (не пропустится даже после аварии!) */
    if ((cid == 0 || cid == 3) && !s2_tree_checked && current_sec_left <= 76 && current_sec_left >= 70) {
        s2_tree_checked = 1;
        Col_HandleFallenTree();
    }
}


