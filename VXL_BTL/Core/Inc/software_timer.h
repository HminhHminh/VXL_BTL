/**
 ******************************************************************************
 * @file    software_timer.h
 * @brief   Multi-channel software timer module driven by a 10 ms tick.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration -------------------------------------------------------------*/
#define SOFT_TIMER_TICK_MS  10U

/* Timer Channels ------------------------------------------------------------*/
typedef enum {
    TIMER_TRAFFIC = 0,   /* traffic phase timing (FSMs)      */
    TIMER_COUNTDOWN,     /* 1 s countdown tick (FSMs)        */
    TIMER_BLINK,         /* blinking in tuning mode          */
    TIMER_LCD,           /* LCD content refresh              */
    TIMER_TEST,          /* demo / smoke test                */
    SOFT_TIMER_COUNT
} SoftTimerId_t;

/* Public API ----------------------------------------------------------------*/
void    software_timer_init(void);                        /* all stopped, flags 0 */
void    setTimer(SoftTimerId_t id, uint32_t duration_ms); /* ticks = ceil(ms/10), min 1; clears flag */
void    stopTimer(SoftTimerId_t id);                      /* counter 0, flag 0 */
uint8_t isTimerExpired(SoftTimerId_t id);                 /* returns flag; flag stays 1 until setTimer/stopTimer */
void    timerRun(void);                                   /* scheduler task, period 10 ms */

#ifdef __cplusplus
}
#endif

#endif /* INC_SOFTWARE_TIMER_H_ */
