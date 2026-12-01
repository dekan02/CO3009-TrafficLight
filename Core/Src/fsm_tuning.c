#include "global.h"

#define TUNING_ERROR_TICKS SEC_TO_TICKS(2)

static LightColor_t edit_color;
static uint8_t edit_red;
static uint8_t edit_green;
static uint8_t edit_yellow;
static uint8_t show_error;

static uint8_t *current_value(void)
{
    if (edit_color == LIGHT_RED) {
        return &edit_red;
    }
    if (edit_color == LIGHT_GREEN) {
        return &edit_green;
    }
    return &edit_yellow;
}

static void show_light(void)
{
    TL_Set(ROAD_1, edit_color);
    TL_Set(ROAD_2, LIGHT_OFF);
}

static uint8_t is_valid(void)
{
    if (edit_red < TIME_MIN || edit_green < TIME_MIN || edit_yellow < TIME_MIN) {
        return 0;
    }
    if (edit_red > TIME_MAX || edit_green > TIME_MAX || edit_yellow > TIME_MAX) {
        return 0;
    }
    return edit_red == edit_green + edit_yellow;
}

static void next_color(void)
{
    if (edit_color == LIGHT_RED) {
        edit_color = LIGHT_GREEN;
    } else if (edit_color == LIGHT_GREEN) {
        edit_color = LIGHT_YELLOW;
    } else {
        edit_color = LIGHT_RED;
    }
    show_light();
}

static void update_lcd(void)
{
    if (show_error) {
        LCD_PrintLine(0, "INVALID VALUES");
        LCD_PrintLine(1, "RED=GREEN+YELLOW");
    } else {
        LCD_DisplayTuning(edit_color, *current_value());
    }
}

void fsm_tuning_init(void)
{
    edit_red = g_time_red;
    edit_green = g_time_green;
    edit_yellow = g_time_yellow;
    edit_color = LIGHT_RED;
    show_error = 0;
    Button_IsPressed(BTN_1);
    Button_IsPressed(BTN_2);
    Button_IsPressed(BTN_3);
    Button_IsPressed(BTN_4);
    show_light();
    update_lcd();
}

void fsm_tuning_run(void)
{
    if (g_mode != MODE_TUNING) {
        return;
    }

    uint8_t btn_confirm = Button_IsPressed(BTN_1);
    uint8_t btn_select = Button_IsPressed(BTN_2);
    uint8_t btn_up = Button_IsPressed(BTN_3);
    uint8_t btn_down = Button_IsPressed(BTN_4);

    if (show_error && Timer_IsExpired(TIMER_TUNING)) {
        show_error = 0;
    }

    if (btn_select) {
        next_color();
        show_error = 0;
    }

    uint8_t *value = current_value();

    if (btn_up && *value < TIME_MAX) {
        (*value)++;
        show_error = 0;
    }
    if (btn_down && *value > TIME_MIN) {
        (*value)--;
        show_error = 0;
    }

    if (btn_confirm) {
        if (is_valid()) {
            g_time_red = edit_red;
            g_time_green = edit_green;
            g_time_yellow = edit_yellow;
            g_mode = MODE_AUTO;
            fsm_auto_init();
            return;
        }
        show_error = 1;
        Timer_Set(TIMER_TUNING, TUNING_ERROR_TICKS);
    }

    update_lcd();
}
