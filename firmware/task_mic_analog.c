// AVKrobotics - Потік апаратної обробки звуку (Projekt24)
// AVKrobotics - Потік апаратної обробки звуку (Projekt24)
/*
 * Core/Src/task_mic_analog.c — ЧАСТИНА 1 із 2
 * Версія під автозгенерований htim3 з STM32CubeMX (44.1 кГц, I2S CPOL_LOW, без гонки буферів)
 */

#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "cmsis_os2.h"
#include "tim.h"
#include "adc.h"
#include "i2s.h"
#include "st7789.h"
#include "audio_notes.h"
#include "audio_playback.h"
#include "audio_filter.h"
#include "audio_analyzer.h"
#include "audio_effects.h"

extern uint16_t AdcRxBuffer[512 * 2];
extern uint16_t I2sTxBuffer[512 * 2];
extern osMessageQueueId_t displayQueueHandle;

extern uint8_t current_screen;
extern uint8_t grasshopper_idx;
extern uint32_t play_ptr;

extern uint16_t RecordAudioBuffer[];
extern uint32_t record_sample_cnt;
uint32_t record_sample_cnt_global = 0;

volatile uint8_t adc_dma_bank = 0;

// Стан фазонеперервного ФВЧ (видаляє постійну складову MAX4466 без клацань)
static int32_t dc_x1 = 0, dc_y1 = 0;

// Стан смугового IIR фільтра (200 Гц - 3500 Гц, Q15)
static const int32_t b0 = 762, b1 = 0, b2 = -762;
static const int32_t a1 = -31720, a2 = 15380;
static int32_t fx1 = 0, fx2 = 0, fy1 = 0, fy2 = 0;

static inline int16_t Process_Clean_Voice_Sample(uint16_t raw_adc) {
    // 1. Центрування 12-біт АЦП та ФВЧ придушення DC-зміщення
    int32_t in = (int32_t)(raw_adc & 0x0FFF) - 2048;
    int32_t clean_ac = ((dc_y1 * 250) >> 8) + (in - dc_x1);
    dc_x1 = in;
    dc_y1 = clean_ac;

    // 2. Чисте підсилення x6 (без перевантаження MAX98357A)
    int32_t amp = clean_ac * 6;
    if (amp > 30000)  amp = 30000;
    if (amp < -30000) amp = -30000;

    // 3. Смуговий IIR-фільтр (200 Гц - 3500 Гц) для кришталево чистої мови
    int32_t x0 = amp;
    int32_t y0 = (b0 * x0 + b1 * fx1 + b2 * fx2 - a1 * fy1 - a2 * fy2) >> 15;
    fx2 = fx1; fx1 = x0;
    fy2 = fy1; fy1 = y0;

    // Підсилення після смугового фільтра
    y0 *= 3;
    if (y0 > 32000)  y0 = 32000;
    if (y0 < -32000) y0 = -32000;

    return (int16_t)y0;
}

