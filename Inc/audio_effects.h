/*
 * audio_effects.h
 *
 *  Created on: 24 лип. 2026 р.
 *      Author: Fujitsu_PC
 */

/*
 * audio_effects.h
 * Created on: 2026
 * Author: AVKrobotics
 */

#ifndef INC_AUDIO_EFFECTS_H_
#define INC_AUDIO_EFFECTS_H_

#include <stdint.h>

// Бітові маски для функцій 1...8
#define FX_ADPCM          (1 << 0) // Функція 1
#define FX_Q16_MATH       (1 << 1) // Функція 2
#define FX_COLEMAN_HPF    (1 << 2) // Функція 3
#define FX_SLEW_LIMITER   (1 << 3) // Функція 4
#define FX_DOUBLE_I2S     (1 << 4) // Функція 5
#define FX_QUAD_I2S       (1 << 5) // Функція 6 (Взаємовиключна)
#define FX_SIXFOLD_I2S    (1 << 6) // Функція 7 (Взаємовиключна)
#define FX_LINEAR_INT     (1 << 7) // Функція 8 (Взаємовиключна)

// Глобальна змінна активованих ефектів
extern volatile uint8_t active_effects_mask;

// Прототипи функцій обробки (1...8)
int16_t FX1_ADPCM_Process(int16_t sample, uint8_t mode);
int32_t FX2_Apply_Q16(uint32_t phase, uint32_t step);
int16_t FX3_Coleman_HPF(int16_t input);
int16_t FX4_Slew_Rate_Limiter(int16_t current, int16_t previous);
void    FX_Enforce_Mutual_Exclusion(uint8_t newly_added_fx);

#endif /* INC_AUDIO_EFFECTS_H_ */
