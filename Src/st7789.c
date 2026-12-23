// AVKrobotics - Прямий побітовий китайський драйвер із графікою Waveshare под F411
//часть1
// AVKrobotics - Модуль драйвера ST7789 Bit-Bang (Частина 1: Ініціалізація та вікна)
#include "st7789.h"
#include <stdlib.h>
#include <string.h>

// ОНОВЛЕНО: Фіксована довжина символів для стабільності у FreeRTOS
#define TICKER_TEXT_LEN_PX  (151 * 11) // 151 символ у рядку * 11 пікселів ширини Font_11x18 = 1661 px

// Змінні для плавного руху біжучого рядка внизу екрана
static int16_t ticker_x = ST7789_WIDTH;
static const char* ticker_text = "PROJEKT24 RUNNING: Multitasking FreeRTOS It is rock-solidly up and running. Hardware ADC1 collects audio from the MAX4466, while the graphics stream renders the PID diagram.";

/**
  * @brief  Пряма програмна побітова відправка команди (Bit-bang Mode 3)
  */
void ST7789_WriteCmd(uint8_t cmd) {
    DC_L(); CS_L();
    if (cmd & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (cmd & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    CS_H();
}

/**
  * @brief  Пряма програмна побітова відправка даних (Bit-bang Mode 3)
  */
void ST7789_WriteData(uint8_t data) {
    DC_H(); CS_L();
    if (data & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (data & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    CS_H();
}

void LCD_DataWrite(uint8_t LCD_DataH, uint8_t LCD_DataL) {
    ST7789_WriteData(LCD_DataH);
    ST7789_WriteData(LCD_DataL);
}

/**
  * @brief  Задання вікна відображення пам'яті
  */
void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    ST7789_WriteCmd(0x2A); // Column Address Set
    ST7789_WriteData(x0 >> 8);   ST7789_WriteData(x0 & 0xFF);
    ST7789_WriteData(x1 >> 8);   ST7789_WriteData(x1 & 0xFF);

    ST7789_WriteCmd(0x2B); // Page Address Set
    ST7789_WriteData(y0 >> 8);   ST7789_WriteData(y0 & 0xFF);
    ST7789_WriteData(y1 >> 8);   ST7789_WriteData(y1 & 0xFF);

    ST7789_WriteCmd(0x2C); // Memory Write
}

void RamAdressSet(void) {
    ST7789_WriteCmd(0x2A);
    LCD_DataWrite(0x00, 0x00);
    LCD_DataWrite(0x01, 0x3F);

    ST7789_WriteCmd(0x2B);
    LCD_DataWrite(0x00, 0x00);
    LCD_DataWrite(0x00, 0xEF);

    ST7789_WriteCmd(0x2C);
}

/**
  * @brief  Повна ініціалізація аналогових вольтажів та гамми GMT024-08
  */
void ST7789_Init(void) {
    SCL_H(); // Китайський секрет №1: підйом тактової лінії до ресету
    RESET_H();
    HAL_Delay(20);

    RESET_L(); HAL_Delay(50); RESET_H(); HAL_Delay(150);

    ST7789_WriteCmd(0x01); HAL_Delay(120); // Software Reset
    ST7789_WriteCmd(0x11); HAL_Delay(120); // Sleep Out

    ST7789_WriteCmd(0x3A); ST7789_WriteData(0x05); // 16-bit колір RGB565
    ST7789_WriteCmd(0xC5); ST7789_WriteData(0x1A); // VCOM setting
    ST7789_WriteCmd(0x36); ST7789_WriteData(0x70); // Альбомна орієнтація 180 градусів

    ST7789_WriteCmd(0xB2); // Porch Setting
    ST7789_WriteData(0x05); ST7789_WriteData(0x05); ST7789_WriteData(0x00);
    ST7789_WriteData(0x33); ST7789_WriteData(0x33);

    ST7789_WriteCmd(0xB7); ST7789_WriteData(0x05); // Gate Control
    ST7789_WriteCmd(0xBB); ST7789_WriteData(0x3F); // VCOM
    ST7789_WriteCmd(0xC0); ST7789_WriteData(0x2C); // Power control
    ST7789_WriteCmd(0xC2); ST7789_WriteData(0x01); // Command Enable
    ST7789_WriteCmd(0xC3); ST7789_WriteData(0x0F); // VRH Set
    ST7789_WriteCmd(0xC4); ST7789_WriteData(0x20); // VDV Set
    ST7789_WriteCmd(0xC6); ST7789_WriteData(0x01); // Frame Rate (111Hz)
    ST7789_WriteCmd(0xD0); ST7789_WriteData(0xA4); ST7789_WriteData(0xA1);
    ST7789_WriteCmd(0xE8); ST7789_WriteData(0x03);
    ST7789_WriteCmd(0xE9); ST7789_WriteData(0x09); ST7789_WriteData(0x09); ST7789_WriteData(0x08);

    // Позитивна Гамма
    ST7789_WriteCmd(0xE0); 
    ST7789_WriteData(0xD0); ST7789_WriteData(0x05); ST7789_WriteData(0x09); ST7789_WriteData(0x09);
    ST7789_WriteData(0x08); ST7789_WriteData(0x14); ST7789_WriteData(0x28); ST7789_WriteData(0x33);
    ST7789_WriteData(0x3F); ST7789_WriteData(0x07); ST7789_WriteData(0x13); ST7789_WriteData(0x14);
    ST7789_WriteData(0x28); ST7789_WriteData(0x30);

    // Negative Gamma
    ST7789_WriteCmd(0xE1); 
    ST7789_WriteData(0xD0); ST7789_WriteData(0x05); ST7789_WriteData(0x09); ST7789_WriteData(0x09);
    ST7789_WriteData(0x08); ST7789_WriteData(0x03); ST7789_WriteData(0x24); ST7789_WriteData(0x32);
    ST7789_WriteData(0x32); ST7789_WriteData(0x3B); ST7789_WriteData(0x14); ST7789_WriteData(0x13);
    ST7789_WriteData(0x28); ST7789_WriteData(0x2F);

    ST7789_WriteCmd(0x21); HAL_Delay(10);  // Китайська інверсія кольору ON
    ST7789_WriteCmd(0x29); HAL_Delay(100); // Вмикаємо відображення
}

//Часть2

// AVKrobotics - Модуль драйвера ST7789 Bit-Bang (Частина 2 та 3: Графіка та Текст)

void dsp_single_colour(uint8_t DH, uint8_t DL) {
    uint32_t i, j;
    RamAdressSet();
    for (i = 0; i < 240; i++) {
        for (j = 0; j < 320; j++) {
            LCD_DataWrite(DH, DL);
        }
    }
}

void ST7789_Fill_Color(uint16_t color) {
    dsp_single_colour((uint8_t)(color >> 8), (uint8_t)(color & 0xFF));
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if ((x >= ST7789_WIDTH) || (y >= ST7789_HEIGHT)) return;
    ST7789_SetWindow(x, y, x, y);
    DC_H(); CS_L();
    uint8_t hi = color >> 8, lo = color & 0xFF;
    if (hi & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (hi & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    if (lo & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    CS_H();
}

void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
    int16_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int16_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy, e2;
    for (;;) {
        ST7789_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    ST7789_DrawLine(x, y, x + w - 1, y, color);
    ST7789_DrawLine(x, y + h - 1, x + w - 1, y + h - 1, color);
    ST7789_DrawLine(x, y, x, y + h - 1, color);
    ST7789_DrawLine(x + w - 1, y, x + w - 1, y + h - 1, color);
}

void ST7789_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    ST7789_SetWindow(x, y, x + w - 1, y + h - 1);
    DC_H(); CS_L();
    uint8_t hi = color >> 8, lo = color & 0xFF;
    uint32_t total = (uint32_t)w * h;
    for (uint32_t i = 0; i < total; i++) {
        if (hi & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (hi & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x80) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x40) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x20) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x10) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x08) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x04) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x02) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
        if (lo & 0x01) SDA_H(); else SDA_L(); SCL_L(); SCL_H();
    }
    CS_H();
}

