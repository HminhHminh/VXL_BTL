/**
 ******************************************************************************
 * @file    scheduler.c
 * @brief   Cooperative O(1) Delta-Queue Task Scheduler (Sorted Static Array).
 *
 * Design Notes (for Report Section 3 / Step 4):
 * - Uses a static sorted array (`SCH_tasks_G[SCH_MAX_TASKS]`) storing relative
 *   `Delay` values (delta queue).
 * - Static array avoids heap allocation (`malloc`/`free`), eliminating memory
 *   fragmentation and guaranteeing deterministic RAM footprint on STM32F103RB.
 * - `SCH_Update()` runs in strict O(1) time inside the 10 ms TIM2 ISR by only
 *   updating the head element `SCH_tasks_G[0]`.
 * - Periodic tasks retain their original `TaskID` when re-inserted so callers
 *   can reliably cancel periodic tasks via `SCH_Delete_Task(taskID)` at any time.
 ******************************************************************************
 */

#include "scheduler.h"
#include "stm32f1xx_hal.h"
#include <stddef.h>

/* Private state -------------------------------------------------------------*/
static sTask            SCH_tasks_G[SCH_MAX_TASKS];
static volatile uint8_t SCH_count   = 0U;
static uint32_t         SCH_next_id = 1U;

/* Critical-section helpers (safe from both Thread mode and ISR) -------------*/
static inline uint32_t sch_enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void sch_exit_critical(uint32_t primask)
{
    if (primask == 0U) {
        __enable_irq();
    }
}

/* Generate a unique non-zero TaskID not currently active in SCH_tasks_G -----*/
static uint32_t sch_alloc_task_id(void)
{
    for (uint32_t attempts = 0U; attempts <= SCH_MAX_TASKS; attempts++) {
        uint32_t candidate = SCH_next_id++;
        if (SCH_next_id == SCH_NO_TASK_ID || SCH_next_id == 0xFFFFFFFFUL) {
            SCH_next_id = 1U;
        }
        uint8_t in_use = 0U;
        uint8_t count  = SCH_count;
        for (uint8_t i = 0U; i < count; i++) {
            if (SCH_tasks_G[i].TaskID == candidate) {
                in_use = 1U;
                break;
            }
        }
        if (!in_use && candidate != SCH_NO_TASK_ID) {
            return candidate;
        }
    }
    return SCH_NO_TASK_ID;
}

/* Internal sorted delta-queue insertion (caller holds critical section) -----*/
static uint8_t sch_insert_locked(void (*pFunc)(void),
                                 uint32_t delay,
                                 uint32_t period,
                                 uint32_t task_id)
{
    uint8_t count = SCH_count;
    if (pFunc == NULL || count >= SCH_MAX_TASKS || task_id == SCH_NO_TASK_ID) {
        return 0U;
    }

    uint8_t  insert_idx = 0U;
    uint32_t rel_delay  = delay;

    /*
     * Walk tasks whose relative Delay <= rel_delay so tasks with equal wake-up
     * time execute in FIFO order, while subtracting each preceding relative Delay.
     */
    while (insert_idx < count && rel_delay >= SCH_tasks_G[insert_idx].Delay) {
        rel_delay -= SCH_tasks_G[insert_idx].Delay;
        insert_idx++;
    }

    /* Shift downstream tasks right by one slot */
    for (uint8_t j = count; j > insert_idx; j--) {
        SCH_tasks_G[j] = SCH_tasks_G[j - 1U];
    }

    /* Subtract the newly inserted task's relative Delay from the task right after it */
    if (insert_idx < count) {
        SCH_tasks_G[insert_idx + 1U].Delay -= rel_delay;
    }

    /* Populate new slot */
    SCH_tasks_G[insert_idx].pTask  = pFunc;
    SCH_tasks_G[insert_idx].Delay  = rel_delay;
    SCH_tasks_G[insert_idx].Period = period;
    /* If inserted at head (or chained at head) with 0 total delay, mark ready */
    SCH_tasks_G[insert_idx].RunMe  = (insert_idx == 0U && rel_delay == 0U) ? 1U : 0U;
    SCH_tasks_G[insert_idx].TaskID = task_id;

    SCH_count = (uint8_t)(count + 1U);
    return 1U;
}

/* Public API ----------------------------------------------------------------*/

