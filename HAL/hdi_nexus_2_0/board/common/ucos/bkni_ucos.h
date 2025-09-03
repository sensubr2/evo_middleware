/***************************************************************************
 *     Copyright (c) 2004-2006, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bkni_ucos.h $
 * $brcm_Revision: Hydra_Software_Devel/Platform_Software_Devel/2 $
 * $brcm_Date: 7/26/06 9:31a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /magnum/basemodules/kni/ucos/bkni_ucos.h $
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/2   7/26/06 9:31a cnovak
 * PR12841: Remove legacy types.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/1   7/25/06 6:29p cnovak
 * PR12841: All non-compliant KNI functions are here.
 * 
 * Hydra_Software_Devel/7   10/31/05 1:53p fassl
 * PR17749: Remving customer-specific code.
 * 
 * Hydra_Software_Devel/6   10/21/05 12:59p fassl
 * PR17749: Added BKNI_GetCsCounter to access critical section counter.
 * 
 * Hydra_Software_Devel/5   10/5/05 11:22a songw
 * PR 12841: Added counter for malloc and free for debugging purpose
 * Moved STATISTICS out to bkni_ucos.h
 * 
 * Hydra_Software_Devel/4   12/29/04 2:51p cnovak
 * PR 12841: Changed names to match PI convention. Moved context
 * structures into "c" file.
 * 
 * Hydra_Software_Devel/3   10/15/04 5:34p cnovak
 * PR12841: Fixed build warnings. Added more prototypes.
 * 
 * Hydra_Software_Devel/2   10/5/04 5:24p cnovak
 * PR12841: Add prototype for BKNI_AddTask. Change headers to match
 * magnum. De-tab.
 * 
 * Hydra_Software_Devel/1   10/4/04 2:16p cnovak
 * PR12841: Initial Revision.
 * 
 ***************************************************************************/

#ifndef BKNI_UCOS_H__
#define BKNI_UCOS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "bstd.h"
#include "berr.h"

typedef struct BKNI_TaskObj * BKNI_TaskHandle;

typedef struct BKNI_SemObject * BKNI_SemHandle;

typedef struct BKNI_QObject * BKNI_QHandle;

typedef struct BKNI_MsgObject * BKNI_MsgHandle;

typedef struct {
    int    iMbox;
    int    iSemaphore;
    int    iMutex;
    int    iEvent;
    int    iTask;
    int    iQ;
    int iMalloc;

    /* We can't delete kernel objects in uCOS -- keep track
       of how many we tried to delete
    */
    int    iMboxD;
    int    iSemaphoreD;
    int    iMutexD;
    int    iEventD;
    int    iTaskD;
    int    iQD;
    int iMallocD;

} STATISTICS;

/****************************************************************************
Summary:
    Task object initialized by BKNI_CreateTask.
****************************************************************************/
typedef struct BKNI_TaskObj *BKNI_TaskHandle;

/****************************************************************************
Summary:
    Function which will be called by the newly created task. When this
    function exits, the task is done executing.
Returns:
    The return value will be captured and returned in the retcode parameter
    of BKNI_DestroyTask.
****************************************************************************/
typedef int (*BKNI_TaskFunction)(BKNI_TaskHandle task, void *data);


/***************************************************************************
Summary:
    Enum which defines the priority of the task. This priority is not guaranteed
    but is merely a recommendation to the platform scheduler.
****************************************************************************/
typedef enum {
  BKNI_HighPriority,
  BKNI_MedPriority,
  BKNI_LowPriority
} BKNI_TaskPriority;

/***************************************************************************
Summary:

Returns:

****************************************************************************/
BERR_Code BKNI_CreateTask(BKNI_TaskHandle *task,
  BKNI_TaskFunction task_fn, BKNI_TaskPriority priority, void *data);


/***************************************************************************
Summary:

Description:
    Wait for the task to exit, then return the BKNI_TaskFunction return code through the
    returnCode out parameter. If the task function has already returned, it returns the
    saved return code. BKNI_DestroyTask releases all resources associated with BKNI_Task,
    and that object can't be used any more.

    BKNI_DestroyTask doesn't force the task to exit - this is the user's
    responsibility. However BKNI_DestroyTask might interrupt any blocked
    kernel interface functions.

Returns:
    BERR_SUCCESS - The task was destroyed and the returnCode is correct.
    BERR_OS_ERROR - The task may or may not have been destroyed. The value
        pointed to by returnCode is invalid.
****************************************************************************/
BERR_Code BKNI_DestroyTask(BKNI_TaskHandle task, int *returnCode);


