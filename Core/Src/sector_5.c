/*
 * sector_5.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#include "race_common.h"
#include "race_sectors.h"
#include "race_road.h"
#include "race_objects.h"
#include "race_collisions.h"

static uint8_t s5_drift_div = 0;
static uint8_t s5_wheels_checked = 0;

void Sector5_Step(void) {
    /* Сброс флага в начале нового заезда */
    if (current_sec_left > 31) {
        s5_wheels_checked = 0;
    }

    /* 1. Дуговой поворот вправо-вниз (S-образная связка после Сектора 4) */
    if (road_curve_shift < 4) road_curve_shift++;

    s5_drift_div++;
    if (s5_drift_div >= 5) {
        s5_drift_div = 0;
        if (car_y < LOGICAL_H - 9) {
            Obj_DrawPlayerCar(car_y, COLOR_ROAD);
            car_y++;
            prev_car_y = car_y;
        }
    }

    /* 2. Дополнительная коллизия 5-го сектора (окно 28..22 сек) для 1-GENA (0) и 4-JONE BOY (3) */
    uint8_t cid = racers[active_racer_idx].car_idx;
    if ((cid == 0 || cid == 3) && !s5_wheels_checked &&
        current_sec_left <= 28 && current_sec_left >= 22) {
        s5_wheels_checked = 1;
        Col_HandleAllFourWheelsLost();
    }
}

