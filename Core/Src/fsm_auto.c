#include "global.h"

static void enter_state(LightState_t next)
{
    g_light_state = next;

    switch (g_light_state) {
    case LIGHT_STATE_R1_GREEN:
        TL_Set(ROAD_1, LIGHT_GREEN);
        TL_Set(ROAD_2, LIGHT_RED);
        Timer_Set(TIMER_AUTO, SEC_TO_TICKS(g_time_green));
        break;
    case LIGHT_STATE_R1_YELLOW:
        TL_Set(ROAD_1, LIGHT_YELLOW);
        TL_Set(ROAD_2, LIGHT_RED);
        Timer_Set(TIMER_AUTO, SEC_TO_TICKS(g_time_yellow));
        break;
    case LIGHT_STATE_R2_GREEN:
        TL_Set(ROAD_1, LIGHT_RED);
        TL_Set(ROAD_2, LIGHT_GREEN);
        Timer_Set(TIMER_AUTO, SEC_TO_TICKS(g_time_green));
        break;
    case LIGHT_STATE_R2_YELLOW:
        TL_Set(ROAD_1, LIGHT_RED);
        TL_Set(ROAD_2, LIGHT_YELLOW);
        Timer_Set(TIMER_AUTO, SEC_TO_TICKS(g_time_yellow));
        break;
    }
}

void fsm_auto_init(void)
{
    enter_state(LIGHT_STATE_R1_GREEN);
}

void fsm_auto_run(void)
{
    if (g_mode != MODE_AUTO) {
        return;
    }

    if (!Timer_IsExpired(TIMER_AUTO)) {
        return;
    }

    switch (g_light_state) {
    case LIGHT_STATE_R1_GREEN:
        enter_state(LIGHT_STATE_R1_YELLOW);
        break;
    case LIGHT_STATE_R1_YELLOW:
        enter_state(LIGHT_STATE_R2_GREEN);
        break;
    case LIGHT_STATE_R2_GREEN:
        enter_state(LIGHT_STATE_R2_YELLOW);
        break;
    case LIGHT_STATE_R2_YELLOW:
        enter_state(LIGHT_STATE_R1_GREEN);
        break;
    }
}
