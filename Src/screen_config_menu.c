

/*
 * screen_config_menu.c
 * Author: AVKrobotics
 */

/*
 * screen_config_menu.c
 * Author: AVKrobotics
 */

#include "screen_config_menu.h"
#include "audio_effects.h"
#include "st7789.h"
#include "cmsis_os2.h"
#include "main.h"

extern uint8_t current_screen;

static const char* menu_names[] = {
    "1. ADPCM Compression",
    "2. Whole Numbers Q16",
    "3. Coleman HPF Filter",
    "4. Slew Rate Limiter",
    "5. Double I2S Stream",
    "6. Quad Duplication ",
    "7. Sixfold Duplicat. ",
    "8. Linear Interp. Sm."
};

static uint8_t active_item = 0;
static uint32_t last_blink_tick = 0;
static uint32_t item_start_tick = 0;
static uint32_t last_button_press_tick = 0; // Апаратний таймер для фільтрації брязкіту кнопки
static uint8_t blink_state = 0;

void Screen0_Menu_Render(uint8_t screen_changed) {
    uint32_t current_tick = osKernelGetTickCount();

    // ІНІЦІАЛІЗАЦІЯ ПРИ ПОВТОРНОМУ ВХОДІ НА ЕКРАН 0
    if (screen_changed) {
        ST7789_WriteString(10, 32, "CONFIG MENU: AUTO-SCAN FX (1-8)", Font_7x10, CYAN, BLACK);

        active_item = 0;
        active_effects_mask = 0; // ВИПРАВЛЕНО: Повністю обнуляємо всі квадрати (галочки) при старті нового кола!

        last_blink_tick = current_tick;
        item_start_tick = current_tick;
        last_button_press_tick = current_tick; // Скидаємо таймер кнопки
    }

    // 1. РЕНДЕРИНГ СТАТИЧНИХ ЕЛЕМЕНТІВ ТА ЗАФІКСОВАНИХ КРУЖКІВ
    for (uint8_t i = 0; i < 8; i++) {
        uint16_t y_pos = 50 + (i * 19);

        if (i != active_item) {
            ST7789_DrawRectangle(15, y_pos, 12, 12, WHITE);
        }

        if (active_effects_mask & (1 << i)) {
            ST7789_DrawFilledRectangle(18, y_pos + 3, 6, 6, GREEN);
        } else {
            if (i != active_item) {
                ST7789_DrawFilledRectangle(18, y_pos + 3, 6, 6, BLACK);
            }
        }

        if (screen_changed) {
            ST7789_WriteString(35, y_pos + 1, (char*)menu_names[i], Font_7x10, WHITE, BLACK);
        }
    }

    // 2. ЛОГІКА СИНХРОННОГО МИГОТІННЯ АКТИВНОГО ПУНКТУ (Кожні 200 мс)
    if ((current_tick - last_blink_tick) >= 200) {
        last_blink_tick = current_tick;
        blink_state = !blink_state;

        uint16_t active_y = 50 + (active_item * 19);

        if (active_effects_mask & (1 << active_item)) {
            ST7789_DrawFilledRectangle(18, active_y + 3, 6, 6, GREEN);
            if (blink_state) {
                ST7789_DrawRectangle(15, active_y, 12, 12, YELLOW);
            } else {
                ST7789_DrawRectangle(15, active_y, 12, 12, WHITE);
            }
        } else {
            if (blink_state) {
                ST7789_DrawRectangle(15, active_y, 12, 12, YELLOW);
                ST7789_DrawFilledRectangle(18, active_y + 3, 6, 6, GREEN);
            } else {
                ST7789_DrawRectangle(15, active_y, 12, 12, WHITE);
                ST7789_DrawFilledRectangle(18, active_y + 3, 6, 6, BLACK);
            }
        }
    }

    // 3. ОБРОБКА СИНЬОЇ КНОПКИ З НАДІЙНИМ ЗАМЕДЛЕНИМ АНТИБРЯЗКІТОМ (400 мс)
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET) {
        // ВИПРАВЛЕНО: Пропускаємо натискання, тільки якщо з моменту попереднього успішного кліку пройшло > 400 мс
        if ((current_tick - last_button_press_tick) >= 400) {
            last_button_press_tick = current_tick; // Запам'ятовуємо час поточного натискання

            uint8_t current_fx_bit = (1 << active_item);

            active_effects_mask |= current_fx_bit;
            FX_Enforce_Mutual_Exclusion(current_fx_bit);

            uint16_t active_y = 50 + (active_item * 19);
            ST7789_DrawRectangle(15, active_y, 12, 12, WHITE);
            ST7789_DrawFilledRectangle(18, active_y + 3, 6, 6, GREEN);
        }

        // Безпечне очікування відпускання кнопки
        while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET) {
            osDelay(15);
        }
    }

    // 4. НЕЗАЛЕЖНИЙ АПАРАТНИЙ ТАЙМЕР: СТРОГО 2 СЕКУНДИ НА КОЖЕН КВАДРАТ
    if ((current_tick - item_start_tick) >= 2000) {
        uint16_t active_y = 50 + (active_item * 19);

        ST7789_DrawRectangle(15, active_y, 12, 12, WHITE);

        if (!(active_effects_mask & (1 << active_item))) {
            ST7789_DrawFilledRectangle(18, active_y + 3, 6, 6, BLACK);
        }

        active_item++;
        item_start_tick = current_tick;
        last_blink_tick = current_tick;

        if (active_item > 7) {
            ST7789_DrawFilledRectangle(5, 32, ST7789_WIDTH - 10, 175, BLACK);
            ST7789_DrawFilledRectangle(0, 213, ST7789_WIDTH, 22, BLACK);

            current_screen = 2; // Автоперехід на Екран 2 (Диктофон)
        }
    }
}
