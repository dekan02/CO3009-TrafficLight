#include <stdio.h>
#include <string.h>
#include "lcd.h"

#define LCD_RS 0x01
#define LCD_EN 0x04
#define LCD_BL 0x08

extern I2C_HandleTypeDef hi2c1;

static uint8_t lcd_addr = LCD_ADDR_27;
static char prev_line[LCD_ROWS][LCD_COLS + 1];

static void lcd_send_nibble(uint8_t nibble, uint8_t mode)
{
    uint8_t data[2];
    uint8_t base = (nibble & 0xF0) | mode | LCD_BL;

    data[0] = base | LCD_EN;
    data[1] = base;
    HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, data, 2, 10);
}

static void lcd_send_byte(uint8_t val, uint8_t mode)
{
    uint8_t data[4];
    uint8_t high = (val & 0xF0) | mode | LCD_BL;
    uint8_t low = ((uint8_t)(val << 4) & 0xF0) | mode | LCD_BL;

    data[0] = high | LCD_EN;
    data[1] = high;
    data[2] = low | LCD_EN;
    data[3] = low;
    HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, data, 4, 10);
}

static void lcd_send_cmd(uint8_t cmd)
{
    lcd_send_byte(cmd, 0);
}

static void lcd_send_data(uint8_t ch)
{
    lcd_send_byte(ch, LCD_RS);
}

static void lcd_invalidate_cache(void)
{
    memset(prev_line, 0, sizeof(prev_line));
}

void LCD_Init(void)
{
    if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_27, 2, 20) == HAL_OK) {
        lcd_addr = LCD_ADDR_27;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_3F, 2, 20) == HAL_OK) {
        lcd_addr = LCD_ADDR_3F;
    } else {
        lcd_addr = LCD_ADDR_27;
    }

    HAL_Delay(50);
    lcd_send_nibble(0x30, 0);
    HAL_Delay(5);
    lcd_send_nibble(0x30, 0);
    HAL_Delay(1);
    lcd_send_nibble(0x30, 0);
    HAL_Delay(1);
    lcd_send_nibble(0x20, 0);
    HAL_Delay(1);

    lcd_send_cmd(0x28);
    lcd_send_cmd(0x08);
    lcd_send_cmd(0x01);
    HAL_Delay(2);
    lcd_send_cmd(0x06);
    lcd_send_cmd(0x0C);

    lcd_invalidate_cache();
}

void LCD_Clear(void)
{
    lcd_send_cmd(0x01);
    HAL_Delay(2);
    lcd_invalidate_cache();
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    if (row >= LCD_ROWS) {
        row = LCD_ROWS - 1;
    }
    if (col >= LCD_COLS) {
        col = LCD_COLS - 1;
    }
    lcd_send_cmd((uint8_t)((row == 0 ? 0x80 : 0xC0) | col));
}

void LCD_Print(const char *str)
{
    if (str == 0) {
        return;
    }
    while (*str) {
        lcd_send_data((uint8_t)*str++);
    }
}

void LCD_PrintLine(uint8_t row, const char *str)
{
    char buf[LCD_COLS + 1];
    uint8_t i = 0;

    if (row >= LCD_ROWS || str == 0) {
        return;
    }

    while (i < LCD_COLS && str[i] != '\0') {
        buf[i] = str[i];
        i++;
    }
    while (i < LCD_COLS) {
        buf[i] = ' ';
        i++;
    }
    buf[LCD_COLS] = '\0';

    if (memcmp(buf, prev_line[row], LCD_COLS) == 0) {
        return;
    }

    LCD_SetCursor(row, 0);
    LCD_Print(buf);
    memcpy(prev_line[row], buf, LCD_COLS + 1);
}

static void lcd_display_env(void)
{
    char buf[LCD_COLS + 1];
    int16_t temp_x10 = (int16_t)(g_temp * 10.0f + (g_temp >= 0.0f ? 0.5f : -0.5f));
    int16_t t_abs = temp_x10 < 0 ? -temp_x10 : temp_x10;
    int16_t t_int = t_abs / 10;
    int16_t t_dec = t_abs % 10;
    int16_t humi_int = (int16_t)(g_humi + 0.5f);

    if (humi_int < 0) {
        humi_int = 0;
    } else if (humi_int > 100) {
        humi_int = 100;
    }

    if (temp_x10 < 0) {
        snprintf(buf, sizeof(buf), "T:-%d.%dC H:%d%%", t_int, t_dec, humi_int);
    } else {
        snprintf(buf, sizeof(buf), "T:%d.%dC H:%d%%", t_int, t_dec, humi_int);
    }

    LCD_PrintLine(1, buf);
}

void LCD_DisplayTuning(LightColor_t color, uint8_t seconds)
{
    char line0[LCD_COLS + 1];
    char line1[LCD_COLS + 1];
    const char *name;

    switch (color) {
    case LIGHT_RED:
        name = "RED";
        break;
    case LIGHT_GREEN:
        name = "GREEN";
        break;
    case LIGHT_YELLOW:
        name = "YELLOW";
        break;
    default:
        name = "NONE";
        break;
    }

    snprintf(line0, sizeof(line0), "TUNE: %s", name);
    snprintf(line1, sizeof(line1), "Time: %02u s", (unsigned int)seconds);

    LCD_PrintLine(0, line0);
    LCD_PrintLine(1, line1);
}

void LCD_Task(void)
{
    if (g_mode == MODE_AUTO) {
        LCD_PrintLine(0, "MODE: AUTO");
        lcd_display_env();
    } else if (g_mode == MODE_MANUAL) {
        LCD_PrintLine(0, "MODE: MANUAL");
        lcd_display_env();
    }
}
