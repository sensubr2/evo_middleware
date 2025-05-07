/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Timer Functionality
 * Filename: trtimer.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:26  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 * Description:
 *
 */ 


/*
 * Include
 */

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/* local function prototypes */
static void tfTimerInsertInActiveQ(
    ttTimerPtr insertTimerPtr, tt16Bit flag);

#ifndef TM_OPTIMIZE_SIZE
static void tfTimerRecycleFromActiveQ(tt16Bit flag);
#endif /* ! TM_OPTIMIZE_SIZE */

/* local variable definitions */

/* static const tables */

/* macro definitions */
#define TM_TMR_ACTIVE_Q_LOCKED_FLAG     (tt16Bit)0x4000
#define TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG  (tt16Bit)0x8000
#define TM_TIM_IN_WORK_Q                (tt16Bit)0x8000

/****************************************************************************
* FUNCTION: tfTimerInitialize
*
* PURPOSE: Initialize the Static Timer Queues
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfTimerInitialize(void)
{
/* Initialize the Timer Queues */
    tm_bzero(&tm_context(tvTimerCtrl), sizeof(ttTimerCtrl));
} 

/****************************************************************************
* FUNCTION: tfTimerAdd
*
* PURPOSE: 
*   Create a Timer Block and return it to the caller. Can be called from the
*   timer thread.
*
* PARAMETERS:
*   callBackFunctionPtr:
*       user-specified callback function called when the timer expires
*   timerParmPtr:
*       user-specified pointer parameter passed to the callback function
*   timerMilliSec:
*       timer timeout period in milliseconds
*   timerFlags:
*       TM_TIM_AUTO if an auto-fire timer is desired, otherwise timer is 
*       a one-shot timer that removes itself after it expires.
*
* RETURNS:
*   Pointer to the newly allocated timer.
*
* NOTES:
*   Failure to allocate a timer is a critical error.
*
****************************************************************************/
ttTimerPtr tfTimerAdd( ttTmCBFuncPtr    callBackFunctionPtr,
                       ttVoidPtr        timerParmPtr,
                       tt32Bit          timerMilliSec,
                       tt16Bit          timerFlags)
{
    ttTimerPtr newTimerPtr;

/* search through the active queue to find deleted timers which can be
   recycled */
/* Timer redesign:
  Because a previously running timer may have been
  stopped via the macro tm_timer_remove, tfTimerExecute must traverse the
  remaining timers in the linked-list to check if they are still active (i.e.
  ttTimer.tmrFlags has the bit TM_TIM_ACTIVE set), and to remove from the
  active list and recycle timers which are no longer active.
*/
#ifndef TM_OPTIMIZE_SIZE
    if (tm_context(tvTimerCtrl).timerInTimerExecuteFlag == TM_8BIT_ZERO)
    {
        tfTimerRecycleFromActiveQ(TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG);
    }
    else
    {
#endif /* ! TM_OPTIMIZE_SIZE */
        tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
#ifndef TM_OPTIMIZE_SIZE
    }
#endif /* ! TM_OPTIMIZE_SIZE */

/* allocate the new timer */
    newTimerPtr = (ttTimerPtr)tm_recycle_alloc( (unsigned)sizeof(ttTimer),
                                                  TM_RECY_TIMER );
    if (newTimerPtr == TM_TMR_NULL_PTR)
    {
/* UNLOCK the active timer list */
        tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfTimerAdd", "No memory to allocate a timer");
#endif /* TM_ERROR_CHECKING */
/* Severe error. Stop current thread */
        tm_thread_stop;
    }
    else
    {
        tm_kernel_set_critical;
        newTimerPtr->tmrStartTickCount = tvTime;
        tm_kernel_release_critical;

        newTimerPtr->tmrInitialTime = timerMilliSec;
        newTimerPtr->tmrCallBackFunctionPtr = callBackFunctionPtr;

/* Active flag to indicate that the timer is in the active queue */
        newTimerPtr->tmrFlags = (tt16Bit)(timerFlags | TM_TIM_ACTIVE);
        newTimerPtr->tmrParmPtr = timerParmPtr;

        tfTimerInsertInActiveQ(newTimerPtr, TM_TMR_ACTIVE_Q_LOCKED_FLAG);
    }

/* UNLOCK the active timer list */
    tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);

    return(newTimerPtr);
}
                   
