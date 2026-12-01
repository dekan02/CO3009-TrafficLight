#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>
#include "main.h"
#include "global.h"

#define LCD_ADDR_27 (0x27 << 1)
#define LCD_ADDR_3F (0x3F << 1)
#define LCD_COLS 16
#define LCD_ROWS 2

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
void LCD_PrintLine(uint8_t row, const char *str);
void LCD_DisplayTuning(LightColor_t color, uint8_t seconds);
void LCD_Task(void);

#endif
