/*
 * task_audio_filter.c
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */

#include "main.h"
#include "cmsis_os2.h"
#include <stdlib.h>

extern uint16_t AdcRxBuffer[512 * 2];
extern uint16_t I2sTxBuffer[512 * 2];
extern osMessageQueueId_t displayQueueHandle;
extern uint8_t current_screen;

// Дескриптор нової задачі фільтрації
osThreadId_t vAudioFilterTaskHandle = NULL;
// Прапор синхронізації між ADC та Фільтром
volatile uint8_t filter_bank_ready = 0;

// Коефіцієнти смугового IIR фільтра (200 Гц - 3500 Гц при 44.1 кГц дискретизації)
// Переведені в цілі числа (Q15 формат) для максимальної швидкості
static const int32_t b0 = 762,  b1 = 0, b2 = -762;
static const int32_t a1 = -31720, a2 = 15380;

// Окремі структури пам'яті фільтра для лівого і правого каналів
static int32_t x1_L = 0, x2_L = 0, y1_L = 0, y2_L = 0;
static int32_t x1_R = 0, x2_R = 0, y1_R = 0, y2_R = 0;

// Функція обробки одного аудіо-відліку
static inline int16_t Apply_Audio_Filter(int16_t input, uint8_t is_right_channel) {
    int32_t x0 = input;
    int32_t y0;

    if (!is_right_channel) {
        y0 = (b0*x0 + b1*x1_L + b2*x2_L - a1*y1_L - a2*y2_L) >> 15;
        x2_L = x1_L; x1_L = x0; y2_L = y1_L; y1_L = y0;
    } else {
        y0 = (b0*x0 + b1*x1_R + b2*x2_R - a1*y1_R - a2*y2_R) >> 15;
        x2_R = x1_R; x1_R = x0; y2_R = y1_R; y1_R = y0;
    }

    // Обмеження амплітуди від перевантаження (хрипу)
    if (y0 > 32767)  y0 = 32767;
    if (y0 < -32768) y0 = -32768;

    return (int16_t)y0;
}

void Start_AudioFilter_Task(void *argument) {
    DisplayMsg_t msg;
    uint32_t tick_cnt = 0;

    for(;;) {
        // Очікуємо, поки задача мікрофона підготує сирий банк даних
        while (filter_bank_ready == 0) {
            osDelay(1);
        }

        uint8_t bank = filter_bank_ready - 1;
        filter_bank_ready = 0; // Скидаємо прапор

        uint16_t *i2s_dst = &I2sTxBuffer[bank * 512];
        uint32_t peak_val = 0;

        // Обробляємо дані ТІЛЬКИ якщо зараз увімкнено режим мікрофона (не екран 0)
        if (current_screen != 0) {
            for (uint32_t i = 0; i < 256; i++) {
                // Зчитуємо лівий і правий канали, які підготувала задача мікрофона
                int16_t raw_left  = (int16_t)i2s_dst[i * 2];
                int16_t raw_right = (int16_t)i2s_dst[i * 2 + 1];

                // Фільтруємо кожен канал окремо (вирізає гул <200Гц та хрип >3.5кГц)
                int16_t filtered_left  = Apply_Audio_Filter(raw_left, 0);
                int16_t filtered_right = Apply_Audio_Filter(raw_right, 1);

                // Повертаємо чистий відфільтрований сигнал назад у буфер I2S
                i2s_dst[i * 2]     = (uint16_t)filtered_left;
                i2s_dst[i * 2 + 1] = (uint16_t)filtered_right;

                // Розрахунок чистого піку для красивої смужки VU-Meter без гулу
                uint32_t abs_val = abs(filtered_left);
                if (abs_val > peak_val) {
                    peak_val = abs_val;
                }
            }

            // Відправляємо очищений рівень звуку на дисплей
            msg.peak_volume = peak_val;
            msg.system_ticks = tick_cnt++;
            osMessageQueuePut(displayQueueHandle, &msg, 0, 0);
        }
    }
}