#ifndef TM_OPTIMIZE_SIZE
/****************************************************************************
* FUNCTION: tfTimerRecycleFromActiveQ
*
* PURPOSE: 
*   Search through the active queue to find deleted timers which can be
*   recycled.
*
* PARAMETERS:
*   flag:
*       bit TM_TMR_ACTIVE_Q_LOCKED_FLAG set if the timer active queue
*       is already locked.
*       bit TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG set if the timer active queue
*       should not be unlocked when this function returns.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
static void tfTimerRecycleFromActiveQ(tt16Bit flag)
{
    ttTimerPtr timerListPtr;
    ttTimerPtr prevTimerListPtr, nextTimerListPtr;
    ttTimerPtr removeTimerPtr;

/* LOCK the active timer list, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_TMR_ACTIVE_Q_LOCKED_FLAG))
    {
        tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    prevTimerListPtr = TM_TMR_NULL_PTR;
    for (timerListPtr = tm_context(tvTimerCtrl).timerActiveQueuePtr;
         timerListPtr != TM_TMR_NULL_PTR;)
    {
        if (!(timerListPtr->tmrFlags & TM_TIM_ACTIVE))
        {
/* this timer has been deleted, so remove it from the active queue */
            removeTimerPtr = timerListPtr;
            timerListPtr = timerListPtr->tmrNextTimerPtr;
    
            if (removeTimerPtr == tm_context(tvTimerCtrl).timerActiveQTailPtr)
            {
/* if we are removing a timer from the tail of the list, then update the
   pointer to the tail of the list. */
                tm_context(tvTimerCtrl).timerActiveQTailPtr = prevTimerListPtr;
            }
            
            nextTimerListPtr = removeTimerPtr->tmrNextTimerPtr;

            if (prevTimerListPtr != TM_TMR_NULL_PTR)
            {
/* If we are not the first Timer in the active list */
                prevTimerListPtr->tmrNextTimerPtr = nextTimerListPtr;
            }
            else
            {
/* remove timer from head of active queue */
                tm_context(tvTimerCtrl).timerActiveQueuePtr = nextTimerListPtr;
            }

#ifndef TM_OPTIMIZE_SIZE
            if (nextTimerListPtr != TM_TMR_NULL_PTR)
            {
/* update pointer to previous */
                nextTimerListPtr->tmrPrevTimerPtr = prevTimerListPtr;
            }
#endif /* ! TM_OPTIMIZE_SIZE */

/* Recycle entry */
            tm_recycle_free( removeTimerPtr, TM_RECY_TIMER );

/*
 * DO NOT update previous timer, since current timer is no longer in the
 * active list
 */
        }
        else
        {
            prevTimerListPtr = timerListPtr;
            timerListPtr = timerListPtr->tmrNextTimerPtr;
        }
    }
         
    if ( tm_16bit_bits_not_set(
             flag,   
             TM_TMR_ACTIVE_Q_LOCKED_FLAG | TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG))
    {
/* UNLOCK the active timer list, if locked in this routine */
        tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    return;
}
#endif /* ! TM_OPTIMIZE_SIZE */