/***************************************************************************
Summary:
Changes the recommended priority for a task.

Returns:
    BERR_SUCCESS - The system accepted the priority. There is no guarantee that
        this task will execute before or more frequently than a lower priority
        task.
    BERR_OS_ERROR - The system was unable to accept the priority.
****************************************************************************/
BERR_Code BKNI_SetTaskPriority(BKNI_TaskHandle task, BKNI_TaskPriority priority);

/***************************************************************************
Summary:
    Create an Queue object

Description:

Input:
    ppbcmQ - location to store the queue
    ulLastCount - The size of message queue storage area.
    pcQName - The queue name.

Returns:
    BERR_SUCCESS
    BERR_OUT_OF_SYSTEM_MEMORY
    BERR_OS_ERROR
****************************************************************************/
BERR_Code BKNI_CreateQ (BKNI_QHandle *q, 
                        uint32_t     ulLastCount,
                        char         *qName);

/***************************************************************************
Summary:
    Send a message to message queue.

Description:

Input:
    pbcmQ - the queue
    msg - the message
    size - the message size in bytes

Returns:
    BERR_SUCCESS
    BERR_NOT_INITIALIZED
    BERR_OUT_OF_SYSTEM_MEMORY
    BERR_OS_ERROR
****************************************************************************/
BERR_Code BKNI_SendQ (BKNI_QHandle  q,
                      void          *msg,
                      uint32_t      size);

/***************************************************************************
Summary:
    Return when a message is sent into the message queue or when the 
    time-out interval elapses

Description:

Input:
    pbcmQ - The queue
    msg - 
    Timeout - 

Returns:
    BERR_SUCCESS
    BERR_NOT_INITIALIZED
    BERR_OS_ERROR
****************************************************************************/
BERR_Code BKNI_ReceiveQ(BKNI_QHandle q,
                        void         *msg,
                        uint32_t     Timeout);

/***************************************************************************
Summary:
    Create an OS task and assign the priority

Description:

Input:
    ppbcmTask - 
    task_fn - task function pointer
    task_priority - task priority
    task_param - paramter to be passed to the task function

Returns:
    BERR_SUCCESS
    BERR_OUT_OF_SYSTEM_MEMORY
    BERR_INVALID_PARAMETER
    BERR_OS_ERROR
****************************************************************************/
BERR_Code BKNI_AddTask(BKNI_TaskHandle *task,
                       BKNI_TaskFunction task_fn,
                       uint32_t task_priority, 
                       void *task_param);

/***************************************************************************
Summary:
Changes the recommended priority for a task.

Returns:
    BERR_SUCCESS - The system accepted the priority. There is no guarantee that
        this task will execute before or more frequently than a lower priority
        task.
    BERR_OS_ERROR - The system was unable to accept the priority.
****************************************************************************/
BERR_Code BKNI_ChangeTaskPriority(BKNI_TaskHandle task,
                                  uint32_t task_priority);

/***************************************************************************
Summary:
    Create a semaphore

Description:

Input:
    ppbcmSemaphore  - Location to store the semaphore.
    ulInitCount     - The initial count of the semaphore.
    ulLastCount     - The last count of the semaphore.
    pcSemaphoreName - The semaphore name.

Returns:
    BERR_SUCCESS
    BERR_INVALID_PARAMETER
    BERR_OUT_OF_SYSTEM_MEMORY
****************************************************************************/
BERR_Code BKNI_CreateSemaphore(BKNI_SemHandle *semaphore, 
                               uint32_t          ulInitCount,
                               uint32_t          ulLastCount,
                               char           *pcSemaphoreName);

/***************************************************************************
Summary:
    Acquire a semaphore

Description:

Input:
    pbcmSemaphore  - The semaphore.
    ulNumTicks     - Specifies the time-out interval, in milliseconds.

Returns:
    BERR_SUCCESS
    BERR_NOT_INITIALIZED
    BERR_TIMEOUT
    BERR_OS_ERROR
****************************************************************************/
BERR_Code BKNI_AcquireSemaphore(BKNI_SemHandle semaphore, 
                                uint32_t       ulNumTicks);

/***************************************************************************
Summary:
    Release a semaphore

Description:

Input:
    pbcmSemaphore  - The semaphore.

Returns:
    BERR_SUCCESS
    BERR_NOT_INITIALIZED
****************************************************************************/
BERR_Code BKNI_ReleaseSemaphore(BKNI_SemHandle semaphore);

#ifdef __cplusplus
}
#endif

#endif /* BKNI_UCOS_H__ */
