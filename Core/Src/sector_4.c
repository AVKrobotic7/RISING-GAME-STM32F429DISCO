/*
 * sector_4.c
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */
#include "race_common.h"
#include "race_sectors.h"
#include "race_road.h"
#include "race_objects.h"
#include "race_collisions.h"

static uint8_t s4_drift_div = 0;
static uint8_t s4_overheat_checked = 0;

void Sector4_Step(void) {
    /* Сброс флага в начале нового заезда */
    if (current_sec_left > 44) {
        s4_overheat_checked = 0;
    }

    /* 1. Дуговой поворот влево-вверх */
    if (road_curve_shift > -4) road_curve_shift--;

    s4_drift_div++;
    if (s4_drift_div >= 5) {
        s4_drift_div = 0;
        if (car_y > 3) {
            Obj_DrawPlayerCar(car_y, COLOR_ROAD);
            car_y--;
            prev_car_y = car_y;
        }
    }

    /* 2. Уникальная коллизия 4-го сектора (окно 40..34 сек) для 2-ALEXEY (1), 5-HO CHE MIN (4), 7-TOLIK (6) */
    uint8_t cid = racers[active_racer_idx].car_idx;
    if ((cid == 1 || cid == 4 || cid == 6) && !s4_overheat_checked &&
        current_sec_left <= 40 && current_sec_left >= 34) {
        s4_overheat_checked = 1;
        Col_HandleEngineOverheat();
    }
}