/****************************************************************************
* FUNCTION: tfTimerInsertInActiveQ
*
* PURPOSE: 
*   Insert a timer in the active queue in sorted order. Timers which are
*   due to expire next are at the head of the queue. To ensure that
*   tfTimerNewTime performs as optimally as possible when called from
*   a foreground task, the timer active queue is walked in reverse order
*   to find the insertion point.
*
* PARAMETERS:
*   insertTimerPtr:
*       pointer to the timer to insert.
*   flag:
*       bit TM_TMR_ACTIVE_Q_LOCKED_FLAG set if the timer active queue
*       is already locked.
*       bit TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG set if the timer active queue
*       should not be unlocked when this function returns.
*
* RETURNS:
*   Nothing
*
* NOTES:
*  When TM_OPTIMIZE_SIZE is #define'd, the timers are not kept in sorted
*  order, and the timer active queue is only a singly-linked list.
*
****************************************************************************/
#ifdef TM_OPTIMIZE_SIZE
static void tfTimerInsertInActiveQ(
    ttTimerPtr insertTimerPtr, tt16Bit flag)
{
/* add timer to the end of the timer active queue */
/* LOCK the active timer list, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_TMR_ACTIVE_Q_LOCKED_FLAG))
    {
        tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    if (tm_context(tvTimerCtrl).timerActiveQTailPtr != TM_TMR_NULL_PTR)
    {
        tm_context(tvTimerCtrl).timerActiveQTailPtr->tmrNextTimerPtr
            = insertTimerPtr;
    }
    else
    {
/* active queue is empty, so this timer is both the head and tail of the
   queue */
        tm_context(tvTimerCtrl).timerActiveQueuePtr = insertTimerPtr;
    }
    
    tm_context(tvTimerCtrl).timerActiveQTailPtr = insertTimerPtr;
    insertTimerPtr->tmrNextTimerPtr = TM_TMR_NULL_PTR;
    
    if ( tm_16bit_bits_not_set(
             flag,   
             TM_TMR_ACTIVE_Q_LOCKED_FLAG | TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG))
    {
/* UNLOCK the active timer list, if locked in this routine */
        tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    return;
}
#else /* ! TM_OPTIMIZE_SIZE */
static void tfTimerInsertInActiveQ(
    ttTimerPtr insertTimerPtr, tt16Bit flag)
{
    ttTimerPtr timerListPtr;
    ttTimerPtr nextTimerListPtr;
    tt32Bit timeRemaining;
    tt32Bit timerPeriod;
    tt32Bit elapsedTime;
    tt32Bit currentTickCount;

/* Put this timer block in the active list */

/* LOCK the active timer list, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_TMR_ACTIVE_Q_LOCKED_FLAG))
    {
        tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

/* grab the current tick count. */
    tm_kernel_set_critical;
    currentTickCount = (tt32Bit) tvTime;
    tm_kernel_release_critical;

/* Timer redesign:
   tfTimerAdd needs to be changed to insert new timers into the timer active
   queue in order by the time that they are due to expire, with the next
   timer to expire at the head of the list. */
    nextTimerListPtr = TM_TMR_NULL_PTR;
    for (timerListPtr = tm_context(tvTimerCtrl).timerActiveQTailPtr;
         timerListPtr != TM_TMR_NULL_PTR;
         timerListPtr = timerListPtr->tmrPrevTimerPtr)
    {
        if (timerListPtr->tmrFlags & TM_TIM_ACTIVE)
        {
            elapsedTime = (tt32Bit) currentTickCount
                - (tt32Bit) timerListPtr->tmrStartTickCount;

            timerPeriod = timerListPtr->tmrInitialTime;
            if (timerPeriod > elapsedTime)
            {
                timeRemaining = timerPeriod - elapsedTime;
            }
            else
            {
                timeRemaining = 0;
            }

            if (insertTimerPtr->tmrInitialTime >= timeRemaining)
            {
/* we found our insertion point */
                if (nextTimerListPtr == TM_TMR_NULL_PTR)
                {
/* timer becomes new tail of active queue */
                    insertTimerPtr->tmrPrevTimerPtr =
                        tm_context(tvTimerCtrl).timerActiveQTailPtr;
                    insertTimerPtr->tmrNextTimerPtr = TM_TMR_NULL_PTR;
                    tm_context(tvTimerCtrl).timerActiveQTailPtr->
                        tmrNextTimerPtr = insertTimerPtr;
                    tm_context(tvTimerCtrl).timerActiveQTailPtr
                        = insertTimerPtr;
                }
                else
                {
                    insertTimerPtr->tmrPrevTimerPtr =
                        nextTimerListPtr->tmrPrevTimerPtr;
                    insertTimerPtr->tmrNextTimerPtr = nextTimerListPtr;
                    nextTimerListPtr->tmrPrevTimerPtr->tmrNextTimerPtr =
                        insertTimerPtr;
                    nextTimerListPtr->tmrPrevTimerPtr = insertTimerPtr;
                }

                break;
            }
        }
        
        nextTimerListPtr = timerListPtr;
    }
         
    if (timerListPtr == TM_TMR_NULL_PTR)
    {
/* insert the timer at the head of the active queue */
        tm_context(tvTimerCtrl).timerActiveQueuePtr = insertTimerPtr;
        insertTimerPtr->tmrPrevTimerPtr = TM_TMR_NULL_PTR;
        insertTimerPtr->tmrNextTimerPtr = nextTimerListPtr;

        if (nextTimerListPtr == TM_TMR_NULL_PTR)
        {
/* timer becomes new tail of active queue */
            tm_context(tvTimerCtrl).timerActiveQTailPtr = insertTimerPtr;
        }
        else
        {
            nextTimerListPtr->tmrPrevTimerPtr = insertTimerPtr;
        }
    }

    if ( tm_16bit_bits_not_set(
             flag,   
             TM_TMR_ACTIVE_Q_LOCKED_FLAG | TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG))
    {
/* UNLOCK the active timer list, if locked in this routine */
        tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    return;
}
#endif /* ! TM_OPTIMIZE_SIZE */

/****************************************************************************
* FUNCTION: tfTimerRemove
*
* PURPOSE: 
*   Deactivate a timer, so that the timer thread can remove it from the
*   active timer list and return it to the free timer list.
*
* PARAMETERS:
*   timerBlockPtr:
*       pointer to the timer to deactivate.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfTimerRemove(ttTimerPtr timerBlockPtr)
{
    tm_timer_remove(timerBlockPtr);
}

/****************************************************************************
* FUNCTION: tfTimerLockedRemove
*
* PURPOSE: 
*   Deactivate a timer, so that the timer thread can remove it from the
*   active timer list and return it to the free timer list. This call
*   guarantees that the timer is removed before it is fired.
*
* PARAMETERS:
*   timerBlockPtr:
*       pointer to the timer to remove.
*
* RETURNS:
*   Nothing
*
* NOTES:
*   This function CAN NOT be called from the timer execute.
*
****************************************************************************/
void tfTimerLockedRemove(ttTimerPtr timerBlockPtr)
{
/* LOCK out the execute */
    tm_call_lock_wait(&tm_context(tvTimerCtrl).timerExecuteLockEntry);
    tm_timer_remove(timerBlockPtr);
/* UNLOCK the execute */
    tm_call_unlock(&tm_context(tvTimerCtrl).timerExecuteLockEntry);
}

/****************************************************************************
* FUNCTION: tfTimerExecute
*
* PURPOSE: 
*   Walk the timer active queue and execute timers that the countdown has 
*   reached zero or is less than zero. Note that in this thread, the
*   call back function could either call tfTimerRemove() or reset the
*   TM_TIM_AUTO flag to remove the current timer entry. The call back
*   function could also add a new timer entry.
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfTimerExecute(void)
{
    ttTimerPtr currentTimerPtr;
    ttTimerPtr nextTimerPtr;
    ttTimerPtr prevTimerPtr;
    ttTimerPtr localTimerQueuePtr;
    ttTimerPtr localTimerQTailPtr;
#ifndef TM_OPTIMIZE_SIZE
    tt32Bit    elapsedTime;
    tt32Bit    timeRemaining;
    tt32Bit    timerPeriod;
#endif /* ! TM_OPTIMIZE_SIZE */
    tt32Bit    currentTickCount;
    int        numTimersExecuted;
    int        maxTimersExecute;

    (void)tfGetRandom();
/* Execute LOCK (to lock out timer removal) */
    tm_call_lock_wait(&tm_context(tvTimerCtrl).timerExecuteLockEntry);
    
/* LOCK the active list */
    tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);

