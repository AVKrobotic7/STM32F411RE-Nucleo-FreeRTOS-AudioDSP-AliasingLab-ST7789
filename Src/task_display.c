#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "cmsis_os2.h"
#include "st7789.h"
#include "audio_notes.h"
#include "audio_analyzer.h"
#include "audio_effects.h"      // <--- Перевірте наявність цього рядка
#include "screen_config_menu.h" // <--- Перевірте наявність цього рядк
extern osMessageQueueId_t displayQueueHandle;

// Глобальні змінні стану для всього проєкту
uint8_t current_screen = 0;
uint8_t grasshopper_idx = 0;
extern uint32_t play_ptr;

void StartDisplayTask(void *argument) {
    extern RTC_HandleTypeDef hrtc;
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    DisplayMsg_t received_msg = {0};

    char time_str[32]; // Безпечний буфер під рядок годинника
    uint8_t screen_changed = 1;
    uint32_t last_screen_switch_tick = osKernelGetTickCount();

    ST7789_Init();
    ST7789_Fill_Color(BLACK);

    // Статичні рамки інтерфейсу (малюємо 1 раз)
    ST7789_DrawRectangle(0, 0, ST7789_WIDTH, ST7789_HEIGHT, WHITE);
    ST7789_DrawLine(0, 28, ST7789_WIDTH - 1, 28, WHITE);
    ST7789_DrawLine(0, 212, ST7789_WIDTH - 1, 212, WHITE);

    for(;;) {
        /* =================================================================== */
        /* ХЕНДЛЕР СИНЬОЇ КНОПКИ PC13: ЦИКЛІЧНЕ ПЕРЕМИКАННЯ НА НАСТУПНИЙ ЕКРАН */
        /* =================================================================== */
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET) {

            // Перемикаємо на наступний екран по колу (0 -> 1 -> 2 -> 3 -> 0)
            if (++current_screen > 3) current_screen = 0;

            // Якщо перестрибнули на диктофон (екран 2), обов'язково обнуляємо його лічильники
            if (current_screen == 2) {
                extern uint32_t record_sample_cnt;
                extern uint32_t record_sample_cnt_global;
                extern uint32_t play_ptr;
                record_sample_cnt = 0;
                record_sample_cnt_global = 0;
                play_ptr = 0;
            }

            // Перезапускаємо апаратну мітку часу FreeRTOS для поточного екрана
            last_screen_switch_tick = osKernelGetTickCount();

            // Чистимо робочу зону дисплея під нове вікно
            ST7789_DrawFilledRectangle(5, 32, ST7789_WIDTH - 10, 175, BLACK);
            screen_changed = 1;

            // Антибрязк контактів без блокування ОС
            while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET) {
                osDelay(20);
            }
        }


        // 1. Читання апаратного RTC годинника (Font_7x10)
        HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
        sprintf(time_str, "20%02d/07/%02d  %02d:%02d:%02d", sDate.Year, sDate.Date, sTime.Hours, sTime.Minutes, sTime.Seconds);
        ST7789_WriteString(70, 10, time_str, Font_7x10, GREEN, BLACK);

        // 2. Безпечне швидке читання черги звуку (4 мс)
        if (osMessageQueueGet(displayQueueHandle, &received_msg, NULL, 4) != osOK) {
            // Утримуємо старе значення, якщо черга порожня
        }

        // 3. Апаратний менеджер часу: 1 хвилина для екрана 0, 5 хвилин для інших
        // ===================================================================
                // 3. АПАРАТНИЙ МЕНЕДЖЕР ЧАСУ АВТОПЕРЕМИКАННЯ (СТРОГО ДЛЯ ЕКРАНІВ 2 ТА 3)
                // ===================================================================
                uint32_t current_tick = osKernelGetTickCount();

                // Автоперемикання працює тільки для екрана 2 (диктофон) та екрана 3 (спектр).
                // Меню конфігурації (0) та Живий мікрофон (1) перемикаються строго програмно або кнопкою!
                if (current_screen >= 2) {
                    uint32_t required_duration_ms = 300000; // 5 хвилин для екранів 2 та 3

                    if ((current_tick - last_screen_switch_tick) >= required_duration_ms) {
                        last_screen_switch_tick = current_tick;

                        if (++current_screen > 3) current_screen = 0; // Після 3-го повертаємось на меню

                        // Очищаємо екран та біжучий рядок під нове вікно
                        ST7789_DrawFilledRectangle(5, 32, ST7789_WIDTH - 10, 175, BLACK);
                        ST7789_DrawFilledRectangle(0, 213, ST7789_WIDTH, 22, BLACK);
                        screen_changed = 1;
                    }
                }

                // ===================================================================
                // 4. ОПТИМІЗОВАНИЙ ВИВІД ЕКРАНІВ (КОНЕЧНИЙ АВТОМАТ)
                // ===================================================================
                switch (current_screen) {
                case 0:
                    // Нове інтерактивне меню 2-секундного кроку та моргання точок
                    Screen0_Menu_Render(screen_changed);
                    if (screen_changed) {
                        screen_changed = 0;
                    }
                    break;

                case 1:
                    if (screen_changed) {
                        ST7789_WriteString(15, 35, "TASK 2: LIVE MIC LEVEL MONITOR", Font_7x10, CYAN, BLACK);
                        ST7789_WriteString(15, 65, "MAX4466:  [ADC1 DMA RUN]", Font_7x10, GREEN, BLACK);
                        ST7789_WriteString(15, 95, "MAX98357: [I2S2 DMA OUT]", Font_7x10, GREEN, BLACK);
                        screen_changed = 0;
                    }

                    // Динамічний рендеринг VU-Meter шкали живого мікрофона
                    uint16_t vu_width = (received_msg.peak_volume * 250) / 2048;
                    if (vu_width > 250) vu_width = 250;
                    ST7789_DrawFilledRectangle(15, 135, vu_width, 20, YELLOW);
                    ST7789_DrawFilledRectangle(15 + vu_width, 135, 250 - vu_width, 20, BLACK);
                    break;

                case 2:
                    if (screen_changed) {
                        ST7789_DrawFilledRectangle(5, 32, ST7789_WIDTH - 10, 175, BLACK);
                        ST7789_WriteString(15, 35, "TASK 3: KERNEL FreeRTOS DIAG", Font_7x10, CYAN, BLACK);
                        ST7789_WriteString(15, 65, "OS Interface: CMSIS_V2 API", Font_7x10, WHITE, BLACK);
                        ST7789_WriteString(15, 95, "Voice Recorder: Dynamic FX Mode", Font_7x10, MAGENTA, BLACK);

                        extern uint16_t RecordAudioBuffer[];
                        extern uint32_t record_sample_cnt;
                        extern uint32_t play_ptr;

                        record_sample_cnt = 0;
                        play_ptr = 0;

                        // ВИПРАВЛЕНО: Миттєве ASM-оптимізоване очищення 96 КБ пам'яті замість повільного циклу for
                        memset((void*)RecordAudioBuffer, 0, 48000 * sizeof(uint16_t));

                        screen_changed = 0;
                    }

                    extern uint32_t record_sample_cnt;
                    extern uint32_t play_ptr;
                    char rec_str[48];

                    // ЕТАП А: ПРИМУСОВА ПІДГОТОВКА (5 секунд)
                    if (record_sample_cnt < 220585) {
                        uint32_t seconds_to_wait = 5 - (record_sample_cnt / 44117);
                        if (seconds_to_wait == 0) seconds_to_wait = 1;
                        sprintf(rec_str, "STATUS: GET READY... %lu sec ", seconds_to_wait);
                        ST7789_WriteString(15, 135, rec_str, Font_7x10, YELLOW, BLACK);
                    }
                    // ЕТАП Б: ЧИСТИЙ ЗАПИС ЗВУКУ З НАКЛАДАННЯМ ГАЛОЧОК 1...4
                    else if (record_sample_cnt >= 220585 && record_sample_cnt < 397053) {
                        uint32_t samples_recorded = record_sample_cnt - 220585;
                        uint32_t deciseconds_left = (176468 - samples_recorded) / 4411;
                        uint32_t seconds = deciseconds_left / 10;
                        uint32_t tenths = deciseconds_left % 10;

                        sprintf(rec_str, "STATUS: RECORDING... %lu.%lu sec", seconds, tenths);
                        ST7789_WriteString(15, 135, rec_str, Font_7x10, RED, BLACK);
                    }
                    // ЕТАП В: ЦИКЛІЧНЕ ВІДТВОРЕННЯ З АДАПТИВНИМ ДУБЛЮВАННЯМ 5, 6, 7, 8
                    else {
                        uint32_t deciseconds_play = play_ptr / 4411;
                        uint32_t seconds = deciseconds_play / 10;
                        uint32_t tenths = deciseconds_play % 10;

                        sprintf(rec_str, "PLAY: %lu.%lu sec                  ", seconds, tenths);
                        ST7789_WriteString(15, 135, rec_str, Font_7x10, GREEN, BLACK);
                    }
                    break;

                case 3: // ГРАФІЧНИЙ АНАЛІЗАТОР СПЕКТРА НА 5 СМУГ (20 Гц ... 500 Гц)
                    if (screen_changed) {
                        ST7789_DrawFilledRectangle(5, 32, ST7789_WIDTH - 10, 175, BLACK);
                        ST7789_WriteString(15, 35, "TASK 4: REALTIME 5-BAND SPECTRUM", Font_7x10, CYAN, BLACK);

                        // Координатна сітка ідеально рознесена з підписами без накладання на 100 Гц
                        ST7789_WriteString(14,  180, "20Hz", Font_7x10, WHITE, BLACK);
                        ST7789_WriteString(62,  180, "40Hz", Font_7x10, WHITE, BLACK);
                        ST7789_WriteString(108, 180, "100H", Font_7x10, WHITE, BLACK);
                        ST7789_WriteString(158, 180, "200H", Font_7x10, WHITE, BLACK);
                        ST7789_WriteString(206, 180, "500H", Font_7x10, WHITE, BLACK);
                        screen_changed = 0;
                    }

                    // Малюємо 5 смуг з безпечним геометричним відступом 18px та кроком 48px
                    for (uint8_t b = 0; b < 5; b++) {
                        uint8_t h = received_msg.spectrum_bars[b];
                        uint16_t x_pos = 18 + (b * 48);

                        // Рендеримо активну кольорову частину смуги
                        ST7789_DrawFilledRectangle(x_pos, 170 - h, 20, h, MAGENTA);

                        // Очищаємо верхню чорну шапку строго над стовпчиком
                        ST7789_DrawFilledRectangle(x_pos, 70, 20, 100 - h, BLACK);
                    }
                    break;
                }

                // ===================================================================
                // 5. КЕРУВАННЯ БІЖУЧИМ РЯДКОМ ТА РОЗВАНТАЖЕННЯ ЯДРА ОС
                // ===================================================================
                if (current_screen == 0) {
                    ST7789_UpdateTicker(); // Працює виключно на нульовому екрані меню
                }

                osDelay(40);
            } // Закриває нескінченний цикл for(;;)
        } // Закриває функцію StartDisplayTask
