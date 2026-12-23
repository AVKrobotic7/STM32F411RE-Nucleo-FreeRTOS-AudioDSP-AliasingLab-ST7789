//AVKrobotics 2026_07_17

#ifndef __ST7789_H__
#define __ST7789_H__

#include "stm32f4xx_hal.h"
#include "fonts.h"

// Геометрія екрана з урахуванням розвороту (Альбомний режим)
#define ST7789_WIDTH   320
#define ST7789_HEIGHT  240
#define ST7789_Y_SHIFT   0

// ПЕРЕЛІК СМЕННИХ ЕКРАНІВ ПОВІДОМЛЕНЬ (ЗАДАЧІ ДЕМО)
//typedef enum {
 //   SCREEN_PID_DASHBOARD = 0, // Екран 1: ПІД-схема (20 кубиків, 50 стрілок)
//    SCREEN_MIC_MIXER,         // Екран 2: Рівні 6 мікрофонів
//    SCREEN_SYSTEM_INFO        // Екран 3: Апаратний статус
//} ScreenMode_t;

#define TICKER_Y_POS        215  // Фіксована Y-координата рядка
#define TICKER_HEIGHT       18   // Висота зони рядка під Font_11x18
#define TICKER_SPEED         2   // Швидкість зсуву в пікселях за кадр

// ПРОГРАМНЕ КЕРУВАННЯ ЛІНІЯМИ ДИСПЛЕЯ (SOFTWARE SPI / BIT-BANG)
#define CS_L()     (GPIOB->BSRR = (uint32_t)GPIO_PIN_6 << 16U)
#define CS_H()     (GPIOB->BSRR = GPIO_PIN_6)
#define RESET_L()  (GPIOA->BSRR = (uint32_t)GPIO_PIN_8 << 16U)
#define RESET_H()  (GPIOA->BSRR = GPIO_PIN_8)
#define RS_L()     (GPIOA->BSRR = (uint32_t)GPIO_PIN_9 << 16U)
#define RS_H()     (GPIOA->BSRR = GPIO_PIN_9)
#define SCL_L()    (GPIOA->BSRR = (uint32_t)GPIO_PIN_5 << 16U)
#define SCL_H()    (GPIOA->BSRR = GPIO_PIN_5)
#define SDA_L()    (GPIOA->BSRR = (uint32_t)GPIO_PIN_7 << 16U)
#define SDA_H()    (GPIOA->BSRR = GPIO_PIN_7)

#define DC_L()     RS_L()
#define DC_H()     RS_H()

// Палітра кольорів RGB565
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF811

// Прототипи функцій
void ST7789_Init(void);
void ST7789_Fill_Color(uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);
void ST7789_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor);
void ST7789_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor);
void ST7789_UpdateTicker(void);

#endif // __ST7789_H__