/* grab the current tick count. */
    tm_kernel_set_critical;
    currentTickCount = (tt32Bit) tvTime;
    tm_kernel_release_critical;

/*
 * Work on a local queue of active timers and detach it from the active
 * queue
 */
    currentTimerPtr = tm_context(tvTimerCtrl).timerActiveQueuePtr;
#ifdef TM_OPTIMIZE_SIZE
    localTimerQueuePtr = currentTimerPtr;
#endif /* TM_OPTIMIZE_SIZE */
    localTimerQTailPtr = tm_context(tvTimerCtrl).timerActiveQTailPtr;
    tm_context(tvTimerCtrl).timerActiveQueuePtr = TM_TMR_NULL_PTR;
    tm_context(tvTimerCtrl).timerActiveQTailPtr = TM_TMR_NULL_PTR;

#ifndef TM_OPTIMIZE_SIZE
    tm_assert(
        tfTimerExecute,
        (tm_context(tvTimerCtrl).timerNewTimeQueuePtr == TM_TMR_NULL_PTR));
#endif /* ! TM_OPTIMIZE_SIZE */

/* it is now unsafe for tfTimerNewTime to mess with the timer active queue */
    tm_context(tvTimerCtrl).timerInTimerExecuteFlag = TM_8BIT_YES;

/* UNLOCK the active list */
    tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    
/* walk the timer list */
    numTimersExecuted = 0;
    maxTimersExecute = tm_context(tvTimerMaxExecute);
#ifdef TM_OPTIMIZE_SIZE
    prevTimerPtr = TM_TMR_NULL_PTR;
