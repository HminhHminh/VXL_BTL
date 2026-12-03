/**
 ******************************************************************************
 * @file    button.c
 * @brief   Debounced 4-button input driver implementation.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "button.h"

/* Private defines -----------------------------------------------------------*/
#define BUTTON_TICK_MS           10U
#define BUTTON_LONG_PRESS_TICKS  (BUTTON_LONG_PRESS_MS / BUTTON_TICK_MS)
#define BUTTON_REPEAT_TICKS      (BUTTON_REPEAT_MS / BUTTON_TICK_MS)

/* Private types -------------------------------------------------------------*/
typedef struct {
    GPIO_PinState reg0;
    GPIO_PinState reg1;
    GPIO_PinState reg2;
    GPIO_PinState stable;
    uint16_t      hold_ticks;
    uint8_t       long_triggered;
    uint8_t       pressed_flag;
    uint8_t       long_flag;
    uint8_t       short_release_flag;
} ButtonState_t;

/* Pin mapping (index 0..3 -> BTN_1..BTN_4) ----------------------------------*/
static GPIO_TypeDef *const btn_port[BUTTON_COUNT] = {
    BTN_1_GPIO_Port,
    BTN_2_GPIO_Port,
    BTN_3_GPIO_Port,
    BTN_4_GPIO_Port
};

static const uint16_t btn_pin[BUTTON_COUNT] = {
    BTN_1_Pin,
    BTN_2_Pin,
    BTN_3_Pin,
    BTN_4_Pin
};

/* Private state -------------------------------------------------------------*/
static ButtonState_t btn_state[BUTTON_COUNT];

/* Public API ----------------------------------------------------------------*/

void button_init(void)
{
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        GPIO_PinState level = HAL_GPIO_ReadPin(btn_port[i], btn_pin[i]);
        btn_state[i].reg0           = level;
        btn_state[i].reg1           = level;
        btn_state[i].reg2           = level;
        btn_state[i].stable         = level;
        btn_state[i].hold_ticks     = 0U;
        btn_state[i].long_triggered = 0U;
        btn_state[i].pressed_flag   = 0U;
        btn_state[i].long_flag      = 0U;
        btn_state[i].short_release_flag = 0U;
    }
}

void button_read(void)
{
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        btn_state[i].reg0 = btn_state[i].reg1;
        btn_state[i].reg1 = btn_state[i].reg2;
        btn_state[i].reg2 = HAL_GPIO_ReadPin(btn_port[i], btn_pin[i]);

        if ((btn_state[i].reg0 == btn_state[i].reg1) &&
            (btn_state[i].reg1 == btn_state[i].reg2)) {
            if (btn_state[i].stable != btn_state[i].reg2) {
                /* Released before the long-press threshold -> short tap */
                if ((btn_state[i].stable == BUTTON_PRESSED_LEVEL) &&
                    (btn_state[i].long_triggered == 0U)) {
                    btn_state[i].short_release_flag = 1U;
                }
                btn_state[i].stable         = btn_state[i].reg2;
                btn_state[i].hold_ticks     = 0U;
                btn_state[i].long_triggered = 0U;
                if (btn_state[i].stable == BUTTON_PRESSED_LEVEL) {
                    btn_state[i].pressed_flag = 1U;
                } else {
                    btn_state[i].long_flag    = 0U;
                }
            } else if (btn_state[i].stable == BUTTON_PRESSED_LEVEL) {
                btn_state[i].hold_ticks++;
                if (btn_state[i].long_triggered == 0U) {
                    if (btn_state[i].hold_ticks >= BUTTON_LONG_PRESS_TICKS) {
                        btn_state[i].long_flag      = 1U;
                        btn_state[i].long_triggered = 1U;
                        btn_state[i].hold_ticks     = 0U;
                    }
                } else {
                    if (btn_state[i].hold_ticks >= BUTTON_REPEAT_TICKS) {
                        btn_state[i].long_flag  = 1U;
                        btn_state[i].hold_ticks = 0U;
                    }
                }
            }
        }
    }
}

void button_clear_events(void)
{
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        btn_state[i].pressed_flag       = 0U;
        btn_state[i].long_flag          = 0U;
        btn_state[i].short_release_flag = 0U;
    }
}

uint8_t isButtonShortReleased(uint8_t idx)
{
    if (idx >= BUTTON_COUNT) {
        return 0U;
    }

    if (btn_state[idx].short_release_flag != 0U) {
        btn_state[idx].short_release_flag = 0U;
        return 1U;
    }

    return 0U;
}

uint8_t isButtonPressed(uint8_t idx)
{
    if (idx >= BUTTON_COUNT) {
        return 0U;
    }

    if (btn_state[idx].pressed_flag != 0U) {
        btn_state[idx].pressed_flag = 0U;
        return 1U;
    }

    return 0U;
}

uint8_t isButtonLongPressed(uint8_t idx)
{
    if (idx >= BUTTON_COUNT) {
        return 0U;
    }

    if (btn_state[idx].long_flag != 0U) {
        btn_state[idx].long_flag = 0U;
        return 1U;
    }

    return 0U;
}

uint8_t isButtonHeld(uint8_t idx)
{
    if (idx >= BUTTON_COUNT) {
        return 0U;
    }

    return (btn_state[idx].stable == BUTTON_PRESSED_LEVEL) ? 1U : 0U;
}
