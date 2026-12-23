// AVKrobotics - Потік апаратної обробки звуку (Projekt24)
// AVKrobotics - Потік апаратної обробки звуку (Projekt24)
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "cmsis_os2.h"
#include "st7789.h"
#include "audio_notes.h"
#include "audio_playback.h"
#include "audio_filter.h"
#include "audio_analyzer.h"
#include "audio_effects.h"  // <--- ОБОВ'ЯЗКОВО ДОДАТИ ЦЕЙ РЯДОК ТУТ!

extern uint16_t AdcRxBuffer[512 * 2];
extern uint16_t I2sTxBuffer[512 * 2];
extern osMessageQueueId_t displayQueueHandle;

extern uint8_t current_screen;
extern uint8_t grasshopper_idx;
extern uint32_t play_ptr;  // Глобальний вказівник плеєра для кнопки

// ===================================================================
// ГЛОБАЛЬНІ ЗМІННІ ДЛЯ ВСЬОГО ПРОЄКТУ (СТРОГО БЕЗ STATIC ВСЕРЕДИНІ ФУНКЦІЙ)
// ===================================================================

extern uint16_t RecordAudioBuffer[];  // Масив диктофона (96 КБ) у безпечній зоні .bss
extern uint32_t record_sample_cnt;     // Лічильник записаних семплів для екрана
//extern uint32_t record_sample_cnt;        // Рахує системний час для екрана (до 412585)
uint32_t record_sample_cnt_global = 0;     // Рахує реальні індекси масиву RAM (до 48000)


volatile uint8_t adc_dma_bank = 0;  // Атомарний маркер переривань DMA

