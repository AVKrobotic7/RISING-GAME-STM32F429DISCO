/*
 * display_task.h
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: AVKrobotics
 */
#ifndef __DISPLAY_TASK_H
#define __DISPLAY_TASK_H

#include "main.h"

/* Палитра цветов RGB565 */
#define RGB_BLACK       0x0000
#define RGB_WHITE       0xFFFF
#define RGB_BLUE        0x031F
#define RGB_GREEN       0x05E0
#define RGB_RED         0xF800
#define RGB_YELLOW      0xFFE0
#define RGB_DARK_GREY   0x18C3
#define RGB_LIGHT_GREY  0xC618

/* Физические параметры дисплея (Альбомный режим 320x240) */
#define LCD_WIDTH       320
#define LCD_HEIGHT      240

/* Макрос прямого вывода байта в SPI5 */
#define SendByte_HardwareSPI5(byte) do {               \
    SPI5->DR = (byte);                                 \
    while (!(SPI5->SR & SPI_SR_TXE));                  \
} while(0)

/* Структура данных одного участника гонки */
typedef struct {
    uint8_t player_idx;   /* Индекс имени (0..6) */
    uint8_t car_idx;      /* Индекс машины (0..2) */
    uint16_t distance;    /* Пройденная дистанция */
    uint8_t crashes;      /* Количество потерянных машин */
} RacerEntry_t;

/* Глобальные переменные состояния экрана и участников */
extern uint8_t current_screen;
extern RacerEntry_t racers[3];
extern uint8_t active_racer_idx;
extern const char * const player_names[7];
extern uint8_t current_sec_left;


/* Прототипы функций */
void Display_Init_Screen1(void);
uint8_t Display_Menu_ProcessButtons(void);
void Display_Init_Screen2(const char *file_data);
void Display_Update_RaceHUD(uint8_t sec_left, uint16_t dist, uint8_t crashes);
void Display_Init_Screen3_Podium(void);

#endif /* __DISPLAY_TASK_H */
