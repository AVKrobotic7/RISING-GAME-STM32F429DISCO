/*
 * race_common.h
 *
 *  Created on: 22 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __RACE_COMMON_H
#define __RACE_COMMON_H

#include "main.h"
#include "display_task.h"

/* Управление линиями CS и DC дисплея ILI9341 (STM32F429I-DISC1) */
#ifndef LCD_CS_LOW
#define LCD_CS_LOW()    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET)
#define LCD_CS_HIGH()   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET)
#define LCD_DC_DATA()   HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET)
#endif

extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);


/* Геометрия экрана и игровой дороги */
#define SCREEN_W          320
#define SCREEN_H          240
#define LOGICAL_W         80
#define LOGICAL_H         35
#define SCALE_X           4
#define SCALE_Y           4
#define GAME_OFFSET_Y     68

/* Палитра трассы */
#define COLOR_BG_OUTSIDE  0x001F  /* Синий фон                      */
#define COLOR_ROAD        0x3186  /* Тёмно-серый асфальт            */
#define COLOR_CAR         0xF800  /* Красный                        */
#define COLOR_WHEEL       0x0000  /* Чёрный                         */
#define COLOR_LINE        0xFFE0  /* Жёлтая разметка (2 линии)      */
#define COLOR_DEBRIS      0xFFFF  /* Искры взрыва                   */

/* Кнопки управления болидом (вверх / вниз) */
#define BTN_UP_PORT       GPIOA
#define BTN_UP_PIN        GPIO_PIN_1
#define BTN_DOWN_PORT     GPIOA
#define BTN_DOWN_PIN      GPIO_PIN_2

/* Размеры спрайтов на трассе */
#define PLAYER_CAR_W      51
#define PLAYER_CAR_H      28
#define RIVAL_W           51
#define RIVAL_H           19
#define BARREL_W          17
#define BARREL_H          22
#define EXP_W             48
#define EXP_H             42

/* 3 равные полосы движения */
#define LANE_1_Y          81
#define LANE_2_Y          129
#define LANE_3_Y          176

/* Скорости объектов */
#define BARREL_SPEED      4
#define RIVAL_SPEED       3
#define TREE_SPEED        2

/* Шахматная разметка старта/финиша */
#define CHECKER_SIZE      10
#define CHECKER_COLS      2
#define CHECKER_W         (CHECKER_SIZE * CHECKER_COLS)

/* Общее состояние заезда (доступно всем модулям) */
extern int16_t car_x;
extern int16_t car_y;
extern int16_t prev_car_y;

extern int16_t barrel_x;
extern int16_t barrel_y;

extern int16_t rival_x;
extern uint16_t rival_y;
extern uint8_t rival_exploding;
extern uint8_t rival_exp_step;
extern int16_t exp_pos_x;
extern int16_t exp_pos_y;

extern int16_t road_offset;
extern int16_t start_line_x;
extern int16_t finish_line_x;
extern uint16_t grass_scroll_x;
extern int16_t tree_x[4];


extern int16_t prev_gas_x;
extern int16_t prev_gas_y;
extern int16_t prev_rival_gas_x;
extern int16_t prev_rival_gas_y;
extern uint8_t overheat_checked;

/* Базовые функции SPI5 */
void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void Draw_SinglePixel_SPI5(int16_t x, int16_t y, uint16_t color);
void Draw_GameRect(int16_t lx, int16_t ly, int16_t lw, int16_t lh, uint16_t color);

#endif /* __RACE_COMMON_H */
