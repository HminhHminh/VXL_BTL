/**
 ******************************************************************************
 * @file    fsm_tuning.h
 * @brief   Timing duration adjustment finite state machine.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TUNE_INIT = 0,
    TUNE_RED,
    TUNE_GREEN,
    TUNE_AMBER
} TuningState_t;

void          fsm_tuning_init(void);
void          fsm_tuning_run(void);
TuningState_t fsm_tuning_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_FSM_TUNING_H_ */
