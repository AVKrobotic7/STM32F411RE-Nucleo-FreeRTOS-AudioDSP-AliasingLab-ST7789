/*
 * audio_analyzer.h
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef INC_AUDIO_ANALYZER_H_
#define INC_AUDIO_ANALYZER_H_

#include <stdint.h>

/**
  * @brief  Розрахунок енергії 5 частотних смуг за алгоритмом Герцеля
  * @param  adc_samples: Покажчик на сирий буфер ADC (256 елементів)
  * @param  bars_out: Масив з 5 байт для збереження висоти смужок (0-100 пікселів)
  */
void Calculate_Spectrum_5Bins(const uint16_t *adc_samples, uint8_t *bars_out);

#endif /* INC_AUDIO_ANALYZER_H_ */
