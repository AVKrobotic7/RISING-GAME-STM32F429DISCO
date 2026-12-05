/*
 * sound_fx.c
 *
 *  Created on: 25 лист. 2026 р.
 *      Author: Fujitsu_PC
 */
#include "cmsis_os.h"
#include "sound_fx.h"
#include "main.h"

extern I2S_HandleTypeDef hi2s2;
extern osMessageQueueId_t audioQueueHandle;

#define AUDIO_BUF_SAMPLES  2048
static int16_t audio_dma_buf[AUDIO_BUF_SAMPLES];

static volatile SoundEffect_t active_sfx = SFX_NONE;
static volatile SoundEffect_t bg_engine_sfx = SFX_NONE;
static volatile uint32_t sfx_timer = 0;
static volatile uint16_t engine_step = 8;

static uint32_t phase_lead = 0;
static uint32_t phase_bass = 0;
static uint32_t lfsr = 0xACE1u;
static int32_t lpf_1 = 0, lpf_2 = 0, lpf_3 = 0, lpf_4 = 0;

static const uint16_t melody_lead[14] = {
    778, 980, 1166, 1556, 1468, 1166, 1308, 1038, 1166, 980, 873, 1166, 1556, 1556
};
static const uint16_t melody_bass[14] = {
    389, 389, 583,  583,  490,  490,  519,  519,  389,  389, 436, 583,  778,  778
};
#define MELODY_NOTES_COUNT  14U
#define MELODY_NOTE_LEN     4200U

static inline int16_t FastNoise(void) {
    uint32_t bit = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 5)) & 1u;
    lfsr = (lfsr >> 1) | (bit << 15);
    return (int16_t)((lfsr & 0x1FFF) - 0x1000);
}