#endif /* TM_OPTIMIZE_SIZE */
    while ((currentTimerPtr != TM_TMR_NULL_PTR)
           && ((maxTimersExecute == 0)
               || (numTimersExecuted < maxTimersExecute)))
    {
/* Save pointer to the next timer, in case Timer is put in recycle list */
        nextTimerPtr = currentTimerPtr->tmrNextTimerPtr;
        if (currentTimerPtr->tmrFlags & TM_TIM_ACTIVE)
        {
/* Timer redesign:
  The code in tfTimerExecute which tests and updates
  currentTimerPtr->tmrCountDown is removed, and replaced with the following
  check to see if the timer has expired:

  tm_kernel_set_critical;
  if (currentTimerPtr->tmrInitialTime <= 
  ((tt32Bit) tvTime - (tt32Bit) currentTimerPtr->tmrStartTickCount) )
  tm_kernel_release_critical;
*/
            if (currentTimerPtr->tmrInitialTime <= 
                ((tt32Bit) currentTickCount
                 - (tt32Bit) currentTimerPtr->tmrStartTickCount) )
            {
/* Mark it ready to call the call back function */
                currentTimerPtr->tmrCallBackFlag = TM_8BIT_YES;

/* If it is an auto fire timer */
                if (currentTimerPtr->tmrFlags & TM_TIM_AUTO)
                {
/* Timer redesign:
  When an auto-timer expires and is rescheduled, tfTimerExecute must remove
  it and reinsert it into the timer active queue, so that the timers in the
  timer active queue are maintained in order by the time they are due to
  expire, with the next timer to expire at the head of the list.
*/
/* restart the timer */
                    currentTimerPtr->tmrStartTickCount = currentTickCount;

/* reinsert the timer into the timer active queue */
                    tfTimerInsertInActiveQ(currentTimerPtr, (tt16Bit) 0);
                }

/* Ready to call the call back function with the parameter */
                (*(currentTimerPtr->tmrCallBackFunctionPtr))(
                    currentTimerPtr->tmrParmPtr );
                numTimersExecuted++;

/* grab the current tick count. */
                tm_kernel_set_critical;
                currentTickCount = (tt32Bit) tvTime;
                tm_kernel_release_critical;

/* If it is an auto fire timer */
                if (currentTimerPtr->tmrFlags & TM_TIM_AUTO)
                {
                    currentTimerPtr->tmrCallBackFlag = TM_8BIT_ZERO;
#ifdef TM_OPTIMIZE_SIZE
/* this is tricky: when TM_OPTIMIZE_SIZE is #define'd, we don't use
   currentTimerPtr the same way as when it isn't #define'd. When
   TM_OPTIMIZE_SIZE is #define'd, currentTimerPtr is only used to iterate
   through the local timer queue and does not actually imply removal of the
   timers from the local timer queue. When TM_OPTIMIZE_SIZE isn't
   #define'd, currentTimerPtr acts as the head of the local timer queue. */
                    goto unlinkLocalTimer;
#endif /* TM_OPTIMIZE_SIZE */
                }
                else
                {
/* It is not autofire so remove the timer from the active queue */
                    currentTimerPtr->tmrFlags &= ~TM_TIM_ACTIVE;
/* Recycle entry */
                    tm_recycle_free( currentTimerPtr, TM_RECY_TIMER );

#ifdef TM_OPTIMIZE_SIZE
unlinkLocalTimer:
                    if (prevTimerPtr != TM_TMR_NULL_PTR)
                    {
/* If we are not the first Timer in the active list */
                        prevTimerPtr->tmrNextTimerPtr = nextTimerPtr;
                    }
                    else
                    {
/* If this is the first timer then update the local timer queue head */
                        localTimerQueuePtr = nextTimerPtr;
                    }

                    if (currentTimerPtr == localTimerQTailPtr)
                    {
/* If this is the last timer then update the local timer queue tail */
                        localTimerQTailPtr = prevTimerPtr;
                    }
#endif /* TM_OPTIMIZE_SIZE */

/*
 * TM_OPTIMIZE_SIZE:
 * DO NOT update previous timer, since current timer is no longer in the
 * active list
 */
                }
            }
            else
            {
#ifdef TM_OPTIMIZE_SIZE
                prevTimerPtr = currentTimerPtr;
#else /* ! TM_OPTIMIZE_SIZE */
/* Timer redesign:
  If the timer has expired, then tfTimerExecute does this same check on the
  next timer in the list to see if it has expired, etc. until tfTimerExecute
  reaches a timer in the list that hasn't expired at which point
  tfTimerExecute stops traversing the linked-list to check for timer
  expiration.
*/
                break;
#endif /* ! TM_OPTIMIZE_SIZE */
            }
        }
        else
        {
/* It is not ACTIVE so remove the timer */
/* Recycle entry */
            tm_recycle_free( currentTimerPtr, TM_RECY_TIMER );
#ifdef TM_OPTIMIZE_SIZE
            goto unlinkLocalTimer;
#endif /* TM_OPTIMIZE_SIZE */
        }

/* Go to the next timer */
        currentTimerPtr = nextTimerPtr;
    }

/* LOCK Active list */
    tm_call_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);

/* swap the local timer queue and the active timer queue */
#ifdef TM_OPTIMIZE_SIZE
    currentTimerPtr = localTimerQueuePtr;
#endif /* TM_OPTIMIZE_SIZE */
    localTimerQueuePtr = tm_context(tvTimerCtrl).timerActiveQueuePtr;
    tm_context(tvTimerCtrl).timerActiveQueuePtr = currentTimerPtr;
    if (currentTimerPtr == TM_TMR_NULL_PTR)
    {
        localTimerQTailPtr = TM_TMR_NULL_PTR;
    }
#ifndef TM_OPTIMIZE_SIZE
    else
    {
        currentTimerPtr->tmrPrevTimerPtr = TM_TMR_NULL_PTR;
    }
#endif /* ! TM_OPTIMIZE_SIZE */

    currentTimerPtr = localTimerQTailPtr;
    localTimerQTailPtr = tm_context(tvTimerCtrl).timerActiveQTailPtr;
    tm_context(tvTimerCtrl).timerActiveQTailPtr = currentTimerPtr;

