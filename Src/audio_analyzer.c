/*
 * audio_analyzer.c
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */

/*
 * audio_analyzer.c
 * Author: AVKrobotics
 */

#include "audio_analyzer.h"
#include <math.h>
#include <stdlib.h>

// ОНОВЛЕНО: Строго 5 низькочастотних коефіцієнтів Герцеля (20 Гц, 40 Гц, 100 Гц, 200 Гц, 500 Гц)
// Формула: Coeff = 2 * cos(2 * PI * F_target / 44117) * 16384
static const int32_t GOERTZEL_COEFF[5] = {32767, 32766, 32738, 32616, 31722};

void Calculate_Spectrum_5Bins(const uint16_t *adc_samples, uint8_t *bars_out) {
    for (uint8_t bin = 0; bin < 5; bin++) { // Строго 5 смуг
        int32_t q0 = 0, q1 = 0, q2 = 0;
        int32_t coeff = GOERTZEL_COEFF[bin];

        for (uint16_t i = 0; i < 256; i++) {
            int16_t sample = (int16_t)adc_samples[i] - 2048;
            q0 = sample + ((coeff * q1) >> 14) - q2;
            q2 = q1;
            q1 = q0;
        }

        int32_t energy = ((q1 * q1) + (q2 * q2) - ((coeff * q1 * q2) >> 14)) >> 16;
        if (energy < 0) energy = 0;

        uint32_t bar_height = 0;
        if (energy > 0) {
            // Амплітуду збільшено у 2 рази (дільник зменшено до 75000)
            bar_height = (energy * 100) / 75000;
            if (bar_height > 100) bar_height = 100;
        }
        bars_out[bin] = (uint8_t)bar_height;
    }
}