void SCH_Init(void)
{
    uint32_t primask = sch_enter_critical();
    SCH_count   = 0U;
    SCH_next_id = 1U;
    for (uint8_t i = 0U; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask  = NULL;
        SCH_tasks_G[i].Delay  = 0U;
        SCH_tasks_G[i].Period = 0U;
        SCH_tasks_G[i].RunMe  = 0U;
        SCH_tasks_G[i].TaskID = SCH_NO_TASK_ID;
    }
    sch_exit_critical(primask);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    if (pFunc == NULL) {
        return SCH_NO_TASK_ID;
    }

    uint32_t primask = sch_enter_critical();
    uint32_t id = sch_alloc_task_id();
    if (id != SCH_NO_TASK_ID) {
        if (!sch_insert_locked(pFunc, DELAY, PERIOD, id)) {
            id = SCH_NO_TASK_ID;
        }
    }
    sch_exit_critical(primask);
    return id;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    if (taskID == SCH_NO_TASK_ID) {
        return SCH_DELETE_ERR;
    }

    uint32_t primask = sch_enter_critical();
    uint8_t count     = SCH_count;
    uint8_t found_idx = SCH_MAX_TASKS;

    for (uint8_t i = 0U; i < count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            found_idx = i;
            break;
        }
    }

    if (found_idx >= count) {
        sch_exit_critical(primask);
        return SCH_DELETE_ERR;
    }

    /*
     * Preserve exact timing for downstream tasks by adding the deleted task's
     * remaining relative Delay to the immediately following task.
     */
    if ((found_idx + 1U) < count) {
        SCH_tasks_G[found_idx + 1U].Delay += SCH_tasks_G[found_idx].Delay;
        if (found_idx == 0U && SCH_tasks_G[1U].Delay == 0U && SCH_tasks_G[0U].RunMe > 0U) {
            SCH_tasks_G[1U].RunMe = 1U;
        }
    }

    /* Shift tail left by one slot */
    for (uint8_t j = found_idx; (j + 1U) < count; j++) {
        SCH_tasks_G[j] = SCH_tasks_G[j + 1U];
    }

    count--;
    SCH_count = count;
    SCH_tasks_G[count].pTask  = NULL;
    SCH_tasks_G[count].Delay  = 0U;
    SCH_tasks_G[count].Period = 0U;
    SCH_tasks_G[count].RunMe  = 0U;
    SCH_tasks_G[count].TaskID = SCH_NO_TASK_ID;

    sch_exit_critical(primask);
    return SCH_DELETE_OK;
}

/**
 * @brief Strictly O(1) tick update — inspects only the head task SCH_tasks_G[0].
 *        Must be called once per scheduler tick (10 ms) in TIM2 ISR.
 */
void SCH_Update(void)
{
    if (SCH_count == 0U) {
        return;
    }
    volatile uint32_t *head_delay = &SCH_tasks_G[0].Delay;
    volatile uint8_t  *head_runme = &SCH_tasks_G[0].RunMe;
    if (*head_delay > 0U) {
        (*head_delay)--;
    }
    if (*head_delay == 0U) {
        *head_runme = 1U;
    }
}

void SCH_Dispatch_Tasks(void)
{
    while (1) {
        uint32_t primask = sch_enter_critical();
        uint8_t  count   = SCH_count;
        if (count == 0U || SCH_tasks_G[0].Delay > 0U || SCH_tasks_G[0].RunMe == 0U) {
            sch_exit_critical(primask);
            break;
        }

        /* Pop ready head task */
        sTask ready_task = SCH_tasks_G[0];

        for (uint8_t j = 0U; (j + 1U) < count; j++) {
            SCH_tasks_G[j] = SCH_tasks_G[j + 1U];
        }
        count--;
        SCH_count = count;
        SCH_tasks_G[count].pTask  = NULL;
        SCH_tasks_G[count].Delay  = 0U;
        SCH_tasks_G[count].Period = 0U;
        SCH_tasks_G[count].RunMe  = 0U;
        SCH_tasks_G[count].TaskID = SCH_NO_TASK_ID;

        /*
         * If the next task in the delta queue also had relative Delay == 0,
         * it expired on the exact same tick — mark it ready immediately so
         * simultaneous tasks suffer zero tick drift.
         */
        if (count > 0U && SCH_tasks_G[0].Delay == 0U) {
            SCH_tasks_G[0].RunMe = 1U;
        }

        /* Re-insert periodic tasks before executing pTask (preserving TaskID) */
        if (ready_task.Period > 0U) {
            (void)sch_insert_locked(ready_task.pTask,
                                    ready_task.Period,
                                    ready_task.Period,
                                    ready_task.TaskID);
        }

        sch_exit_critical(primask);

        /* Execute task outside critical section so TIM2 10 ms ticks are never missed */
        if (ready_task.pTask != NULL) {
            ready_task.pTask();
        }
    }
}

uint8_t SCH_Get_Task_Count(void)
{
    return SCH_count;
}