void Start_MicAnalog_Task(void *argument) {
    extern ADC_HandleTypeDef hadc1;
    extern I2S_HandleTypeDef hi2s2;
    DisplayMsg_t msg;
    uint32_t intro_counter = 0;
    uint32_t phase_acc = 0;

    // Статичний апаратний лічильник відіграних семплів для надшвидкого темпу нот
    static uint32_t total_samples_played = 0;

    // Примусова зупинка та чистий перезапуск апаратних потоків DMA перед циклом
    HAL_ADC_Stop_DMA(&hadc1);
    HAL_I2S_DMAStop(&hi2s2);
    osDelay(10);

    // Очищаємо повний розмір масивів у байтах за допомогою sizeof (2048 байт)
    memset(AdcRxBuffer, 0, sizeof(AdcRxBuffer));
    memset(I2sTxBuffer, 0, sizeof(I2sTxBuffer));
    adc_dma_bank = 0;

    // Запускаємо Пинг-Понг автоматику DMA (довжина 512 * 2 = 1024 елементи)
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)AdcRxBuffer, 1024);
    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);

    for(;;) {
        // АНТИЗАВИСАННЯ: якщо апаратне залізо пропустило такт, програмно штовхаємо генерацію
        if (adc_dma_bank == 0 && current_screen == 0) {
            static uint32_t watchdog_cnt = 0;
            if (++watchdog_cnt > 20) {
                watchdog_cnt = 0;
                adc_dma_bank = 1;
            }
        }

        // Обробка банку пам'яті за тактом DMA
        if (adc_dma_bank != 0) {
            uint8_t bank = adc_dma_bank - 1;
            adc_dma_bank = 0;

            uint16_t *adc_src = &AdcRxBuffer[bank * 512];
            uint16_t *i2s_dst = &I2sTxBuffer[bank * 512];
            uint32_t peak_val = 0;

            // ===================================================================
            // РЕЖИМ 1: ЕКРАН 0 — НАДШВИДКА МЕЛОДІЯ (4 НОТИ ЗА 0.4 СЕК) ТА ТИША
            // ===================================================================
            if (current_screen == 0) {
                static uint8_t prev_note_idx = 0;

                // ТЕМП: кожні 4300 семплів (~100 мс) апаратно міняємо ноту
                grasshopper_idx = (total_samples_played / 4300);

                // Якщо нота змінилася, миттєво скидаємо фазу в 0 (прибирає брудний звук)
                if (grasshopper_idx != prev_note_idx) {
                    phase_acc = 0;
                    prev_note_idx = grasshopper_idx;
                }

                if (grasshopper_idx >= 4) {
                    // ПРИМУСОВО ВИМИКАЄМО ЗВУКОВИЙ ПОТІК НА РІВНІ ЗАЛІЗА
                    HAL_I2S_DMAStop(&hi2s2);

                    memset(i2s_dst, 0, 512 * sizeof(uint16_t));
                    peak_val = 0;
                    total_samples_played = 17200; // Фиксуємо фініш
                    prev_note_idx = 0; // Скидаємо для наступного кола
                }
                else {
                    // РЕЖИМ ГЕНЕРАЦІЇ ЧИСТОГО СИНУСУ ДЛЯ КУЗНЕЧИКА
                    uint32_t freq = GRASSHOPPER_MELODY[grasshopper_idx];
                    uint32_t step = (uint32_t)(((uint64_t)freq << 32) / 44117);

                    for (uint32_t i = 0; i < 256; i++) {
                        phase_acc += step;
                        uint8_t table_index = (uint8_t)(phase_acc >> 24);
                        int16_t sample = SINE_TABLE[table_index];

                        int32_t loud = (int32_t)sample << 4; // Розмах під 31 Ом
                        if (loud > 32767)  loud = 32767;
                        if (loud < -32768) loud = -32768;

                        i2s_dst[i * 2]     = (uint16_t)loud; // Лівий канал
                        i2s_dst[i * 2 + 1] = (uint16_t)loud; // Правий канал
                    }
                    peak_val = 3310;
                    total_samples_played += 256; // Накопичуємо апаратні семпли
                }

                memset(msg.spectrum_bars, 0, 5); // Очищаємо спектр для екрана 0
                msg.peak_volume = peak_val;
                msg.system_ticks = intro_counter++;
                osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
            }

            // ===================================================================
            // ===================================================================
                        // РЕЖИМ 2: ЕКРАН 1 — ЖИВИЙ МІКРОФОН З ПЕРЕДАЧЕЮ НА ЦИФРОВИЙ ФІЛЬТР
                        // ===================================================================
                        else if (current_screen == 1) {
                            if (hi2s2.State == HAL_I2S_STATE_READY) {
                                HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
                            }

                            // Повністю утримуємо лічильники диктофона в нулі, поки працює екран 1
                            total_samples_played = 0;
                            grasshopper_idx = 0;
                            record_sample_cnt = 0;
                            record_sample_cnt_global = 0;
                            play_ptr = 0;

                            uint32_t live_peak = 0; // Локальна змінна для збору амплітуди поточного банку

                            for (uint32_t i = 0; i < 256; i++) {
                                uint16_t raw_sample = adc_src[i] & 0x0FFF;
                                int16_t signed_sample = (int16_t)raw_sample - 2048;

                                int32_t amplified = (int32_t)signed_sample << 5;
                                if (amplified > 32767)  amplified = 32767;
                                if (amplified < -32768) amplified = -32768;

                                // Визначаємо реальне пікове значення звуку в банку
                                uint32_t abs_val = abs(amplified);
                                if (abs_val > live_peak) {
                                    live_peak = abs_val;
                                }

                                i2s_dst[i * 2]     = (uint16_t)amplified; // Лівий канал
                                i2s_dst[i * 2 + 1] = (uint16_t)amplified; // Правий канал
                            }

                            memset(msg.spectrum_bars, 0, 5); // Очищаємо спектр (строго 5 байт)

                            extern volatile uint8_t filter_bank_ready;
                            filter_bank_ready = bank + 1;

                            // ВИПРАВЛЕНО: Зменшуємо підсилення графічної смужки VU-Meter в 4 рази (>> 2).
                            // Тепер вона красиво реагуватиме на голос і перестане зашкалювати!
                            peak_val = live_peak >> 2;

                            msg.peak_volume = peak_val;
                            msg.system_ticks = intro_counter++;
                            osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
                        }

            // ===================================================================
                                    // РЕЖИМ 3: ЕКРАН 2 — ЦИФРОВИЙ ДИКТОФОН З 5-СЕКУНДНИМ ОЧІКУВАННЯМ
                                    // ===================================================================
                                    else if (current_screen == 2) {
                                        if (hi2s2.State == HAL_I2S_STATE_READY) {
                                            HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)I2sTxBuffer, 1024);
                                        }

                                        total_samples_played = 0;
                                        grasshopper_idx = 0;

                                        // СУБ-РЕЖИМ А: ПРИМУСОВЕ ОЧІКУВАННЯ (Пропускаємо перші 5 секунд кліппінгу кнопки)
                                        if (record_sample_cnt < 220585) {
                                            for (uint32_t i = 0; i < 256; i++) {
                                                i2s_dst[i * 2]     = 0;
                                                i2s_dst[i * 2 + 1] = 0;
                                            }
                                            record_sample_cnt += 256;
                                            record_sample_cnt_global = 0;
                                            peak_val = 0; // Шкала на нулі під час підготовки
                                        }
                                        // СУБ-РЕЖИМ Б: СТАРТ ЧИСТОГО ЗАПИСУ ФРАЗИ З НАКЛАДАННЯМ ФУНКЦІЙ 1...4
                                        else if (record_sample_cnt >= 220585 && record_sample_cnt < 397053) {
                                            if (record_sample_cnt_global == 0) {
                                                Audio_Filter_Reset(); // М'яко скидаємо ВЧ-фільтр перед початком
                                            }

                                            uint32_t record_peak = 0; // Обнуляємо локальний пік для поточного банку

                                            for (uint32_t i = 0; i < 256; i++) {
                                                uint16_t raw_sample = adc_src[i] & 0x0FFF;
                                                int16_t signed_sample = (int16_t)raw_sample - 2048;

                                                int16_t processed_sample = signed_sample;

                                                // -----------------------------------------------------------
                                                // ФУНКЦІЯ 3: COLEMAN HIGH-PASS FILTER (ВЧ ФІЛЬТР КОЛМАНА)
                                                // -----------------------------------------------------------
                                                if (active_effects_mask & FX_COLEMAN_HPF) {
                                                    processed_sample = FX3_Coleman_HPF(processed_sample);
                                                } else {
                                                    // Якщо галочка №3 не стоїть, працює ваш базовий фільтр
                                                    processed_sample = Audio_Filter_Apply(processed_sample);
                                                }

                                                // -----------------------------------------------------------
                                                // ФУНКЦІЯ 4: SLEW RATE LIMITER (ОБМЕЖУВАЧ ШВИДКОСТІ НАРОСТАННЯ)
                                                // -----------------------------------------------------------
                                                static int16_t prev_filtered_sample = 0;
                                                if (active_effects_mask & FX_SLEW_LIMITER) {
                                                    processed_sample = FX4_Slew_Rate_Limiter(processed_sample, prev_filtered_sample);
                                                    prev_filtered_sample = processed_sample;
                                                }

                                                // -----------------------------------------------------------
                                                // ФУНКЦІЯ 1: ADPCM COMPRESSION (АДАПТИВНЕ СТИСНЕННЯ НА ЛЕТУ)
                                                // -----------------------------------------------------------
                                                if (active_effects_mask & FX_ADPCM) {
                                                    // Емулюємо проходження через кодер і декодер для оцінки якості
                                                    int16_t encoded = FX1_ADPCM_Process(processed_sample, 0); // Кодер
                                                    processed_sample = FX1_ADPCM_Process(encoded, 1);        // Декодер
                                                }

                                                // Визначаємо максимальний рівень сигналу мікрофона для VU-Meter
                                                uint32_t abs_val = abs(processed_sample);
                                                if (abs_val > record_peak) {
                                                    record_peak = abs_val;
                                                }

                                                // Запис у кільцевий буфер з базовою децимацією (кожен 4-й відлік)
                                                if ((i % 4) == 0) {
                                                    if (record_sample_cnt_global < 48000) {
                                                        RecordAudioBuffer[record_sample_cnt_global++] = (uint16_t)processed_sample;
                                                    }
                                                }

                                                // Під час запису в навушниках утримується тиша
                                                i2s_dst[i * 2]     = 0;
                                                i2s_dst[i * 2 + 1] = 0;
                                            }
                                            record_sample_cnt += 256;
                                            peak_val = record_peak; // ВИПРАВЛЕНО: Рівень смужки динамічно росте від сили голосу
                                        }
                                        // СУБ-РЕЖИМ В: БЕЗПЕРЕРВНИЙ ПОВТОР З АДАПТИВНИМ ДУБЛЮВАННЯМ (ФУНКЦІЇ 5, 6, 7, 8)
                                        else {
                                            // Виклик оновленого плеєра, який сам обробляє галочки 5, 6, 7, 8
                                            Playback_With_Slowing_And_Approximation(i2s_dst);

                                            // Розрахунок динамічного піку для VU-Meter під час відтворення звуку з пам'яті
                                            uint32_t playback_peak = 0;
                                            for (uint32_t i = 0; i < 256; i++) {
                                                uint32_t abs_val = abs((int16_t)i2s_dst[i * 2]);
                                                if (abs_val > playback_peak) {
                                                    playback_peak = abs_val;
                                                }
                                            }

                                            extern volatile uint8_t filter_bank_ready;
                                            filter_bank_ready = bank + 1;
                                            peak_val = playback_peak; // ВИПРАВЛЕНО: Смужка рухається в такт відтворюваному звуку
                                        }

                                        memset(msg.spectrum_bars, 0, 5); // Очищаємо спектр для екрана 2
                                        msg.peak_volume = peak_val;
                                        msg.system_ticks = intro_counter++;
                                        osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
                                    }
                        // ===================================================================
                        // РЕЖИМ 4: ЕКРАН 3 — ЖИВИЙ МІКРОФОН + АНАЛІЗАТОР СПЕКТРА НА 5 СМУГ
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
                                uint16_t raw_sample = adc_src[i] & 0x0FFF;
                                int16_t signed_sample = (int16_t)raw_sample - 2048;

                                int32_t amplified = (int32_t)signed_sample << 5;
                                if (amplified > 32767)  amplified = 32767;
                                if (amplified < -32768) amplified = -32768;

                                // -----------------------------------------------------------
                                // ФУНКЦІЯ 2: WHOLE NUMBERS (Q16 MATH FOR PLAYBACK/GENERATION)
                                // Застосовується до живого тракту, якщо активована галочка №2
                                // -----------------------------------------------------------
                                if (active_effects_mask & FX_Q16_MATH) {
                                    // Пряме апаратне загрублення розрядності без інтерполяції для знищення свисту 2 кГц
                                    amplified = (amplified >> 4) << 4;
                                }

                                i2s_dst[i * 2]     = (uint16_t)amplified;
                                i2s_dst[i * 2 + 1] = (uint16_t)amplified;
                            }

                            // Виклик швидкого цілочисельного аналізатора Герцеля
                            extern void Calculate_Spectrum_5Bins(const uint16_t *adc_samples, uint8_t *bars_out);
                            Calculate_Spectrum_5Bins(adc_src, msg.spectrum_bars);

                            extern volatile uint8_t filter_bank_ready;
                            filter_bank_ready = bank + 1;
                            peak_val = 3310;

                            msg.peak_volume = peak_val;
                            msg.system_ticks = intro_counter++;
                            osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
                        }

                    } // Закриває блок if (adc_dma_bank != 0)

                    // КРИТИЧНО: Даємо FreeRTOS стабільно перемикати контекст задач
                    osDelay(1);
                } // Закриває зациклення for(;;)
            } // Закриває функцію Start_MicAnalog_Task

/* =================================================================== */
/* АПАРАТНІ КОЛБЕКИ ПЕРЕРИВАНЬ DMA ДЛЯ ADC1 (ПИНГ-ПОНГ АВТОМАТИКА)     */
/* =================================================================== */
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) {
    if (hadc->Instance == ADC1) {
        adc_dma_bank = 1; // Перша половина буфера готова (банку 0)
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
    if (hadc->Instance == ADC1) {
        adc_dma_bank = 2; // Друга половина буфера готова (банку 1)
    }
}
