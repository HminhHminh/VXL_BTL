/**
 ******************************************************************************
 * @file    fsm_manual.c
 * @brief   Manual two-road traffic light finite state machine.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "fsm_manual.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

#define MANUAL_AMBER_MS 2000U

/* Private state -------------------------------------------------------------*/
static ManualState_t state     = MAN_INIT;
static SystemMode_t  last_mode = MODE_AUTO;

/* Private helpers -----------------------------------------------------------*/

static char color_to_char(TrafficColor_t color)
{
    switch (color) {
        case LIGHT_RED:   return 'R';
        case LIGHT_AMBER: return 'A';
        case LIGHT_GREEN: return 'G';
        case LIGHT_OFF:
        default:          return '-';
    }
}

static void manual_draw(void)
{
    lcd_set_cursor(0U, 0U);
    lcd_print_str("MAN  1:");
    lcd_print_char(color_to_char(traffic_get(TRAFFIC_ROAD_1)));
    lcd_print_str("   2:");
    lcd_print_char(color_to_char(traffic_get(TRAFFIC_ROAD_2)));
    lcd_print_str("  ");
}

static void manual_enter(ManualState_t s)
{
    TrafficColor_t c1 = LIGHT_RED;
    TrafficColor_t c2 = LIGHT_GREEN;

    switch (s) {
        case MAN_RED1_GREEN2:
            state = MAN_RED1_GREEN2;
            c1    = LIGHT_RED;
            c2    = LIGHT_GREEN;
            stopTimer(TIMER_TRAFFIC);
            break;

        case MAN_RED1_AMBER2:
            state = MAN_RED1_AMBER2;
            c1    = LIGHT_RED;
            c2    = LIGHT_AMBER;
            setTimer(TIMER_TRAFFIC, MANUAL_AMBER_MS);
            break;

        case MAN_GREEN1_RED2:
            state = MAN_GREEN1_RED2;
            c1    = LIGHT_GREEN;
            c2    = LIGHT_RED;
            stopTimer(TIMER_TRAFFIC);
            break;

        case MAN_AMBER1_RED2:
            state = MAN_AMBER1_RED2;
            c1    = LIGHT_AMBER;
            c2    = LIGHT_RED;
            setTimer(TIMER_TRAFFIC, MANUAL_AMBER_MS);
            break;

        default:
            state = MAN_RED1_GREEN2;
            c1    = LIGHT_RED;
            c2    = LIGHT_GREEN;
            stopTimer(TIMER_TRAFFIC);
            break;
    }

    (void)traffic_set_pair(c1, c2);
    manual_draw();
}

static void manual_enter_safe_from_current(void)
{
    TrafficColor_t r1 = traffic_get(TRAFFIC_ROAD_1);
    TrafficColor_t r2 = traffic_get(TRAFFIC_ROAD_2);

    /* Clear any pending short/long button events from the previous mode */
    button_clear_events();

    /* Preserve forward progression (never revert AMBER backwards to GREEN) */
    if (r1 == LIGHT_AMBER) {
        manual_enter(MAN_AMBER1_RED2);
    } else if (r2 == LIGHT_AMBER) {
        manual_enter(MAN_RED1_AMBER2);
    } else if (r1 == LIGHT_GREEN) {
        manual_enter(MAN_GREEN1_RED2);
    } else {
        manual_enter(MAN_RED1_GREEN2);
    }
}

/* Public API ----------------------------------------------------------------*/

void fsm_manual_init(void)
{
    state     = MAN_INIT;
    last_mode = MODE_AUTO;
}

void fsm_manual_run(void)
{
    if (g_mode != MODE_MANUAL) {
        last_mode = g_mode;
        return;
    }

    if ((last_mode != MODE_MANUAL) || (state == MAN_INIT)) {
        last_mode = MODE_MANUAL;
        manual_enter_safe_from_current();
        return;
    }

    if (isButtonPressed(0U) != 0U) {
        stopTimer(TIMER_TRAFFIC);
        g_mode    = MODE_TUNING;
        last_mode = MODE_TUNING;
        return;
    }

    switch (state) {
        case MAN_RED1_GREEN2:
            if (isButtonPressed(1U) != 0U) {
                manual_enter(MAN_RED1_AMBER2);
            }
            break;

        case MAN_RED1_AMBER2:
            /* Consume BTN_2 presses during amber so rapid clicks do not queue */
            (void)isButtonPressed(1U);
            if (isTimerExpired(TIMER_TRAFFIC) != 0U) {
                manual_enter(MAN_GREEN1_RED2);
            }
            break;

        case MAN_GREEN1_RED2:
            if (isButtonPressed(1U) != 0U) {
                manual_enter(MAN_AMBER1_RED2);
            }
            break;

        case MAN_AMBER1_RED2:
            (void)isButtonPressed(1U);
            if (isTimerExpired(TIMER_TRAFFIC) != 0U) {
                manual_enter(MAN_RED1_GREEN2);
            }
            break;

        default:
            manual_enter(MAN_RED1_GREEN2);
            break;
    }
}

ManualState_t fsm_manual_get_state(void)
{
    return state;
}