/* Did we add a timer in this execute? */
    if (localTimerQTailPtr != TM_TMR_NULL_PTR)
    {
/* We did, so update the timer active queue */

#ifdef TM_OPTIMIZE_SIZE
/* Put the newly added timers at the end of the timer active queue. In most
   cases, these are auto-fire timers which have expired and are being
   restarted/reinserted with their original timer period. It is important to
   add these timers at the end, to guarantee that all timers get a chance
   be executed in the case where the Treck option TM_OPTION_TIMER_MAX_EXECUTE
   is used to limit the number of timers that are executed in each call
   to tfTimerExecute. */

/* add new timers to the end of the timer active queue */
        if (tm_context(tvTimerCtrl).timerActiveQTailPtr != TM_TMR_NULL_PTR)
        {
            tm_context(tvTimerCtrl).timerActiveQTailPtr->tmrNextTimerPtr
                = localTimerQueuePtr;
        }
        else
        {
/* active queue is empty */
            tm_context(tvTimerCtrl).timerActiveQueuePtr = localTimerQueuePtr;
        }

        tm_context(tvTimerCtrl).timerActiveQTailPtr = localTimerQTailPtr;
#else /* ! TM_OPTIMIZE_SIZE */
/* Timer redesign:
   merge any newly added timers into the previous timer active list in order
   by the time that they are due to expire, with the next timer to expire at
   the head of the list. The merge is done in reverse order, and as timers
   are found in the active list which are not active, they are recycled and
   removed from the active list. */
        nextTimerPtr = TM_TMR_NULL_PTR;
        for (; ((currentTimerPtr != TM_TMR_NULL_PTR)
                && (localTimerQTailPtr != TM_TMR_NULL_PTR));)
        {
            if (currentTimerPtr->tmrFlags & TM_TIM_ACTIVE)
            {
                elapsedTime = (tt32Bit) currentTickCount
                    - (tt32Bit) currentTimerPtr->tmrStartTickCount;
                
                timerPeriod = currentTimerPtr->tmrInitialTime;
                if (timerPeriod > elapsedTime)
                {
                    timeRemaining = timerPeriod - elapsedTime;
                }
                else
                {
                    timeRemaining = 0;
                }
                
                while (localTimerQTailPtr != TM_TMR_NULL_PTR)
                {
/* Save pointer to the previous timer, in case the current timer is inserted
   into the timer active queue. */
                    prevTimerPtr = localTimerQTailPtr->tmrPrevTimerPtr;

                    if (localTimerQTailPtr->tmrFlags & TM_TIM_ACTIVE)
                    {
/* this code makes the assumption that all timers in the local timer queue
   have just been started/restarted, therefore the time remaining is the same
   as the timer period. */
                        if (localTimerQTailPtr->tmrInitialTime
                            >= timeRemaining)
                        {
/* we found our insertion point */
/* insert the timer into the timer active queue */
                            if (nextTimerPtr == TM_TMR_NULL_PTR)
                            {
/* timer becomes new tail of active queue */
                                localTimerQTailPtr->tmrPrevTimerPtr =
                                    currentTimerPtr;
                                currentTimerPtr->tmrNextTimerPtr =
                                    localTimerQTailPtr;
                                tm_context(tvTimerCtrl).timerActiveQTailPtr
                                    = localTimerQTailPtr;
                            }
                            else
                            {
                                localTimerQTailPtr->tmrPrevTimerPtr =
                                    nextTimerPtr->tmrPrevTimerPtr;
                                nextTimerPtr->tmrPrevTimerPtr->tmrNextTimerPtr
                                    = localTimerQTailPtr;
                                nextTimerPtr->tmrPrevTimerPtr
                                    = localTimerQTailPtr;
                            }

/* update pointer to next */
                            localTimerQTailPtr->tmrNextTimerPtr = nextTimerPtr;
                            
/* make sure that any other timers that are inserted in the timer active
   queue during this iteration are inserted before this one so that they are
   kept in the correct order */
                            nextTimerPtr = localTimerQTailPtr;
                        }
                        else
                        {
/* we need to iterate through the timer active queue some more to find the
   insertion point. */
                            break;
                        }
                    }
                    else
                    {
/* It is not ACTIVE so remove the timer */

/* Recycle entry */
                        tm_recycle_free( localTimerQTailPtr, TM_RECY_TIMER );
                    }

/* Go to the previous timer */
                    localTimerQTailPtr = prevTimerPtr;
                }

                nextTimerPtr = currentTimerPtr;
                currentTimerPtr = currentTimerPtr->tmrPrevTimerPtr;
            }
            else
            {
/* It is not ACTIVE so remove the timer */
/* remove timer from the active queue */
                nextTimerPtr = currentTimerPtr->tmrNextTimerPtr;
                prevTimerPtr = currentTimerPtr->tmrPrevTimerPtr;
                if (prevTimerPtr != TM_TMR_NULL_PTR)
                {
                    prevTimerPtr->tmrNextTimerPtr = nextTimerPtr;
                }
                else
                {
/* removing timer from the head of the active queue */
                    tm_assert(
                        tfTimerExecute,
                        (currentTimerPtr
                         == tm_context(tvTimerCtrl).timerActiveQueuePtr));
                    tm_context(tvTimerCtrl).timerActiveQueuePtr = nextTimerPtr;
                }
                if (nextTimerPtr != TM_TMR_NULL_PTR)
                {
                    nextTimerPtr->tmrPrevTimerPtr = prevTimerPtr;
                }
                else
                {
/* removing timer from the tail of the active queue */
                    tm_assert(
                        tfTimerExecute,
                        (currentTimerPtr
                         == tm_context(tvTimerCtrl).timerActiveQTailPtr));
                    tm_context(tvTimerCtrl).timerActiveQTailPtr = prevTimerPtr;
                }

/* recycle this timer */
                tm_recycle_free( currentTimerPtr, TM_RECY_TIMER );

                currentTimerPtr = prevTimerPtr;
            }
        }

        if (localTimerQTailPtr != TM_TMR_NULL_PTR)
        {
/* insert the remaining timers at the head of the active queue */
            tm_context(tvTimerCtrl).timerActiveQueuePtr = localTimerQueuePtr;

            if (nextTimerPtr == TM_TMR_NULL_PTR)
            {
/* timer becomes new tail of active queue */
                tm_assert(
                    tfTimerExecute,
                    (tm_context(tvTimerCtrl).timerActiveQTailPtr
                     == TM_TMR_NULL_PTR));
                tm_context(tvTimerCtrl).timerActiveQTailPtr
                    = localTimerQTailPtr;
            }
            else
            {
                tm_assert(
                    tfTimerExecute,
                    (nextTimerPtr->tmrPrevTimerPtr == TM_TMR_NULL_PTR));
                nextTimerPtr->tmrPrevTimerPtr = localTimerQTailPtr;
            }

            localTimerQTailPtr->tmrNextTimerPtr = nextTimerPtr;
        }
#endif /* ! TM_OPTIMIZE_SIZE */
    }

