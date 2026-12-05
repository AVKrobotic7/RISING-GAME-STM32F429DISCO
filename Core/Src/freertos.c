/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "display_task.h"
#include "racing_game.h"
#include "race_sectors.h"
#include "sound_fx.h"
#include "sd_menu.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
  uint8_t hours;
  uint8_t minutes;
  uint8_t seconds;
  uint8_t day;
  uint8_t month;
  uint16_t year;
} AppDateTime_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern RTC_HandleTypeDef hrtc;

/* Черга для безпечної передачі часу з rtcTask у displayTask */
osMessageQueueId_t rtcQueueHandle;
const osMessageQueueAttr_t rtcQueue_attributes = {
  .name = "rtcQueue"
};

/* Задача дисплея та гри (збільшений стек 4096 байт для графіки та сцен) */
osThreadId_t displayTaskHandle;
const osThreadAttr_t displayTask_attributes = {
  .name = "displayTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Задача фонового опитування RTC */
osThreadId_t rtcTaskHandle;
const osThreadAttr_t rtcTask_attributes = {
  .name = "rtcTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for audioTask */
osThreadId_t audioTaskHandle;
const osThreadAttr_t audioTask_attributes = {
  .name = "audioTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for audioQueue */
osMessageQueueId_t audioQueueHandle;
const osMessageQueueAttr_t audioQueue_attributes = {
  .name = "audioQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartDisplayTask(void *argument);
void StartRtcTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartAudioTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of audioQueue */
  audioQueueHandle = osMessageQueueNew (8, sizeof(uint8_t), &audioQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  rtcQueueHandle = osMessageQueueNew(2, sizeof(AppDateTime_t), &rtcQueue_attributes);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of audioTask */
  audioTaskHandle = osThreadNew(StartAudioTask, NULL, &audioTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  displayTaskHandle = osThreadNew(StartDisplayTask, NULL, &displayTask_attributes);
  rtcTaskHandle     = osThreadNew(StartRtcTask, NULL, &rtcTask_attributes);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartAudioTask */
/**
* @brief Function implementing the audioTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartAudioTask */
__weak void StartAudioTask(void *argument)
{
  /* USER CODE BEGIN StartAudioTask */
  SoundFX_TaskRun();
  /* USER CODE END StartAudioTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* Задача 1: Опитування апаратного RTC раз на секунду */
void StartRtcTask(void *argument)
{
  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};
  AppDateTime_t dt;

  for(;;)
  {
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) == HAL_OK) {
      HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

      dt.hours   = sTime.Hours;
      dt.minutes = sTime.Minutes;
      dt.seconds = sTime.Seconds;
      dt.day     = sDate.Date;
      dt.month   = sDate.Month;
      dt.year    = 2000 + sDate.Year;

      osMessageQueuePut(rtcQueueHandle, &dt, 0, 0);
    }
    osDelay(1000);
  }
}

/* Задача 2: Перемикання екранів по кнопці B1 (PA0) + гра + вивід RTC */
void StartDisplayTask(void *argument)
{
  uint32_t race_start_tick = 0;

  /* Выбор файла трассы с SD-карты (Default или rasing1..4.txt) */
  SDMenu_RunSelectScreen();

  Display_Init_Screen1();

  for(;;)
  {
    if (current_screen == 1) {
      /* На экране Меню: настраиваем 3 участников; когда все 3 готовы — старт 1-го заезда! */
      if (Display_Menu_ProcessButtons()) {
        active_racer_idx = 0;
        race_start_tick = osKernelGetTickCount();
        Display_Init_Screen2(NULL);
        SoundFX_Play(SFX_ENGINE_RACE);
      }
      osDelay(30);
    }
    else if (current_screen == 2) {
      /* На экране Трассы: шаг игры + таймер из выбранного файла (по умолчанию 92 сек) */
      RacingGame_LoopStep();

      uint32_t elapsed_sec = (osKernelGetTickCount() - race_start_tick) / 1000;
      if (elapsed_sec < g_level_cfg.race_time_sec) {
        uint8_t sec_left = (uint8_t)(g_level_cfg.race_time_sec - elapsed_sec);
        Display_Update_RaceHUD(sec_left,
                               racers[active_racer_idx].distance,
                               racers[active_racer_idx].crashes);
      } else {
        /* Время заезда истекло! Звук финиша (2 ноты) */
        SoundFX_Play(SFX_FINISH_2NOTES);
        osDelay(550);

        /* Переходим к следующему гонщику или на Пьедестал + Космопорт */
        if (active_racer_idx < 2) {
          active_racer_idx++;
          race_start_tick = osKernelGetTickCount();
          Display_Init_Screen2(NULL);
          SoundFX_Play(SFX_ENGINE_RACE);
        } else {
          SoundFX_Play(SFX_WIN_FANFARE);
          /* Показывает Пьедестал (5 сек или B1) -> Космопорт с выбором корабля и стартом! */
          Sector8_Podium();
          /* После улёта звездолёта возвращаемся к выбору файла трассы на SD и в меню */
          SoundFX_Play(SFX_START_MELODY);
          SDMenu_RunSelectScreen();
          Display_Init_Screen1();
        }
      }
    }
    else {
      osDelay(30);
    }
  }
}

/* USER CODE END Application */


