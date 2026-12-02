/**
 ******************************************************************************
 * @file    global.h
 * @brief   Shared application state and timing configuration for traffic light
 *          finite state machines.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* System Operating Modes ----------------------------------------------------*/
typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
} SystemMode_t;

/* Traffic Phase Duration Bounds & Defaults (seconds) ------------------------*/
#define TIME_MIN_S            1U
#define TIME_MAX_S            99U
#define TIME_RED_DEFAULT_S    5U
#define TIME_GREEN_DEFAULT_S  3U
#define TIME_AMBER_DEFAULT_S  2U
/* Invariant kept by fsm_tuning: time_red_s == time_green_s + time_amber_s */

/* Shared Global State -------------------------------------------------------*/
extern SystemMode_t g_mode;
extern uint8_t      time_red_s;
extern uint8_t      time_green_s;
extern uint8_t      time_amber_s;

/* Public API ----------------------------------------------------------------*/
void global_init(void);   /* g_mode = MODE_AUTO, durations = defaults */

#ifdef __cplusplus
}
#endif

#endif /* INC_GLOBAL_H_ */
