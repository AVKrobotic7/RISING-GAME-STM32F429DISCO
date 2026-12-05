/*
 * racing_game.h
 *
 *  Created on: 21 лист. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef RACING_GAME_H
#define RACING_GAME_H

#include "main.h"
#include <stdint.h>

/* ========================================================================= */
/* НАСТРОЙКА КНОПОК УПРАВЛЕНИЯ (Замените пины на свои при необходимости)     */
/* По умолчанию PA0 — синяя кнопка USER на плате STM32F429I-DISCO            */
/* ========================================================================= */
#define BTN_SCREEN_PORT GPIOA
#define BTN_SCREEN_PIN  GPIO_PIN_0

/* Внешние кнопки управления машинкой в игре (активный уровень = 0 / GND) */
#define BTN_UP_PORT     GPIOA
#define BTN_UP_PIN      GPIO_PIN_1

#define BTN_DOWN_PORT   GPIOA
#define BTN_DOWN_PIN    GPIO_PIN_2

/* Функции запуска и шага игры */
void RacingGame_Init(void);
void RacingGame_LoopStep(void);

#endif /* RACING_GAME_H */
