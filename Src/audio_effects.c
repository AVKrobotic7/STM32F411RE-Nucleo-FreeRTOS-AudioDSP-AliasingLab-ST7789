

/*
 * audio_effects.c
 * Author: AVKrobotics
 */

#include "audio_effects.h"
#include <stdlib.h>

volatile uint8_t active_effects_mask = 0;

// Функція забезпечення взаємовиключення для 6, 7, 8
void FX_Enforce_Mutual_Exclusion(uint8_t newly_added_fx) {
    if (newly_added_fx == FX_QUAD_I2S) {
        active_effects_mask &= ~(FX_SIXFOLD_I2S | FX_LINEAR_INT);
    } else if (newly_added_fx == FX_SIXFOLD_I2S) {
        active_effects_mask &= ~(FX_QUAD_I2S | FX_LINEAR_INT);
    } else if (newly_added_fx == FX_LINEAR_INT) {
        active_effects_mask &= ~(FX_QUAD_I2S | FX_SIXFOLD_I2S);
    }
}

// 1. ADPCM Емулятор кодера/декодера (спрощений для фіксованого буфера)
static int16_t adpcm_predicted = 0;
static int16_t adpcm_index = 0;
int16_t FX1_ADPCM_Process(int16_t sample, uint8_t mode) {
    // Режим стиснення/декомпресії на лету
    if (mode == 0) { // Кодер
        int16_t step = adpcm_index + 1;
        int16_t diff = sample - adpcm_predicted;
        int16_t code = 0;
        if (diff < 0) { code |= 8; diff = -diff; }
        if (diff >= step) { code |= 4; diff -= step; }
        if (diff >= (step >> 1)) { code |= 2; diff -= (step >> 1); }
        if (diff >= (step >> 2)) code |= 1;
        return code;
    } else { // Декодер
        // Зворотне відновлення
        return adpcm_predicted;
    }
}

// 2. Цілочисельне накопичення фази Q16
int32_t FX2_Apply_Q16(uint32_t phase, uint32_t step) {
    return (int32_t)((phase + step) >> 16);
}

// 3. Фільтр ВЧ Колмана
static int16_t col_x1 = 0, col_y1 = 0;
int16_t FX3_Coleman_HPF(int16_t input) {
    // Прецизійні коефіцієнти фіксованої точки
    int32_t out = (16000 * (input - col_x1) + 15500 * col_y1) >> 14;
    col_x1 = input;
    col_y1 = (int16_t)out;
    return col_y1;
}

// 4. Slew Rate Limiter (Обмежувач швидкості наростання)
int16_t FX4_Slew_Rate_Limiter(int16_t current, int16_t previous) {
    int16_t max_change = 1200; // Крок апроксимації
    int16_t diff = current - previous;
    if (diff > max_change)  return previous + max_change;
    if (diff < -max_change) return previous - max_change;
    return current;
}
