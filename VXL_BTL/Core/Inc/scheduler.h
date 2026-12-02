/**
 ******************************************************************************
 * @file    scheduler.h
 * @brief   Cooperative O(1) Delta-Queue Task Scheduler interface.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration -------------------------------------------------------------*/
#define SCH_MAX_TASKS    16U
#define SCH_TICK_MS      10U

/* Status / ID Constants -----------------------------------------------------*/
#define SCH_NO_TASK_ID   0U
#define SCH_DELETE_OK    1U
#define SCH_DELETE_ERR   0U

/* Task Control Block (matches announcement.pdf Section 4.1) -----------------*/
typedef struct {
    void     (*pTask)(void); /* Pointer to the task function */
    uint32_t Delay;          /* Remaining ticks (relative to previous task) */
    uint32_t Period;         /* Period in ticks; 0 = one-shot task */
    uint8_t  RunMe;          /* Flag: task ready to run */
    uint32_t TaskID;         /* Unique non-zero task identifier */
} sTask;

/* Core Scheduler API (mandatory signatures from announcement.pdf) -----------*/
void     SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Update(void);         /* Called in 10 ms timer ISR — strictly O(1) */
void     SCH_Dispatch_Tasks(void); /* Called in main while(1) superloop */

/* Diagnostic Helpers (for testing & Live Expressions) -----------------------*/
uint8_t  SCH_Get_Task_Count(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_SCHEDULER_H_ */

