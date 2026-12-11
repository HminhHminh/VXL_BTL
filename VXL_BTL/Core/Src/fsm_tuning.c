/**
 ******************************************************************************
 * @file    fsm_tuning.c
 * @brief   Timing duration adjustment finite state machine.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "fsm_tuning.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

#define TUNE_BLINK_MS     250U  /* 2 Hz blink of the selected colour in tuning mode */
#define TUNE_FEEDBACK_MS  1500U

/* Private state -------------------------------------------------------------*/
static TuningState_t state        = TUNE_INIT;
static SystemMode_t  last_mode    = MODE_AUTO;
static uint8_t       tmp_red_s    = TIME_RED_DEFAULT_S;
static uint8_t       tmp_green_s  = TIME_GREEN_DEFAULT_S;
static uint8_t       tmp_amber_s  = TIME_AMBER_DEFAULT_S;
static uint8_t       blink_on     = 1U;
static uint8_t       showing_msg  = 0U;
static uint8_t       confirm_latched = 0U;

/* Private helpers -----------------------------------------------------------*/

static void print_two_digits(uint8_t v)
{
    if (v > 99U) {
        v = 99U;
    }
    lcd_print_char((char)('0' + (v / 10U)));
    lcd_print_char((char)('0' + (v % 10U)));
}

static void tuning_draw(void)
{
    const char *label = "RED";
    uint8_t     val   = tmp_red_s;

    if (state == TUNE_GREEN) {
        label = "GRN";
        val   = tmp_green_s;
    } else if (state == TUNE_AMBER) {
        label = "AMB";
        val   = tmp_amber_s;
    }

    lcd_set_cursor(0U, 0U);
    lcd_print_str("TUN ");
    lcd_print_str(label);
    lcd_print_str(":");
    print_two_digits(val);
    lcd_print_str("s      ");
}

static void tuning_enter(void)
{
    tmp_red_s   = time_red_s;
    tmp_green_s = time_green_s;
    tmp_amber_s = time_amber_s;
    state       = TUNE_RED;
    blink_on    = 1U;
    showing_msg = 0U;

    button_clear_events();

    /* Selected colour starts as RED: both roads RED, written as a safe pair. */
    (void)traffic_set_pair(LIGHT_RED, LIGHT_RED);
    setTimer(TIMER_BLINK, TUNE_BLINK_MS);
    stopTimer(TIMER_LCD);
    tuning_draw();
}

/* Colour of the duration being edited: RED, GREEN or AMBER. */
static TrafficColor_t selected_color(void)
{
    switch (state) {
        case TUNE_GREEN: return LIGHT_GREEN;
        case TUNE_AMBER: return LIGHT_AMBER;
        case TUNE_RED:
        default:         return LIGHT_RED;
    }
}

/* Drive both roads with the selected colour (blink_on) or OFF.
 * Maintenance display only: both roads show the same colour on purpose. */
static void tuning_show_lights(void)
{
    TrafficColor_t c = (blink_on != 0U) ? selected_color() : LIGHT_OFF;
    traffic_set(TRAFFIC_ROAD_1, c);
    traffic_set(TRAFFIC_ROAD_2, c);
}

static void tuning_blink_update(void)
{
    if (isTimerExpired(TIMER_BLINK) != 0U) {
        setTimer(TIMER_BLINK, TUNE_BLINK_MS);
        blink_on = (blink_on == 0U) ? 1U : 0U;
        tuning_show_lights();
    }
}

static uint8_t *active_tmp_ptr(void)
{
    switch (state) {
        case TUNE_RED:   return &tmp_red_s;
        case TUNE_GREEN: return &tmp_green_s;
        case TUNE_AMBER: return &tmp_amber_s;
        default:         return &tmp_red_s;
    }
}

static uint8_t is_valid_config(void)
{
    if ((tmp_red_s   < TIME_MIN_S) || (tmp_red_s   > TIME_MAX_S)) return 0U;
    if ((tmp_green_s < TIME_MIN_S) || (tmp_green_s > TIME_MAX_S)) return 0U;
    if ((tmp_amber_s < TIME_MIN_S) || (tmp_amber_s > TIME_MAX_S)) return 0U;
    return ((uint16_t)tmp_red_s == ((uint16_t)tmp_green_s + (uint16_t)tmp_amber_s)) ? 1U : 0U;
}