/* Заполнение половины DMA-буфера (I2S2 22.05 кГц + чистая синусоида + ФНЧ 4-го порядка) */
static void SoundFX_FillHalf(uint16_t offset) {
    static uint32_t engine_cycle_pos = 0U;
    static uint32_t engine_burst_pos = 0U;


    for (uint16_t i = 0; i < (AUDIO_BUF_SAMPLES / 2); i += 2) {
        int32_t raw_sample = 0;

        if (sfx_timer > 0) {
            sfx_timer--;
            if (sfx_timer == 0 && active_sfx != SFX_ENGINE_RACE && active_sfx != SFX_ROCKET_CRUISE) {
                active_sfx = bg_engine_sfx;
            }
        }

        switch (active_sfx) {
            case SFX_START_MELODY: {
                uint32_t total = MELODY_NOTES_COUNT * MELODY_NOTE_LEN;
                uint32_t elapsed = (total > sfx_timer) ? (total - sfx_timer) : 0;
                uint8_t idx = (uint8_t)(elapsed / MELODY_NOTE_LEN);
                if (idx >= MELODY_NOTES_COUNT) idx = MELODY_NOTES_COUNT - 1;

                uint32_t note_pos = elapsed % MELODY_NOTE_LEN;
                if (note_pos < (MELODY_NOTE_LEN - 550U)) {
                    phase_lead += melody_lead[idx];
                    phase_bass += melody_bass[idx];
                    raw_sample = ((SineWave(phase_lead) * 256) / 4800) +
                                 ((SineWave(phase_bass) * 256) / 6400);
                }
                break;
            }

            case SFX_MENU_BEEP:
                phase_lead += 2400;
                raw_sample = (SineWave(phase_lead) * 256) / 3500;
                break;

            case SFX_ENGINE_RACE: {
                /* 1. Быстрая модуляция цилиндров: 0.005 сек (110 сэмплов) ВКЛ / 0.0085 сек (188 сэмплов) ВЫКЛ */
                int32_t pulse_sample = 0;
                if (engine_cycle_pos < 110U) {
                    phase_lead += (uint32_t)(380U + engine_step * 8U);
                    phase_bass += (uint32_t)(190U + engine_step * 4U);
                    pulse_sample = ((SineWave(phase_lead) * 256) / 5200) +
                                   ((SineWave(phase_bass) * 256) / 4200);
                }

                engine_cycle_pos++;
                if (engine_cycle_pos >= 298U) {
                    engine_cycle_pos = 0U;
                }

                /* 2. Ускоренная внешняя пачка (~21 Гц): 0.02 сек (441 сэмпл) ВКЛ / 0.028 сек (617 сэмплов) ВЫКЛ */
                if (engine_burst_pos < 441U) {
                    raw_sample = pulse_sample;
                } else {
                    raw_sample = 0;
                }

                engine_burst_pos++;
                if (engine_burst_pos >= 1058U) {
                    engine_burst_pos = 0U;
                }
                break;
            }






            case SFX_WHEEL_POP: {
                /* Короткий синусоидальный хлопок отлетевших колёс (~0.18 сек) */
                phase_bass += 280U + (sfx_timer >> 3);
                int32_t env = (int32_t)(sfx_timer >> 3);
                raw_sample = ((SineWave(phase_bass) * 256) / 1000) * env / 500;
                break;
            }

            case SFX_TREE_FALL: {
                /* 1) Скрип синусоидой -> 2) 3 сек пауза -> 3) Басовый синусоидальный удар о землю */
                if (sfx_timer > 83800U) {
                    uint32_t t = 92600U - sfx_timer;
                    phase_lead += 1400U + ((t & 0x80U) ? 450U : 0U);
                    raw_sample = (SineWave(phase_lead) * 256) / 1600;
                } else if (sfx_timer > 17600U) {
                    raw_sample = 0;
                } else {
                    phase_bass += 125U + (sfx_timer >> 8);
                    int32_t env = (int32_t)(sfx_timer >> 5);
                    raw_sample = (((SineWave(phase_bass) * 256) / 1100) +
                                  ((FastNoise() * 256) / 1400)) * env / 550;
                }
                break;
            }

            case SFX_ENGINE_HISS: {
                /* Шипение задымившегося двигателя (высокочастотная синусоидальная модуляция + пар) */
                int32_t env = (sfx_timer > 26000U) ? (int32_t)((33000U - sfx_timer) >> 4)
                                                   : (int32_t)(sfx_timer >> 6);
                if (env > 400) env = 400;
                phase_lead += 5200U;
                raw_sample = (((SineWave(phase_lead) * 256) / 2800) +
                              ((FastNoise() * 256) / 1300)) * env / 400;
                break;
            }

            case SFX_FINISH_2NOTES: {
                /* Две чистые синусоидальные ноты на финише (Ми5 -> Соль5) */
                uint16_t freq = (sfx_timer > 5500U) ? 1308U : 1556U;
                uint32_t note_rem = (sfx_timer > 5500U) ? (sfx_timer - 5500U) : sfx_timer;
                if (note_rem > 600U) {
                    phase_lead += freq;
                    phase_bass += freq / 2U;
                    raw_sample = ((SineWave(phase_lead) * 256) / 2400) +
                                 ((SineWave(phase_bass) * 256) / 3400);
                }
                break;
            }

            case SFX_CRASH_BOOM: {
                /* Глубокий синусоидальный басовый взрыв + затухающий рокот */
                phase_bass += 130U + (sfx_timer >> 8);
                int32_t env = (int32_t)(sfx_timer >> 5);
                raw_sample = (((SineWave(phase_bass) * 256) / 1500) +
                              ((FastNoise() * 256) / 1100)) * env / 400;
                break;
            }

            case SFX_CHAINSAW:
                /* Синусоидальная модуляция пилы с перегазовкой */
                phase_lead += 1650U + ((sfx_timer & 0x200U) ? 650U : 0U);
                phase_bass += 825U;
                raw_sample = ((SineWave(phase_lead) * 256) / 1500) +
                             ((SineWave(phase_bass) * 256) / 2200);
                break;

            case SFX_WATER_SPLASH:
                /* Мягкий шум воды с синусоидальными переливами */
                phase_lead += 900U + (sfx_timer & 0x3FFU);
                raw_sample = ((FastNoise() * 256) / 1800) +
                             ((SineWave(phase_lead) * 256) / 3600);
                break;

            case SFX_ROCKET_LAUNCH:
            case SFX_ROCKET_CRUISE:
                /* Бархатный синусоидальный гул ракетного двигателя */
                phase_bass += 220U;
                phase_lead += 440U;
                raw_sample = ((SineWave(phase_bass) * 256) / 3800) +
                             ((SineWave(phase_lead) * 256) / 5600) +
                             ((FastNoise() * 256) / 2800);
                break;

            case SFX_SPACE_LASER:
                /* Чистый синусоидальный лазерный выстрел сверху вниз */
                phase_lead += 950U + (sfx_timer >> 1);
                raw_sample = (SineWave(phase_lead) * 256) / 1800;
                break;

            case SFX_WIN_FANFARE: {
                uint16_t freq = (sfx_timer > 15000U) ? 1166U :
                               ((sfx_timer > 7500U) ? 1468U : 1556U);
                phase_lead += freq;
                phase_bass += freq / 2U;
                raw_sample = ((SineWave(phase_lead) * 256) / 2500) +
                             ((SineWave(phase_bass) * 256) / 3500);
                break;
            }

            default:
                raw_sample = 0;
                break;
        }

        /* Фильтр низких частот 4-го порядка */
        lpf_1 = (raw_sample + lpf_1 * 3) / 4;
        lpf_2 = (lpf_1      + lpf_2 * 3) / 4;
        lpf_3 = (lpf_2      + lpf_3 * 3) / 4;
        lpf_4 = (lpf_3      + lpf_4 * 3) / 4;

        int16_t out_s = (int16_t)(lpf_4 / 256);

        audio_dma_buf[offset + i]     = out_s;
        audio_dma_buf[offset + i + 1] = out_s;
    }
}

