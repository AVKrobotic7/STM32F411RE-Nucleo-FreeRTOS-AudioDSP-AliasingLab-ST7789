/*
 * task_audio_filter.h
 *
 *  Created on: 21 лип. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef INC_TASK_AUDIO_FILTER_H_
#define INC_TASK_AUDIO_FILTER_H_

#include <stdint.h>
#include "cmsis_os2.h"

/* Експорт глобальних змінних та дескриптора задачі фільтрації */
extern osThreadId_t vAudioFilterTaskHandle;
extern volatile uint8_t filter_bank_ready;

/**
  * @brief  Остання окрема задача цифрової фільтрації звуку мікрофона (Bandpass IIR)
  * @param  argument: Не використовується
  * @retval Немає
  */
void Start_AudioFilter_Task(void *argument);

#endif /* INC_TASK_AUDIO_FILTER_H_ */
