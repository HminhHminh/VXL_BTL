/**
 ******************************************************************************
 * @file    global.c
 * @brief   Shared application state definitions and initialization.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "global.h"

/* Shared Global State -------------------------------------------------------*/
SystemMode_t g_mode       = MODE_AUTO;
uint8_t      time_red_s   = TIME_RED_DEFAULT_S;
uint8_t      time_green_s = TIME_GREEN_DEFAULT_S;
uint8_t      time_amber_s = TIME_AMBER_DEFAULT_S;

/* Public API ----------------------------------------------------------------*/

void global_init(void)
{
    g_mode       = MODE_AUTO;
    time_red_s   = TIME_RED_DEFAULT_S;
    time_green_s = TIME_GREEN_DEFAULT_S;
    time_amber_s = TIME_AMBER_DEFAULT_S;
}