void ST7789_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color) {
    int16_t f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    ST7789_DrawPixel(x0, y0 + r, color); ST7789_DrawPixel(x0, y0 - r, color);
    ST7789_DrawPixel(x0 + r, y0, color); ST7789_DrawPixel(x0 - r, y0, color);
    while (x < y) {
        if (f >= 0) { y--; ddF_y += 2; f += ddF_y; }
        x++; ddF_x += 2; f += ddF_x;
        ST7789_DrawPixel(x0 + x, y0 + y, color); ST7789_DrawPixel(x0 - x, y0 + y, color);
        ST7789_DrawPixel(x0 + x, y0 - y, color); ST7789_DrawPixel(x0 - x, y0 - y, color);
        ST7789_DrawPixel(x0 + y, y0 + x, color); ST7789_DrawPixel(x0 - y, y0 + x, color);
        ST7789_DrawPixel(x0 + y, y0 - x, color); ST7789_DrawPixel(x0 - y, y0 - x, color);
    }
}

/**
  * @brief  Універсальний адаптивний вивід символу (Font_7x10 та Font_11x18)
  */
void ST7789_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor) {
    uint32_t i, j;
    uint32_t char_offset;
    uint8_t bit_shift_bias = 0;

    if ((x + font.width > ST7789_WIDTH) || (y + font.height > ST7789_HEIGHT)) return;

    if (font.width == 11) bit_shift_bias = 4;
    else if (font.width == 7) bit_shift_bias = 9;
    else bit_shift_bias = 16 - font.width;

    char_offset = (ch - 32) * font.height;

    for (i = 0; i < font.height; i++) {
        uint16_t line_data = font.data[char_offset + i];
        for (j = 0; j < font.width; j++) {
            if ((line_data >> (font.width - 1 - j + bit_shift_bias)) & 0x01) {
                ST7789_DrawPixel(x + j, y + i, color);
            } else {
                ST7789_DrawPixel(x + j, y + i, bgcolor);
            }
        }
    }
}

