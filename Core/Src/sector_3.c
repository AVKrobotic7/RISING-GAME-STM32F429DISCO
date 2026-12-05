/*
 * sector_3.c
 *
 *  Created on: 22 лист. 2026 р.
 *      AVKrobotics
 */

#include "race_common.h"
#include "race_sectors.h"
#include "race_road.h"
#include "race_collisions.h"

static uint8_t s3_rain_checked = 0;

void Sector3_Step(void) {
    road_curve_shift = 0;

    /* Сброс флага в начале нового заезда */
    if (current_sec_left > 62) {
        s3_rain_checked = 0;
    }

    uint8_t cid = racers[active_racer_idx].car_idx;

    /* Срабатывает для 3-SASHA (2) и 6-D'LAMUR (5) в окне 58..52 сек */
    if ((cid == 2 || cid == 5) && !s3_rain_checked && current_sec_left <= 58 && current_sec_left >= 52) {
        s3_rain_checked = 1;
        Col_HandleFloodPuddle();
    }
}