void Start_MicAnalog_Task(void *argument) {
    (void)argument;
    DisplayMsg_t msg;
    uint32_t intro_counter = 0;
    uint32_t phase_acc = 0;
    static uint32_t total_samples_played = 0;

    HAL_TIM_Base_Stop(&htim3);
    HAL_ADC_Stop_DMA(&hadc1);
    HAL_I2S_DMAStop(&hi2s2);
    osDelay(10);

    memset(AdcRxBuffer, 0, sizeof(AdcRxBuffer));
    memset(I2sTxBuffer, 0, sizeof(I2sTxBuffer));
    adc_dma_bank = 0;

    // Запускаємо DMA АЦП (512 семплів = 256 на половину), I2S DMA та автозгенерований таймер TIM3 (44.1 кГц)
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)AdcRxBuffer, 512);
    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
    HAL_TIM_Base_Start(&htim3);

    for (;;) {
        if (adc_dma_bank != 0) {
            uint8_t bank = adc_dma_bank - 1;
            adc_dma_bank = 0;

            // 256 моно-семплів АЦП = 256 стерео-семплів (512 слів) I2S
            uint16_t *adc_src = &AdcRxBuffer[bank * 256];
            uint16_t *i2s_dst = &I2sTxBuffer[bank * 512];
            uint32_t peak_val = 0;

            // ===================================================================
            // ЕКРАН 0: СТАРТОВА МЕЛОДІЯ ТА МЕНЮ ЕФЕКТІВ
            // ===================================================================
            if (current_screen == 0) {
                static uint8_t prev_note_idx = 0;
                grasshopper_idx = (total_samples_played / 4300);

                if (grasshopper_idx != prev_note_idx) {
                    phase_acc = 0;
                    prev_note_idx = grasshopper_idx;
                }

                if (grasshopper_idx >= 4) {
                    HAL_I2S_DMAStop(&hi2s2);
                    memset(i2s_dst, 0, 512 * sizeof(uint16_t));
                    peak_val = 0;
                    total_samples_played = 17200;
                    prev_note_idx = 0;
                } else {
                    uint32_t freq = GRASSHOPPER_MELODY[grasshopper_idx];
                    uint32_t step = (uint32_t)(((uint64_t)freq << 32) / 44117);

                    for (uint32_t i = 0; i < 256; i++) {
                        phase_acc += step;
                        uint8_t table_index = (uint8_t)(phase_acc >> 24);
                        int16_t sample = SINE_TABLE[table_index];

                        int32_t loud = (int32_t)sample << 2;
                        i2s_dst[i * 2]     = (uint16_t)loud;
                        i2s_dst[i * 2 + 1] = (uint16_t)loud;
                    }
                    peak_val = 1500;
                    total_samples_played += 256;
                }

                memset(msg.spectrum_bars, 0, 5);
                msg.peak_volume = peak_val;
                msg.system_ticks = intro_counter++;
                osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
            }

            // ===================================================================
            // ЕКРАН 1: ЖИВИЙ МІКРОФОН (ЧИСТИЙ ТРАКТ 44.1 кГц БЕЗ ГОНКИ БУФЕРІВ)
            // ===================================================================
            else if (current_screen == 1) {
                if (hi2s2.State == HAL_I2S_STATE_READY) {
                    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
                }

                total_samples_played = 0;
                grasshopper_idx = 0;
                record_sample_cnt = 0;
                record_sample_cnt_global = 0;
                play_ptr = 0;

                uint32_t live_peak = 0;

                for (uint32_t i = 0; i < 256; i++) {
                    int16_t clean_pcm = Process_Clean_Voice_Sample(adc_src[i]);

                    uint32_t abs_val = (uint32_t)abs(clean_pcm);
                    if (abs_val > live_peak) live_peak = abs_val;

                    i2s_dst[i * 2]     = (uint16_t)clean_pcm;
                    i2s_dst[i * 2 + 1] = (uint16_t)clean_pcm;
                }

                memset(msg.spectrum_bars, 0, 5);
                msg.peak_volume = live_peak >> 3;
                msg.system_ticks = intro_counter++;
                osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
            }
/* --- КІНЕЦЬ ЧАСТИНИ 1 із 2 (Далі вставте Частину 2) --- */
            /* --- ПОЧАТОК ЧАСТИНИ 2 із 2 (Вставити одразу після Частини 1) --- */

                        // ===================================================================
                        // ЕКРАН 2: ДИКТОФОН У RAM (96 КБ) + ЕФЕКТИ 1..8
                        // ===================================================================
                        else if (current_screen == 2) {
                            if (hi2s2.State == HAL_I2S_STATE_READY) {
                                HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
                            }

                            total_samples_played = 0;
                            grasshopper_idx = 0;

                            if (record_sample_cnt < 220585) {
                                memset(i2s_dst, 0, 512 * sizeof(uint16_t));
                                record_sample_cnt += 256;
                                record_sample_cnt_global = 0;
                                peak_val = 0;
                            }
                            else if (record_sample_cnt >= 220585 && record_sample_cnt < 397053) {
                                if (record_sample_cnt_global == 0) {
                                    Audio_Filter_Reset();
                                }

                                uint32_t record_peak = 0;

                                for (uint32_t i = 0; i < 256; i++) {
                                    int16_t signed_sample = (int16_t)(adc_src[i] & 0x0FFF) - 2048;
                                    int16_t processed_sample = signed_sample;

                                    if (active_effects_mask & FX_COLEMAN_HPF) {
                                        processed_sample = FX3_Coleman_HPF(processed_sample);
                                    } else {
                                        processed_sample = Audio_Filter_Apply(processed_sample);
                                    }

                                    static int16_t prev_filtered_sample = 0;
                                    if (active_effects_mask & FX_SLEW_LIMITER) {
                                        processed_sample = FX4_Slew_Rate_Limiter(processed_sample, prev_filtered_sample);
                                        prev_filtered_sample = processed_sample;
                                    }

                                    uint32_t abs_val = (uint32_t)abs(processed_sample);
                                    if (abs_val > record_peak) record_peak = abs_val;

                                    if ((i % 4) == 0) {
                                        if (record_sample_cnt_global < 48000) {
                                            RecordAudioBuffer[record_sample_cnt_global++] = (uint16_t)processed_sample;
                                        }
                                    }

                                    i2s_dst[i * 2]     = 0;
                                    i2s_dst[i * 2 + 1] = 0;
                                }
                                record_sample_cnt += 256;
                                peak_val = record_peak >> 3;
                            }
                            else {
                                Playback_With_Slowing_And_Approximation(i2s_dst);

                                uint32_t playback_peak = 0;
                                for (uint32_t i = 0; i < 256; i++) {
                                    uint32_t abs_val = (uint32_t)abs((int16_t)i2s_dst[i * 2]);
                                    if (abs_val > playback_peak) playback_peak = abs_val;
                                }
                                peak_val = playback_peak >> 3;
                            }

                            memset(msg.spectrum_bars, 0, 5);
                            msg.peak_volume = peak_val;
                            msg.system_ticks = intro_counter++;
                            osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
                        }

                        // ===================================================================
                        // ЕКРАН 3: ЖИВИЙ МІКРОФОН + АНАЛІЗАТОР СПЕКТРА 5 СМУГ
                        // ===================================================================
                        else {
                            if (hi2s2.State == HAL_I2S_STATE_READY) {
                                HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
                            }

                            total_samples_played = 0;
                            grasshopper_idx = 0;
                            record_sample_cnt = 0;
                            record_sample_cnt_global = 0;
                            play_ptr = 0;

                            for (uint32_t i = 0; i < 256; i++) {
                                int16_t clean_pcm = Process_Clean_Voice_Sample(adc_src[i]);

                                if (active_effects_mask & FX_Q16_MATH) {
                                    clean_pcm = (clean_pcm >> 4) << 4;
                                }

                                i2s_dst[i * 2]     = (uint16_t)clean_pcm;
                                i2s_dst[i * 2 + 1] = (uint16_t)clean_pcm;
                            }

                            Calculate_Spectrum_5Bins(adc_src, msg.spectrum_bars);
                            msg.peak_volume = 1500;
                            msg.system_ticks = intro_counter++;
                            osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
                        }
                    }

                    osDelay(1);
                }
            }

            void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) {
                if (hadc->Instance == ADC1) {
                    adc_dma_bank = 1;
                }
            }

            void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
                if (hadc->Instance == ADC1) {
                    adc_dma_bank = 2;
                }
            }
