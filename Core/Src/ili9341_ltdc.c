/*
 * ili9341_ltdc.c
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: Fujitsu_PC
 */

/*
 * ili9341_ltdc.c
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: Fujitsu_PC
 */

#include "ili9341_ltdc.h"
#include "main.h"


/* АПАРАТНИЙ ВИСТРІЛ БАЙТА ЧЕРЕЗ РЕГІСТРИ SPI5 */
static inline void SendByte_HardwareSPI5(uint8_t byte) {
    SPI5->DR = byte;
    while (!(SPI5->SR & SPI_SR_TXE));
}

void ILI9341_WriteCommand(uint8_t cmd) {
    LCD_DC_CMD();
    LCD_CS_LOW();
    SendByte_HardwareSPI5(cmd);
    while (SPI5->SR & SPI_SR_BSY); // Чекаємо повного виходу байта з шини
    LCD_CS_HIGH();
}

void ILI9341_WriteData(uint8_t data) {
    LCD_DC_DATA();
    LCD_CS_LOW();
    SendByte_HardwareSPI5(data);
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void ILI9341_Init(void) {
    /* Апаратне скидання екрана по лінії PA7 */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
    for(volatile uint32_t i = 0; i < 500000; i++) { __NOP(); }
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
    for(volatile uint32_t i = 0; i < 500000; i++) { __NOP(); }

    ILI9341_WriteCommand(0x01); // Software Reset
    for(volatile uint32_t i = 0; i < 1500000; i++) { __NOP(); }

    ILI9341_WriteCommand(0x3A); // Pixel Format Set
    ILI9341_WriteData(0x55);    // 16-bit RGB565

    ILI9341_WriteCommand(0x36); // Memory Access Control
    //ILI9341_WriteData(0x48);    // Стандартний портретний режим внутрішньої пам'яті екрана
    ILI9341_WriteData(0x28);    // Альбомный режим 320x240 (MV=1, BGR=1)

    ILI9341_WriteCommand(0x11); // Sleep Out
    for(volatile uint32_t i = 0; i < 1500000; i++) { __NOP(); }

    ILI9341_WriteCommand(0x29); // Display ON
    for(volatile uint32_t i = 0; i < 500000; i++) { __NOP(); }
}