static void SoundFX_ApplyEffect(SoundEffect_t sfx) {
    phase_lead = 0;
    phase_bass = 0;
    active_sfx = sfx;

    if (sfx == SFX_ENGINE_RACE || sfx == SFX_ROCKET_CRUISE) {
        bg_engine_sfx = sfx;
    } else if (sfx == SFX_START_MELODY || sfx == SFX_FINISH_2NOTES ||
               sfx == SFX_WIN_FANFARE || sfx == SFX_NONE) {
        bg_engine_sfx = SFX_NONE;
    }

    switch (sfx) {
        case SFX_START_MELODY:  sfx_timer = MELODY_NOTES_COUNT * MELODY_NOTE_LEN; break;
        case SFX_MENU_BEEP:     sfx_timer = 1800U;   break;
        case SFX_ENGINE_RACE:   sfx_timer = 22050U;  break;
        case SFX_ROCKET_CRUISE: sfx_timer = 22050U;  break;
        case SFX_CRASH_BOOM:    sfx_timer = 16000U;  break;
        case SFX_WHEEL_POP:     sfx_timer = 4000U;   break;
        case SFX_TREE_FALL:     sfx_timer = 92600U;  break;
        case SFX_CHAINSAW:      sfx_timer = 33000U;  break;
        case SFX_ENGINE_HISS:   sfx_timer = 33000U;  break;
        case SFX_WATER_SPLASH:  sfx_timer = 18000U;  break;
        case SFX_FINISH_2NOTES: sfx_timer = 11000U;  break;
        case SFX_ROCKET_LAUNCH: sfx_timer = 102000U; break;
        case SFX_SPACE_LASER:   sfx_timer = 3800U;   break;
        case SFX_WIN_FANFARE:   sfx_timer = 22050U;  break;
        default:                sfx_timer = 0;       break;
    }
}

void SoundFX_TaskRun(void) {
    SoundFX_ApplyEffect(SFX_START_MELODY);
    SoundFX_FillHalf(0);
    SoundFX_FillHalf(AUDIO_BUF_SAMPLES / 2);

    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t *)audio_dma_buf, AUDIO_BUF_SAMPLES);

    uint8_t cmd = 0;
    for (;;) {
        if (osMessageQueueGet(audioQueueHandle, &cmd, NULL, osWaitForever) == osOK) {
            SoundFX_ApplyEffect((SoundEffect_t)cmd);
        }
    }
}

void SoundFX_Play(SoundEffect_t sfx) {
    uint8_t cmd = (uint8_t)sfx;
    if (audioQueueHandle != NULL) {
        osMessageQueuePut(audioQueueHandle, &cmd, 0, 0);
    }
}

void SoundFX_Stop(void) {
    uint8_t cmd = (uint8_t)SFX_NONE;
    if (audioQueueHandle != NULL) {
        osMessageQueuePut(audioQueueHandle, &cmd, 0, 0);
    }
}

void SoundFX_SetEnginePitch(uint16_t speed_val) {
    engine_step = 6U + (speed_val & 0x1FU);
}

void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {
    if (hi2s->Instance == SPI2) {
        SoundFX_FillHalf(0);
    }
}

void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {
    if (hi2s->Instance == SPI2) {
        SoundFX_FillHalf(AUDIO_BUF_SAMPLES / 2);
    }
}