/* it is now safe for tfTimerNewTime to mess with the timer active queue */
    tm_context(tvTimerCtrl).timerInTimerExecuteFlag = TM_8BIT_ZERO;

#ifndef TM_OPTIMIZE_SIZE
/* process any queued requests to tfTimerNewTime */
    currentTimerPtr = tm_context(tvTimerCtrl).timerNewTimeQueuePtr;
    while (currentTimerPtr != TM_TMR_NULL_PTR)
    {
        currentTimerPtr->tmrFlags &= ~TM_TIM_IN_WORK_Q;
        tfTimerNewTime(
            currentTimerPtr,
            currentTimerPtr->tmrNewTime,
            TM_TMR_ACTIVE_Q_LOCKED_FLAG);
        currentTimerPtr = currentTimerPtr->tmrNextNewTimeTimerPtr;
    }
    tm_context(tvTimerCtrl).timerNewTimeQueuePtr = TM_TMR_NULL_PTR;
#endif /* ! TM_OPTIMIZE_SIZE */
    
/* UNLOCK Active list */
    tm_call_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);

/* UNLOCK Execute */
    tm_call_unlock(&tm_context(tvTimerCtrl).timerExecuteLockEntry);

    return;
}
    
/****************************************************************************
* FUNCTION: tfTimerUpdateIsr
*
* PURPOSE: 
*   Method 1: Update the timers from an ISR
*   We just update the global time value
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfTimerUpdateIsr(void)
{
    tvTime += tvTimerTickLength;

    return;
}

/****************************************************************************
* FUNCTION: tfTimerUpdate
*
* PURPOSE: 
*   Method 2: Update the timers from a Task
*   Update global time value, update timer update count (done in
*   tfTimerUpdateIsr()). tfTimerUpdate and tfTimerExecute are called from
*   the same thread.
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfTimerUpdate (void)
{
    tfTimerUpdateIsr();
    return;
}

/****************************************************************************
* FUNCTION: tfTimerNewTime
*
* PURPOSE:
*   Update an auto timer with a new interval of firing.
*
* PARAMETERS:
*   tmrPtr:
*       pointer to the auto timer
*   time:
*       the new timer period, in milliseconds
*   flag:
*       bit TM_TMR_ACTIVE_Q_LOCKED_FLAG set if the timer active queue
*       is already locked.
*       bit TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG set if the timer active queue
*       should not be unlocked when this function returns.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
#ifdef TM_OPTIMIZE_SIZE
void tfTimerNewTime (ttTimerPtr tmrPtr, tt32Bit time, tt16Bit flag)
{
/* update the timer in place, since we don't have to reorder timers in the
   timer active queue because they aren't kept in sorted order when
   TM_OPTIMIZE_SIZE is #define'd */
/* LOCK the active timer list, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_TMR_ACTIVE_Q_LOCKED_FLAG))
    {
        tm_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    if (tmrPtr->tmrFlags & TM_TIM_ACTIVE)
    {
/* set the new period for the timer */
        tmrPtr->tmrInitialTime = time;

