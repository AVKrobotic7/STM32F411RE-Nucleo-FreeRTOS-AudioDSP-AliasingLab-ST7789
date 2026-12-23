#ifndef __TASK_MIC_ANALOG_H
#define __TASK_MIC_ANALOG_H

#include "cmsis_os2.h"

// Глобальний дескриптор потоку обробки аналогового звуку
extern osThreadId_t vMicTaskHandle;

/**
  * @brief  Потік жорсткого реалтайму: збір ADC, розрахунок VU та видача на I2S ЦАП
  */
void Start_MicAnalog_Task(void *argument);

#endif /* __TASK_MIC_ANALOG_H */
