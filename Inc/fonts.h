#ifndef __FONTS_H__
#define __FONTS_H__

#include <stdint.h>

// Структура для описания шрифта
typedef struct {
    const uint8_t width;
    const uint8_t height;
    const uint16_t *data;
} FontDef;

// Доступные размеры шрифтов
extern const FontDef Font_7x10;
extern const FontDef Font_11x18;

//extern FontDef Font_16x26;

#endif // __FONTS_H__
