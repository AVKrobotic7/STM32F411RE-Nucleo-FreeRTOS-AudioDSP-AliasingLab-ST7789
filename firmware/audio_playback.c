/*
 * audio_playback.c
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */
/*
 * audio_playback.c
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */
#include "main.h"
#include "audio_effects.h" // Підключаємо маски активованих галочок 1...8
#include <stdlib.h>

extern uint16_t RecordAudioBuffer[];
extern uint32_t play_ptr;

static uint32_t current_sample_idx = 0;
static uint8_t repeat_counter = 0;
static uint32_t total_played_ticks = 0;

void Playback_With_Slowing_And_Approximation(uint16_t *i2s_dst) {
    // Визначаємо цільову кількість дублювань на основі активованих галочок (взаємовиключні)
    //uint8_t repeat_target = 6; // Дефолтне значення (Функція 7)
    uint8_t repeat_target = 4; // 44100 / 4 = 11025 Гц -> повторення 4 рази дає точний темп 1:1!


    if (active_effects_mask & FX_DOUBLE_I2S) {
        repeat_target = 2; // Функція 5 (Подвійне дублювання)
    } else if (active_effects_mask & FX_QUAD_I2S) {
        repeat_target = 4; // Функція 6 (Почетверене дублювання)
    } else if (active_effects_mask & FX_SIXFOLD_I2S) {
        repeat_target = 6; // Функція 7 (Шестикратне дублювання)
    }

    for (uint32_t i = 0; i < 256; i++) {
        // Зчитуємо поточну та наступну точки для лінійної інтерполяції
        int32_t current_sample = (int16_t)RecordAudioBuffer[current_sample_idx];

        uint32_t next_sample_idx = current_sample_idx + 1;
        if (next_sample_idx >= 48000) next_sample_idx = 0;
        int32_t next_sample = (int16_t)RecordAudioBuffer[next_sample_idx];

        int32_t final_sample = current_sample;

        // ===================================================================
        // ФУНКЦІЯ 8: LINEAR INTERPOLATION SMOOTHER (ЗГЛАДЖУВАЛЬНИЙ ФІЛЬТР)
        // ===================================================================
        if (active_effects_mask & FX_LINEAR_INT) {
            // Розраховуємо плавний проміжний крок між точками залежно від поточного кроку repeat_counter
            final_sample = current_sample + ((next_sample - current_sample) * repeat_counter) / repeat_target;
        }

        // ОНОВЛЕНО: Збільшено програмне підсилення звуку в 3 рази (для розкачки 31 Ом)
        int32_t amplified = final_sample * 3;

        // М'який компресор (Soft Clipper) утримує гучність і повністю зрізає хрип
        if (amplified > 26000) {
            amplified = 26000 + ((amplified - 26000) / 4);
        } else if (amplified < -26000) {
            amplified = -26000 + ((amplified + 26000) / 4);
        }

        if (amplified > 32767)  amplified = 32767;
        if (amplified < -32768) amplified = -32768;

        // Вивід у стерео шину I2S
        i2s_dst[i * 2]     = (uint16_t)amplified;
        i2s_dst[i * 2 + 1] = (uint16_t)amplified;

        // ДИНАМІЧНЕ ДУБЛЮВАННЯ ТОЧОК ТА СУВ ОРГАНУ ЧАСУ
        repeat_counter++;
        if (repeat_counter >= repeat_target) {
            repeat_counter = 0;
            current_sample_idx++;

            if (current_sample_idx >= 48000) {
                current_sample_idx = 0;
            }
        }

        total_played_ticks++;

        // Динамічний лічильник завершення буфера залежно від обраного режиму дублювання
        // Розрахунок: 44117 Гц * тривалість запису
        uint32_t max_total_ticks = 264702; // Дефолт для 6x
        if (active_effects_mask & FX_DOUBLE_I2S) {
            max_total_ticks = 88234;  // Для 2x
        } else if (active_effects_mask & FX_QUAD_I2S) {
            max_total_ticks = 176468; // Для 4x
        }

        if (total_played_ticks >= max_total_ticks) {
            total_played_ticks = 0;
            current_sample_idx = 0;
            repeat_counter = 0;
        }
    }
    play_ptr = total_played_ticks;
}
