/**
 ******************************************************************************
 * @file    fsm_automatic.c
 * @brief   Automatic two-road traffic light finite state machine.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

/* Private state -------------------------------------------------------------*/
static AutoState_t  state     = AUTO_INIT;
static SystemMode_t last_mode = MODE_MANUAL;
static uint8_t      cd1       = 0U;
static uint8_t      cd2       = 0U;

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

static void print_two_digits(uint8_t v)
{
    if (v > 99U) {
        v = 99U;
    }
    lcd_print_char((char)('0' + (v / 10U)));
    lcd_print_char((char)('0' + (v % 10U)));
}

static void auto_draw(void)
{
    lcd_set_cursor(0U, 0U);
    lcd_print_str("AUTO 1:");
    lcd_print_char(color_to_char(traffic_get(TRAFFIC_ROAD_1)));
    print_two_digits(cd1);
    lcd_print_str(" 2:");
    lcd_print_char(color_to_char(traffic_get(TRAFFIC_ROAD_2)));
    print_two_digits(cd2);
}

static void auto_enter(AutoState_t s)
{
    TrafficColor_t c1;
    TrafficColor_t c2;
    uint8_t        duration_s;

    switch (s) {
        case AUTO_RED1_GREEN2:
            state      = AUTO_RED1_GREEN2;
            c1         = LIGHT_RED;
            c2         = LIGHT_GREEN;
            duration_s = time_green_s;
            cd1        = time_red_s;
            cd2        = time_green_s;
            break;

        case AUTO_RED1_AMBER2:
            state      = AUTO_RED1_AMBER2;
            c1         = LIGHT_RED;
            c2         = LIGHT_AMBER;
            duration_s = time_amber_s;
            cd1        = time_amber_s;
            cd2        = time_amber_s;
            break;

        case AUTO_GREEN1_RED2:
            state      = AUTO_GREEN1_RED2;
            c1         = LIGHT_GREEN;
            c2         = LIGHT_RED;
            duration_s = time_green_s;
            cd1        = time_green_s;
            cd2        = time_red_s;
            break;

        case AUTO_AMBER1_RED2:
            state      = AUTO_AMBER1_RED2;
            c1         = LIGHT_AMBER;
            c2         = LIGHT_RED;
            duration_s = time_amber_s;
            cd1        = time_amber_s;
            cd2        = time_amber_s;
            break;

        default:
            state      = AUTO_RED1_GREEN2;
            c1         = LIGHT_RED;
            c2         = LIGHT_GREEN;
            duration_s = time_green_s;
            cd1        = time_red_s;
            cd2        = time_green_s;
            break;
    }

    if (duration_s < TIME_MIN_S) {
        duration_s = TIME_MIN_S;
    }

    (void)traffic_set_pair(c1, c2);
    setTimer(TIMER_TRAFFIC, (uint32_t)duration_s * 1000U);
    setTimer(TIMER_COUNTDOWN, 1000U);
    auto_draw();
}

/* Public API ----------------------------------------------------------------*/

void fsm_automatic_init(void)
{
    state     = AUTO_INIT;
    last_mode = MODE_MANUAL;
    cd1       = 0U;
    cd2       = 0U;
}

void fsm_automatic_run(void)
{
    if (g_mode != MODE_AUTO) {
        last_mode = g_mode;
        return;
    }

    if ((last_mode != MODE_AUTO) || (state == AUTO_INIT)) {
        last_mode = MODE_AUTO;
        button_clear_events();
        auto_enter(AUTO_RED1_GREEN2);
        return;
    }

    if (isButtonPressed(0U) != 0U) {
        stopTimer(TIMER_TRAFFIC);
        stopTimer(TIMER_COUNTDOWN);
        g_mode    = MODE_MANUAL;
        last_mode = MODE_MANUAL;
        return;
    }

    if (isTimerExpired(TIMER_TRAFFIC) != 0U) {
        switch (state) {
            case AUTO_RED1_GREEN2:
                auto_enter(AUTO_RED1_AMBER2);
                break;
            case AUTO_RED1_AMBER2:
                auto_enter(AUTO_GREEN1_RED2);
                break;
            case AUTO_GREEN1_RED2:
                auto_enter(AUTO_AMBER1_RED2);
                break;
            case AUTO_AMBER1_RED2:
                auto_enter(AUTO_RED1_GREEN2);
                break;
            default:
                auto_enter(AUTO_RED1_GREEN2);
                break;
        }
        return;
    }

    if (isTimerExpired(TIMER_COUNTDOWN) != 0U) {
        setTimer(TIMER_COUNTDOWN, 1000U);
        if (cd1 > 1U) {
            cd1--;
        }
        if (cd2 > 1U) {
            cd2--;
        }
        auto_draw();
    }
}

AutoState_t fsm_automatic_get_state(void)
{
    return state;
}

uint8_t fsm_automatic_get_countdown(uint8_t road)
{
    if (road == TRAFFIC_ROAD_1) {
        return cd1;
    }
    if (road == TRAFFIC_ROAD_2) {
        return cd2;
    }
    return 0U;
}
