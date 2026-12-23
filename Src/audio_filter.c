/*
 * audio_filter.c
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */

#include "audio_filter.h"

static int32_t last_in = 0;
static int32_t last_out = 0;

void Audio_Filter_Reset(void) {
    last_in = 0;
    last_out = 0;
}

int16_t Audio_Filter_Apply(int16_t input_sample) {
    int32_t input = (int32_t)input_sample;

    // УЛЬТРА-М'ЯКИЙ ВЧ-ФІЛЬТР (Зріз <30 Гц, пропускає максимум басу та теплоти голосу)
    // Коефіцієнт 0.998 у форматі Q14 (0.998 * 16384 = 16351)
    int32_t filtered = (16351 * (input - last_in) + 16351 * last_out) >> 14;

    last_in = input;
    last_out = filtered;

    // Підсилення при записі залишаємо х12 для збереження чистоти сигналу в RAM
    int32_t amplified = filtered * 12;

    // М'який компресор (Soft Clipper) проти хрипу
    if (amplified > 24000) {
        amplified = 24000 + ((amplified - 24000) / 4);
    } else if (amplified < -24000) {
        amplified = -24000 + ((amplified + 24000) / 4);
    }

    if (amplified > 32767)  amplified = 32767;
    if (amplified < -32768) amplified = -32768;

    return (int16_t)amplified;
}
