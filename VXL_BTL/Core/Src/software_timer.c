/**
 ******************************************************************************
 * @file    software_timer.c
 * @brief   Multi-channel software timer implementation (zero HAL dependency).
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "software_timer.h"

/* Private state -------------------------------------------------------------*/
static uint32_t counter[SOFT_TIMER_COUNT];
static uint8_t  flag[SOFT_TIMER_COUNT];

/* Public API ----------------------------------------------------------------*/

void software_timer_init(void)
{
    for (uint32_t i = 0U; i < (uint32_t)SOFT_TIMER_COUNT; i++) {
        counter[i] = 0U;
        flag[i]    = 0U;
    }
}

void setTimer(SoftTimerId_t id, uint32_t duration_ms)
{
    if ((uint32_t)id >= (uint32_t)SOFT_TIMER_COUNT) {
        return;
    }

    uint32_t ticks = 1U;
    if (duration_ms > 0U) {
        ticks = ((duration_ms - 1U) / SOFT_TIMER_TICK_MS) + 1U;
    }

    counter[id] = ticks;
    flag[id]    = 0U;
}

void stopTimer(SoftTimerId_t id)
{
    if ((uint32_t)id >= (uint32_t)SOFT_TIMER_COUNT) {
        return;
    }

    counter[id] = 0U;
    flag[id]    = 0U;
}

uint8_t isTimerExpired(SoftTimerId_t id)
{
    if ((uint32_t)id >= (uint32_t)SOFT_TIMER_COUNT) {
        return 0U;
    }

    return flag[id];
}

void timerRun(void)
{
    for (uint32_t i = 0U; i < (uint32_t)SOFT_TIMER_COUNT; i++) {
        if (counter[i] > 0U) {
            counter[i]--;
            if (counter[i] == 0U) {
                flag[i] = 1U;
            }
        }
    }
}
