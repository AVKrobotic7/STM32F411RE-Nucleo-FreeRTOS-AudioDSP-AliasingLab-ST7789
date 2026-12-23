#ifndef __TASK_DISPLAY_H
#define __TASK_DISPLAY_H

#include "cmsis_os2.h"

// Глобальні дескриптори FreeRTOS для дисплея та черги повідомлень
extern osThreadId_t vDisplayTaskHandle;
extern osMessageQueueId_t displayQueueHandle;

/**
  * @brief  Потік управління, зміни екранів та плавного біжучого рядка
  */
void StartDisplayTask(void *argument);

#endif /* __TASK_DISPLAY_H */