void ST7789_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor) {
    while (*str) {
        if (x + font.width >= ST7789_WIDTH) { x = 0; y += font.height; if (y + font.height >= ST7789_HEIGHT) break; }
        ST7789_WriteChar(x, y, *str, font, color, bgcolor);
        x += font.width; str++;
    }
}

// ОНОВЛЕНО: Фіксована довжина символів для стабільності у FreeRTOS
#define TICKER_TEXT_LEN_PX  (151 * 11) // 151 символ у рядку * 11 пікселів ширини Font_11x18 = 1661 px

/**
  * @brief  Плавне попіксельне прокручування біжучого рядка з гарантованим перезапуском
  */
void ST7789_UpdateTicker(void) {
    // Зсуваємо ліворуч на 2 пікселі кожен кадр
    ticker_x -= 2;

    // ІСПРАВЛЕНО ЗАВИСАННЯ: якщо координата пішла лівіше за повну довжину тексту (з запасом)
    // або якщо стався критичний мінусовий перелив — миттєво повертаємо рядок на старт праворуч!
    if (ticker_x <= -TICKER_TEXT_LEN_PX || ticker_x < -2000) {
        ticker_x = ST7789_WIDTH - 6; // Скидаємо строго на правий край рамки екрана

        // Повністю затираємо нижню зону чорним кольором, щоб прибрати залишки букв
        ST7789_DrawFilledRectangle(6, 215, ST7789_WIDTH - 12, 18, BLACK);
    }

    // Виводимо наш великий калібрований жовтий текст
    ST7789_WriteString(ticker_x, 215, ticker_text, Font_7x10, YELLOW, BLACK);

    // Атомарно підчищаємо чорний хвіст праворуч для плавності анімації
    if (ticker_x + TICKER_TEXT_LEN_PX < ST7789_WIDTH - 6) {
        ST7789_DrawFilledRectangle(ticker_x + TICKER_TEXT_LEN_PX, 215, 4, 18, BLACK);
    }
}


