#include "global.h"

#define MANUAL_TIMEOUT_SEC 30

static uint8_t returning_to_auto = 0;

static void enter_state(LightState_t next)
{
    g_light_state = next;

    switch (g_light_state) {
    case LIGHT_STATE_R1_GREEN:
        TL_Set(ROAD_1, LIGHT_GREEN);
        TL_Set(ROAD_2, LIGHT_RED);
        Timer_Set(TIMER_MANUAL, SEC_TO_TICKS(MANUAL_TIMEOUT_SEC));
        break;
    case LIGHT_STATE_R1_YELLOW:
        TL_Set(ROAD_1, LIGHT_YELLOW);
        TL_Set(ROAD_2, LIGHT_RED);
        Timer_Set(TIMER_MANUAL, SEC_TO_TICKS(g_time_yellow));
        break;
    case LIGHT_STATE_R2_GREEN:
        TL_Set(ROAD_1, LIGHT_RED);
        TL_Set(ROAD_2, LIGHT_GREEN);
        Timer_Set(TIMER_MANUAL, SEC_TO_TICKS(MANUAL_TIMEOUT_SEC));
        break;
    case LIGHT_STATE_R2_YELLOW:
        TL_Set(ROAD_1, LIGHT_RED);
        TL_Set(ROAD_2, LIGHT_YELLOW);
        Timer_Set(TIMER_MANUAL, SEC_TO_TICKS(g_time_yellow));
        break;
    default:
        g_light_state = LIGHT_STATE_R1_GREEN;
        TL_Set(ROAD_1, LIGHT_GREEN);
        TL_Set(ROAD_2, LIGHT_RED);
        Timer_Set(TIMER_MANUAL, SEC_TO_TICKS(MANUAL_TIMEOUT_SEC));
        break;
    }
}

void fsm_manual_init(void)
{
    returning_to_auto = 0;
    Button_IsPressed(BTN_2);
    enter_state(g_light_state);
}

void fsm_manual_run(void)
{
    if (g_mode != MODE_MANUAL) {
        return;
    }

    uint8_t btn2_pressed = Button_IsPressed(BTN_2);

    switch (g_light_state) {
    case LIGHT_STATE_R1_GREEN:
        if (btn2_pressed) {
            enter_state(LIGHT_STATE_R1_YELLOW);
        } else if (Timer_IsExpired(TIMER_MANUAL)) {
            g_mode = MODE_AUTO;
            fsm_auto_init();
        }
        break;

    case LIGHT_STATE_R1_YELLOW:
        if (Timer_IsExpired(TIMER_MANUAL)) {
            enter_state(LIGHT_STATE_R2_GREEN);
        }
        break;

    case LIGHT_STATE_R2_GREEN:
        if (btn2_pressed) {
            enter_state(LIGHT_STATE_R2_YELLOW);
        } else if (Timer_IsExpired(TIMER_MANUAL)) {
            returning_to_auto = 1;
            enter_state(LIGHT_STATE_R2_YELLOW);
        }
        break;

    case LIGHT_STATE_R2_YELLOW:
        if (btn2_pressed) {
            returning_to_auto = 0;
        }
        if (Timer_IsExpired(TIMER_MANUAL)) {
            if (returning_to_auto) {
                returning_to_auto = 0;
                g_mode = MODE_AUTO;
                fsm_auto_init();
            } else {
                enter_state(LIGHT_STATE_R1_GREEN);
            }
        }
        break;
    }
}
