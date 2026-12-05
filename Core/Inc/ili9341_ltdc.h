/*
 * ili9341_ltdc.h
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: Fujitsu_PC
 */
#ifndef __ILI9341_LTDC_H
#define __ILI9341_LTDC_H

#include "main.h"

/* Константи роздільної здатності дисплея ILI9341 */
#define LCD_WIDTH   320
#define LCD_HEIGHT  240

#define LCD_CS_LOW()       GPIOC->BSRR = (uint32_t)GPIO_PIN_2 << 16U  // CS = 0
#define LCD_CS_HIGH()      GPIOC->BSRR = GPIO_PIN_2                  // CS = 1

#define LCD_DC_CMD()       GPIOD->BSRR = (uint32_t)GPIO_PIN_13 << 16U // D/C = 0 (Команда)
#define LCD_DC_DATA()      GPIOD->BSRR = GPIO_PIN_13                  // D/C = 1 (Дані)


/* Прототипы функций управления дисплеем */
void ILI9341_WriteCommand(uint8_t cmd);
void ILI9341_WriteData(uint8_t data);

void ILI9341_Init(void);
void ILI9341_WriteCommand(uint8_t cmd);
void ILI9341_WriteData(uint8_t data);
void ILI9341_FillScreen_DirectSPI(uint16_t color);

#endif /* __ILI9341_LTDC_H */
