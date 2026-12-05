/*
 * sdram_mem.h
 *
 *  Created on: 30 серп. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef __SDRAM_MEM_H
#define __SDRAM_MEM_H

#include "main.h"
#include "font.h"

/* Зберігаємо хендл для Банку 2 видимим для main.c та fmc.c */
extern SDRAM_HandleTypeDef hsdram2;

/* ========================================================================= */
/*                   КАРТА ПАМ'ЯТІ SDRAM БАНКУ 2 (Частота 84 МГц)            */
/* ========================================================================= */
/* Стартова адреса Банку 2 SDRAM: 0xD0000000                                 */
/* Діапазон адрес: 0xD0000000 - 0xD07FFFFF                                   */
/* ========================================================================= */

/* 1. Блок Кадрового Буфера (Відеопам'ять LTDC Layer 0) */
#define SDRAM_LCD_FRAME_BUFFER  ((uint32_t)0xD0000000)
#define SDRAM_FRAME_SIZE        ((uint32_t)(240 * 320 * 2)) /* 153 600 байт (0x25800) */

/* 2. Блок Шрифтів у RAM (Сюди копіюємо таблицю символів Font_8x12 з Flash) */
#define SDRAM_FONT_TABLE_ADDR   ((uint32_t)0xD0025800)
#define SDRAM_FONT_SIZE         ((uint32_t)(96 * 12))      /* 1152 байт (0x480) */

/* 3. Старт Вільної Купи / Стек Потоків (Користувацька область) */
#define SDRAM_FREE_HEAP_ADDR    ((uint32_t)0xD0025C80)

/* ========================================================================= */
/* ПРОТОТИПИ ФУНКЦІЙ КЕРУВАННЯ ТА РОЗПОДІЛУ SDRAM                            */
/* ========================================================================= */
void SDRAM_Initialization_Sequence(void);
void SDRAM_Mem_Layout_Init(void);
void SDRAM_CopyFontToRAM(void);
uint32_t SDRAM_GetFreeSize(void);

#endif /* __SDRAM_MEM_H */
