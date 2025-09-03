/***************************************************************************
 *     Copyright (c) 2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: b_ucos.h $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/2 $
 * $brcm_Date: 9/19/08 1:05p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/ucos/b_ucos.h $
 * 
 * cnovak_NDS_HDI4_M3/2   9/19/08 1:05p cnovak
 * CSP174702: Remove unsupported types.
 * 
 * cnovak_NDS_HDI4_M3/1   7/14/08 3:15p cnovak
 * CSP174702: Porting to 7325.
 * 
 ***************************************************************************/

#ifndef _B_UCOS_H_
#define _B_UCOS_H_

/****************************************************************************
****************************************************************************/
int
b_ucos_main(int argc, char ** argv);

/****************************************************************************
****************************************************************************/
void
b_ucos_delay(unsigned int microsec);

/****************************************************************************
    The old BKNI interface for Tasks and Qs. We're still migrating away
    from this. 
****************************************************************************/

typedef struct BKNI_QObject * BKNI_QHandle;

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


#endif /* _B_UCOS_H_ */

