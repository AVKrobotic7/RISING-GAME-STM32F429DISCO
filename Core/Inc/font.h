/*
 * font.h
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: Fujitsu_PC
 */
#ifndef __FONT_H
#define __FONT_H

#include <stdint.h>

/* Офіційний апаратний тип структури шрифтів для чистих ядер */
typedef struct {
    const uint8_t *data; /* Покажчик на масив у FLASH пам'яті */
    uint8_t width;       /* Ширина символу */
    uint8_t height;      /* Висота символу */
} Font_t;

typedef struct _tFont
{
  const uint16_t *table;
  uint16_t Width;
  uint16_t Height;

} sFONT;

/* Робимо глобальну структуру видимою для display_task.c */
extern const Font_t Font_8x12;
//extern const Font_t Font_12x12;
extern sFONT Font16x24;
extern sFONT Font12x12;

#endif /* __FONT_H */
