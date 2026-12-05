/*
 * begin2.c
 *
 *  Created on: 30 серп. 2026 р.
 *      Author: Fujitsu_PC
 */

#include "begin2.h"
#include "ili9341_ltdc.h"
#include "display_task.h"

void System_Hardware_Start_Sequence(void) {
    GPIO_InitTypeDef GPIO_LcdInitStruct = {0};

    __HAL_FLASH_INSTRUCTION_CACHE_ENABLE();
    __HAL_FLASH_DATA_CACHE_ENABLE();
    __HAL_FLASH_PREFETCH_BUFFER_ENABLE();
    __NOP(); __NOP();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __NOP(); __NOP();

    /* 1. ІСПРАВЛЕНО: НАЛАШТОВУЄМО ЛІНІЇ ЯК АПАРАТНИЙ SPI5 (Альтернативна функція) */
    GPIO_LcdInitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_9; // PF7=SCK, PF9=MOSI
    GPIO_LcdInitStruct.Mode = GPIO_MODE_AF_PP;        // Альтернативна функція Push-Pull
    GPIO_LcdInitStruct.Pull = GPIO_NOPULL;
    GPIO_LcdInitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_LcdInitStruct.Alternate = GPIO_AF5_SPI5;     // Маска підключення до блоку SPI5
    HAL_GPIO_Init(GPIOF, &GPIO_LcdInitStruct);

    /* Лінії керування залишаються звичайними високошвидкісними виходами */
    GPIO_LcdInitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_LcdInitStruct.Pull = GPIO_PULLUP;
    GPIO_LcdInitStruct.Pin = GPIO_PIN_13; // PD13 = D/C
    HAL_GPIO_Init(GPIOD, &GPIO_LcdInitStruct);

    GPIO_LcdInitStruct.Pin = GPIO_PIN_2;  // PC2 = CS
    HAL_GPIO_Init(GPIOC, &GPIO_LcdInitStruct);

    /* Затискаємо лінію RDX (PD12) в нуль под ревізію B-02 (режим запису) */
    GPIO_LcdInitStruct.Pin = GPIO_PIN_12;
    GPIO_LcdInitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOD, &GPIO_LcdInitStruct);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);

    /* 🚨 ІСПРАВЛЕНО: Активуємо апаратний модуль SPI5 на частоту ~6 MHz */
    __HAL_RCC_SPI5_CLK_ENABLE();
    __NOP(); __NOP();

    /* Суворе налаштування регістрів SPI5: Master, SSI/SSM, SPI Enable, Дільник 16 (0x03 << 3U)
       Частота шини APB2 = 84 МГц. 84 / 16 = ровно 5.25 МГц! */
    SPI5->CR1 = SPI_CR1_MSTR | SPI_CR1_SSI | SPI_CR1_SSM | SPI_CR1_SPE | (0x03 << 3U);

    /* Ініціалізація POST-світлодіодів */
    GPIO_LcdInitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_LcdInitStruct.Pull = GPIO_NOPULL;
    GPIO_LcdInitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_LcdInitStruct.Pin = GPIO_PIN_4; // LED 1
    HAL_GPIO_Init(GPIOB, &GPIO_LcdInitStruct);
    GPIO_LcdInitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_11 | GPIO_PIN_12; // LED 2,4,5
    HAL_GPIO_Init(GPIOC, &GPIO_LcdInitStruct);
    GPIO_LcdInitStruct.Pin = GPIO_PIN_15; // LED 3
    HAL_GPIO_Init(GPIOA, &GPIO_LcdInitStruct);
    GPIO_LcdInitStruct.Pin = GPIO_PIN_2; // LED 6
    HAL_GPIO_Init(GPIOD, &GPIO_LcdInitStruct);

    /* Вмикаємо лінійку POST-тесту */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);   // LED 1 ON
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_SET);   // LED 2 ON
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET);  // LED 3 ON
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET);  // LED 4 ON
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, GPIO_PIN_SET);  // LED 5 ON

    /* 2. Запуск конфігурації екрана через апаратний SPI5 */
    ILI9341_Init();

    /* 3. Швидкісний вивід меню безпосередньо у внутрішню пам'ять кадру скла */
    Display_Init_Screen1();

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);  // LED 6 ON (Успішний фініш!)
}
