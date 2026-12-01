/**
 ******************************************************************************
 * @file    fsm_manual.h
 * @brief   Manual two-road traffic light finite state machine.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MAN_INIT = 0,
    MAN_RED1_GREEN2,
    MAN_RED1_AMBER2,
    MAN_GREEN1_RED2,
    MAN_AMBER1_RED2
} ManualState_t;

void          fsm_manual_init(void);
void          fsm_manual_run(void);
ManualState_t fsm_manual_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_FSM_MANUAL_H_ */
