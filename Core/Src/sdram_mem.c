/*
 * sdram_mem.c
 *
 *  Created on: 30 серп. 2026 р.
 *      Author: AVKrobotics
 */

#include "sdram_mem.h"
#include "string.h"

/* Зв'язуємо апаратний хендл, який CubeMX автоматично генерує у fmc.c */
extern SDRAM_HandleTypeDef hsdram2;

/**
  * @brief  ОФІЦІЙНА ПОСЛІДОВНІСТЬ ІНІЦІАЛІЗАЦІЇ КОМАНД ДЛЯ БАНКУ 2 SDRAM
  */
void SDRAM_Initialization_Sequence(void)
{
  FMC_SDRAM_CommandTypeDef command;
  __IO uint32_t tmpmrd = 0;

  __HAL_RCC_FMC_CLK_ENABLE();
  __NOP(); __NOP();

  hsdram2.Instance = FMC_SDRAM_DEVICE;

  #define FMC_COMMAND_TARGET_BANK2           ((uint32_t)0x00000020)

  command.CommandMode = 0x01;
  command.CommandTarget = FMC_COMMAND_TARGET_BANK2;
  command.AutoRefreshNumber = 1;
  command.ModeRegisterDefinition = 0;
  HAL_SDRAM_SendCommand(&hsdram2, &command, 10);
  for(volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }

  command.CommandMode = 0x02;
  command.CommandTarget = FMC_COMMAND_TARGET_BANK2;
  command.AutoRefreshNumber = 1;
  command.ModeRegisterDefinition = 0;
  HAL_SDRAM_SendCommand(&hsdram2, &command, 10);
  for(volatile uint32_t i = 0; i < 10000; i++) { __NOP(); }

  command.CommandMode = 0x03;
  command.CommandTarget = FMC_COMMAND_TARGET_BANK2;
  command.AutoRefreshNumber = 2;
  command.ModeRegisterDefinition = 0;
  HAL_SDRAM_SendCommand(&hsdram2, &command, 10);
  for(volatile uint32_t i = 0; i < 10000; i++) { __NOP(); }

  command.CommandMode = 0x04;
  command.CommandTarget = FMC_COMMAND_TARGET_BANK2;
  command.AutoRefreshNumber = 1;
  command.ModeRegisterDefinition = tmpmrd;
  HAL_SDRAM_SendCommand(&hsdram2, &command, 10);
  for(volatile uint32_t i = 0; i < 10000; i++) { __NOP(); }

  HAL_SDRAM_ProgramRefreshRate(&hsdram2, 1292);
}

/**
  * @brief  ІСПРАВЛЕНО: Функція стала миттєвою заглушкою.
  *         Конфліктні процесорні цикли переносу повністю видалено!
  */
void SDRAM_Mem_Layout_Init(void) {
    /* Робимо послідовне POST-запалювання світлодіодів */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET); // LED 3 ON
    for(volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET); // LED 4 ON
    for(volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, GPIO_PIN_SET); // LED 5 ON (Успішний вихід!)
    for(volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }
}

void SDRAM_CopyFontToRAM(void) {
    /* Більше не використовується */
}

uint32_t SDRAM_GetFreeSize(void) {
    return (8 * 1024 * 1024 - SDRAM_FRAME_SIZE);
}
