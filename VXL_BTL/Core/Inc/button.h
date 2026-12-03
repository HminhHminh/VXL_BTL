/**
 ******************************************************************************
 * @file    button.h
 * @brief   Debounced 4-button input driver with short-press and long-press
 *          auto-repeat detection (10 ms scheduler scan).
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration -------------------------------------------------------------*/
/* Active-low buttons per announcement.pdf Section 3.3 (internal pull-ups enabled) */
#define BUTTON_COUNT             4U
#define BUTTON_PRESSED_LEVEL     GPIO_PIN_RESET
#define BUTTON_LONG_PRESS_MS     1000U
#define BUTTON_REPEAT_MS         200U

/* Public API (index 0..3 -> BTN_1..BTN_4) -----------------------------------*/
void    button_init(void);
void    button_read(void);                /* scheduler task, period 10 ms */
void    button_clear_events(void);        /* clear pending short/long flags on all buttons */
uint8_t isButtonPressed(uint8_t idx);     /* 1 once per press (self-clearing) */
uint8_t isButtonLongPressed(uint8_t idx); /* 1 once after held 1 s, then once every 200 ms while held (self-clearing) */
uint8_t isButtonShortReleased(uint8_t idx); /* 1 once when released before the long-press threshold (self-clearing) */
uint8_t isButtonHeld(uint8_t idx);        /* 1 while debounced state is pressed (not clearing) */

#ifdef __cplusplus
}
#endif

#endif /* INC_BUTTON_H_ */
