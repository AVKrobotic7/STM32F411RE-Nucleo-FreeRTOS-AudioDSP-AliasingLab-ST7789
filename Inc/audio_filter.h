/*
 * audio_filter.h
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef INC_AUDIO_FILTER_H_
#define INC_AUDIO_FILTER_H_

#include <stdint.h>

/**
  * @brief  Скидання внутрішнього стану пам'яті фільтра (викликати при старті запису)
  */
void Audio_Filter_Reset(void);

/**
  * @brief  Апаратна ВЧ та НЧ фільтрація одного відліку з м'яким стисненням піків
  * @param  input_sample: Сирий знаковий семпл з ADC (відцентрований)
  * @retval Очищений знаковий 16-бітний семпл для запису в RAM
  */
int16_t Audio_Filter_Apply(int16_t input_sample);

#endif /* INC_AUDIO_FILTER_H_ */