/* Public API ----------------------------------------------------------------*/

void fsm_tuning_init(void)
{
    state       = TUNE_INIT;
    last_mode   = MODE_AUTO;
    tmp_red_s   = time_red_s;
    tmp_green_s = time_green_s;
    tmp_amber_s = time_amber_s;
    blink_on    = 1U;
    showing_msg = 0U;
}

void fsm_tuning_run(void)
{
    if (g_mode != MODE_TUNING) {
        last_mode = g_mode;
        return;
    }

    if ((last_mode != MODE_TUNING) || (state == TUNE_INIT)) {
        last_mode = MODE_TUNING;
        tuning_enter();
        return;
    }

    /* BTN_1: exit to AUTO immediately (unsaved tmp_* are discarded) */
    if (isButtonPressed(0U) != 0U) {
        stopTimer(TIMER_BLINK);
        stopTimer(TIMER_LCD);
        showing_msg = 0U;
        g_mode      = MODE_AUTO;
        last_mode   = MODE_AUTO;
        return;
    }

    tuning_blink_update();

    if ((showing_msg != 0U) && (isTimerExpired(TIMER_LCD) != 0U)) {
        showing_msg = 0U;
        stopTimer(TIMER_LCD);
        tuning_draw();
    }

    /* BTN_2: cycle RED -> GREEN -> AMBER */
    if (isButtonPressed(1U) != 0U) {
        (void)isButtonLongPressed(2U);
        if (state == TUNE_RED) {
            state = TUNE_GREEN;
        } else if (state == TUNE_GREEN) {
            state = TUNE_AMBER;
        } else {
            state = TUNE_RED;
        }
        /* Show the newly selected colour at once and restart the blink phase. */
        blink_on = 1U;
        setTimer(TIMER_BLINK, TUNE_BLINK_MS);
        tuning_show_lights();
        showing_msg = 0U;
        stopTimer(TIMER_LCD);
        tuning_draw();
        return;
    }

    /* BTN_3: increment (+1 s), hold for fast repeat; wrap TIME_MAX_S -> TIME_MIN_S */
    if ((isButtonPressed(2U) != 0U) || (isButtonLongPressed(2U) != 0U)) {
        uint8_t *val = active_tmp_ptr();
        *val = (*val >= TIME_MAX_S) ? TIME_MIN_S : (uint8_t)(*val + 1U);
        showing_msg = 0U;
        stopTimer(TIMER_LCD);
        tuning_draw();
        return;
    }

    /* BTN_4 short tap (< 1 s): decrement (-1 s); wrap TIME_MIN_S -> TIME_MAX_S */
    if (isButtonShortReleased(3U) != 0U) {
        uint8_t *val = active_tmp_ptr();
        *val = (*val <= TIME_MIN_S) ? TIME_MAX_S : (uint8_t)(*val - 1U);
        showing_msg = 0U;
        stopTimer(TIMER_LCD);
        tuning_draw();
        return;
    }

    /* BTN_4 held >= 1 s: confirm & validate (time_red == time_green + time_amber).
     * Repeat events while still held are ignored (one save per hold). */
    if (isButtonHeld(3U) == 0U) {
        confirm_latched = 0U;
    }
    if ((isButtonLongPressed(3U) != 0U) && (confirm_latched == 0U)) {
        confirm_latched = 1U;
        lcd_set_cursor(0U, 0U);
        if (is_valid_config() != 0U) {
            time_red_s   = tmp_red_s;
            time_green_s = tmp_green_s;
            time_amber_s = tmp_amber_s;
            lcd_print_str("TUN SAVED!      ");
        } else {
            lcd_print_str("ERR: R!=G+A     ");
        }
        showing_msg = 1U;
        setTimer(TIMER_LCD, TUNE_FEEDBACK_MS);
    }
}

TuningState_t fsm_tuning_get_state(void)
{
    return state;
}