/* restart the timer */
        tm_kernel_set_critical;
        tmrPtr->tmrStartTickCount = tvTime;
        tm_kernel_release_critical;

        tmrPtr->tmrCallBackFlag = TM_8BIT_ZERO;
    }

    if ( tm_16bit_bits_not_set(
             flag,   
             TM_TMR_ACTIVE_Q_LOCKED_FLAG | TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG))
    {
/* UNLOCK the active timer list, if locked in this routine */
        tm_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    return;
}
#else /* ! TM_OPTIMIZE_SIZE */
void tfTimerNewTime (ttTimerPtr tmrPtr, tt32Bit time_info, tt16Bit flag)
{
    ttTimerPtr nextTimerPtr;
    ttTimerPtr prevTimerPtr;

/* Timer redesign:
   When tfTimerNewTime is called to reschedule an auto-timer with a new
   expiration time, it needs to remove and reinsert the timer into the timer
   active queue, so that the timers in the timer active queue are maintained
   in order by the time they are due to expire, with the next timer to expire
   at the head of the list. */

/* LOCK the active timer list, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_TMR_ACTIVE_Q_LOCKED_FLAG))
    {
        tm_lock_wait(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    if (tmrPtr->tmrFlags & TM_TIM_ACTIVE)
    {
        if (tm_context(tvTimerCtrl).timerInTimerExecuteFlag == TM_8BIT_ZERO)
        {
/* remove the timer from the active queue */
            prevTimerPtr = tmrPtr->tmrPrevTimerPtr;
            nextTimerPtr = tmrPtr->tmrNextTimerPtr;
            if (prevTimerPtr != TM_TMR_NULL_PTR)
            {
                prevTimerPtr->tmrNextTimerPtr = nextTimerPtr;
            }
            else
            {
/* removing timer from the head of the active queue */
                tm_assert(
                    tfTimerNewTime,
                    (tmrPtr == tm_context(tvTimerCtrl).timerActiveQueuePtr));
                tm_context(tvTimerCtrl).timerActiveQueuePtr = nextTimerPtr;
            }
            if (nextTimerPtr != TM_TMR_NULL_PTR)
            {
                nextTimerPtr->tmrPrevTimerPtr = prevTimerPtr;
            }
            else
            {
/* removing timer from the tail of the active queue */
                tm_assert(
                    tfTimerNewTime,
                    (tmrPtr == tm_context(tvTimerCtrl).timerActiveQTailPtr));
                tm_context(tvTimerCtrl).timerActiveQTailPtr = prevTimerPtr;
            }

/* set the new period for the timer */
            tmrPtr->tmrInitialTime = time_info;

/* restart the timer */
            tm_kernel_set_critical;
            tmrPtr->tmrStartTickCount = tvTime;
            tm_kernel_release_critical;

            tmrPtr->tmrCallBackFlag = TM_8BIT_ZERO;

/* insert the timer back into the active queue */
            tfTimerInsertInActiveQ(tmrPtr, TM_TMR_ACTIVE_Q_LOCKED_FLAG);
        }
        else
        {
/* it is currently unsafe to mess with the timer active queue, so put the
   request in a work queue for tfTimerExecute to process. */
            tmrPtr->tmrNewTime = time_info;
            if (!(tmrPtr->tmrFlags & TM_TIM_IN_WORK_Q))
            {
/* make sure we don't try to queue the same timer in the work queue twice */
                tmrPtr->tmrFlags |= TM_TIM_IN_WORK_Q;
                tmrPtr->tmrNextNewTimeTimerPtr
                    = tm_context(tvTimerCtrl).timerNewTimeQueuePtr;
                tm_context(tvTimerCtrl).timerNewTimeQueuePtr = tmrPtr;
            }
        }
    }

    if ( tm_16bit_bits_not_set(
             flag,   
             TM_TMR_ACTIVE_Q_LOCKED_FLAG | TM_TMR_ACTIVE_Q_KEEP_LOCK_FLAG))
    {
/* UNLOCK the active timer list, if locked in this routine */
        tm_unlock(&tm_context(tvTimerCtrl).timerActiveQueueLockEntry);
    }

    return;
}
#endif /* ! TM_OPTIMIZE_SIZE */

/****************************************************************************
* FUNCTION: tfTimerMsecLeft
*
* PURPOSE:
*   This function returns the number of milliseconds remaining in the
*   specified timer period if the timer is running (or suspended),
*   otherwise it returns 0 if the timer is not running or is due to expire.
*
* PARAMETERS:
*   timerPtr:
*       Pointer to the timer for which we want time remaining.
*
* RETURNS:
*   0:
*       Specified timer is not running, or is due to expire.
*   != 0:
*       The number of milliseconds remaining in the specified timer period.
*
* NOTES:
*
****************************************************************************/
tt32Bit tfTimerMsecLeft(ttTimerPtr timerPtr)
{
    tt32Bit timeRemaining;
    tt32Bit startTickCount;
    tt32Bit timerPeriod;
    tt32Bit elapsedTime;
    tt32Bit currentTickCount;

    if (!(timerPtr->tmrFlags & TM_TIM_ACTIVE))
    {
        return 0;
    }

/* grab a consistent snapshot of the timer state, and while we're at it,
   the current tick count. */
    tm_kernel_set_critical;
    startTickCount = timerPtr->tmrStartTickCount;
    timerPeriod = timerPtr->tmrInitialTime;
    currentTickCount = (tt32Bit) tvTime;
    tm_kernel_release_critical;

/* calculate the time remaining on the timer */
    timeRemaining = 0;
    if (timerPtr->tmrFlags & TM_TIM_ACTIVE)
    {
        elapsedTime = (tt32Bit) currentTickCount - (tt32Bit) startTickCount;

        if (timerPeriod > elapsedTime)
        {
            timeRemaining = timerPeriod - elapsedTime;
        }
    }

    return timeRemaining;
}
