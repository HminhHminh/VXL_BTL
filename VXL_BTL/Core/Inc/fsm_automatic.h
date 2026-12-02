/**
 ******************************************************************************
 * @file    fsm_automatic.h
 * @brief   Automatic two-road traffic light finite state machine interface.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_FSM_AUTOMATIC_H_
#define INC_FSM_AUTOMATIC_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Automatic FSM States ------------------------------------------------------*/
typedef enum {
    AUTO_INIT = 0,
    AUTO_RED1_GREEN2,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2
} AutoState_t;

/* Public API ----------------------------------------------------------------*/
void        fsm_automatic_init(void);                  /* state = AUTO_INIT, last_mode = MODE_MANUAL (forces entry) */
void        fsm_automatic_run(void);                   /* scheduler task, period 10 ms */
AutoState_t fsm_automatic_get_state(void);
uint8_t     fsm_automatic_get_countdown(uint8_t road); /* seconds left of current color, road 1 or 2; 0 otherwise */

#ifdef __cplusplus
}
#endif

#endif /* INC_FSM_AUTOMATIC_H_ */
