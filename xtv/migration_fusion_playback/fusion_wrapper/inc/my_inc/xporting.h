/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV OS porting library

  ===========================================================================
  VSS file:    $Workfile: xporting.h $    $Revision: 14 $
  VSS last change:    $Author: Sarmon $    $Date: 10/02/03 12:08p $    $Modtime: 8/17/03 5:27p $

\*****************************************************************************/

#ifndef _XPORTING_H_
#define _XPORTING_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define X_NDS_OS_STATUS_OK            0
#define X_NDS_OS_STATUS_FAIL          1
#define X_NDS_OS_STATUS_TIMEOUT       2

/* MEANWHILE keep these definitions for code that did not convert to xporting*/
#ifndef NDS_OS_STATUS_OK

#define NDS_OS_STATUS_OK            X_NDS_OS_STATUS_OK
#define NDS_OS_STATUS_FAIL          X_NDS_OS_STATUS_FAIL

#endif


typedef void X_NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */


enum
{
   X_NDS_OS_PRIORITY_00 = 0,               /* must be */
   X_NDS_OS_PRIORITY_01,
   X_NDS_OS_PRIORITY_02,
   X_NDS_OS_PRIORITY_03,
   X_NDS_OS_PRIORITY_04,
   X_NDS_OS_PRIORITY_05,
   X_NDS_OS_PRIORITY_06,
   X_NDS_OS_PRIORITY_07,
   X_NDS_OS_PRIORITY_08,
   X_NDS_OS_PRIORITY_09,
   X_NDS_OS_PRIORITY_10,
   X_NDS_OS_PRIORITY_11,
   X_NDS_OS_PRIORITY_12,
   X_NDS_OS_PRIORITY_13,
   X_NDS_OS_PRIORITY_14,
   X_NDS_OS_PRIORITY_15,
   X_NDS_OS_PRIORITY_16,
   X_NDS_OS_PRIORITY_17,
   X_NDS_OS_PRIORITY_18,
   X_NDS_OS_PRIORITY_19,
   X_NDS_OS_PRIORITY_20,
   X_NDS_OS_PRIORITY_21,
   X_NDS_OS_PRIORITY_22,
   X_NDS_OS_PRIORITY_23,
   X_NDS_OS_PRIORITY_24,
   X_NDS_OS_PRIORITY_25,
   X_NDS_OS_PRIORITY_26,
   X_NDS_OS_PRIORITY_27,
   X_NDS_OS_PRIORITY_28,
   X_NDS_OS_PRIORITY_29,
   X_NDS_OS_PRIORITY_30,
   X_NDS_OS_PRIORITY_31,
   X_NDS_OS_PRIORITY_32,
   X_NDS_OS_PRIORITY_33,
   X_NDS_OS_PRIORITY_34,
   X_NDS_OS_PRIORITY_35,
   X_NDS_OS_PRIORITY_36,
   X_NDS_OS_PRIORITY_37,
   X_NDS_OS_PRIORITY_38,
   X_NDS_OS_PRIORITY_39,
   X_NDS_OS_PRIORITY_40,
   X_NDS_OS_PRIORITY_41,
   X_NDS_OS_PRIORITY_42,
   X_NDS_OS_PRIORITY_43,
   X_NDS_OS_PRIORITY_44,
   X_NDS_OS_PRIORITY_45,
   X_NDS_OS_PRIORITY_46,
   X_NDS_OS_PRIORITY_47,
   X_NDS_OS_PRIORITY_48,
   X_NDS_OS_PRIORITY_49,
   X_NDS_OS_PRIORITY_50,
   X_NDS_OS_PRIORITY_51,
   X_NDS_OS_PRIORITY_52,
   X_NDS_OS_PRIORITY_53,
   X_NDS_OS_PRIORITY_54,
   X_NDS_OS_PRIORITY_55,
   X_NDS_OS_PRIORITY_56,
   X_NDS_OS_PRIORITY_57,
   X_NDS_OS_PRIORITY_58,
   X_NDS_OS_PRIORITY_59,
   X_NDS_OS_PRIORITY_60,
   X_NDS_OS_PRIORITY_61,
   X_NDS_OS_PRIORITY_62,
   X_NDS_OS_PRIORITY_63,
   X_NDS_OS_PRIORITY_64,
   X_NDS_OS_PRIORITY_65,
   X_NDS_OS_PRIORITY_66,
   X_NDS_OS_PRIORITY_67,
   X_NDS_OS_PRIORITY_68,
   X_NDS_OS_PRIORITY_69,
   X_NDS_OS_PRIORITY_70,
   X_NDS_OS_PRIORITY_71,
   X_NDS_OS_PRIORITY_72,
   X_NDS_OS_PRIORITY_73,
   X_NDS_OS_PRIORITY_74,
   X_NDS_OS_PRIORITY_75,
   X_NDS_OS_PRIORITY_76,
   X_NDS_OS_PRIORITY_77,
   X_NDS_OS_PRIORITY_78,
   X_NDS_OS_PRIORITY_79,
   X_NDS_OS_PRIORITY_80,
   X_NDS_OS_PRIORITY_81,
   X_NDS_OS_PRIORITY_82,
   X_NDS_OS_PRIORITY_83,
   X_NDS_OS_PRIORITY_84,
   X_NDS_OS_PRIORITY_85,
   X_NDS_OS_PRIORITY_86,
   X_NDS_OS_PRIORITY_87,
   X_NDS_OS_PRIORITY_88,
   X_NDS_OS_PRIORITY_89,
   X_NDS_OS_PRIORITY_90,
   X_NDS_OS_PRIORITY_91,
   X_NDS_OS_PRIORITY_92,
   X_NDS_OS_PRIORITY_93,
   X_NDS_OS_PRIORITY_94,
   X_NDS_OS_PRIORITY_95,
   X_NDS_OS_PRIORITY_96,
   X_NDS_OS_PRIORITY_97,
   X_NDS_OS_PRIORITY_98,
   X_NDS_OS_PRIORITY_99,
   X_NDS_OS_PRIORITY_100,
   X_NDS_OS_PRIORITY_101,
   X_NDS_OS_PRIORITY_102,
   X_NDS_OS_PRIORITY_103,
   X_NDS_OS_LASTPRIORITY = X_NDS_OS_PRIORITY_103
};

#include "os_comp_task_def.h"
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************
 *   X_NDS_OS_Init
 *****************************************************************************
 * Init of XOSGLUE comp.
 *****************************************************************************
 * Parameters 
 *****************************************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
int X_NDS_OS_Init(void);

/*****************************************************************************
 *   X_NDS_OS_Term
 *****************************************************************************
 * Terminate of XOSGLUE comp.
 *****************************************************************************
 * Parameters 
 *****************************************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
int X_NDS_OS_Term(void);
/**************************************************
*    X_NDS_OS_ChangePriority
***************************************************/
#ifdef PDM_SIMULATION  
unsigned char X_NDS_OS_ChangePriority(unsigned long process_handle,
                                      unsigned char priority);
#endif
/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbreviation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in bytes
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if task was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */

int X_NDS_OS_CreateProcess (char                  *process_abbreviation,
                             X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                             int                   priority_index,
                             unsigned long                 stack_size,
                             unsigned long                 queue_size,
                             int                   queue_item_size,
                             unsigned long                 *process_handle);

/**************************************************
 *   X_NDS_OS_Send_Message
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was successfully sent
 *  X_NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message);

/**************************************************
 *   X_NDS_OS_Get_Message
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was received
 *  X_NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message);


/**************************************************
 *   X_NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle,
                              int  init_val);

#ifdef SEM_DEBUG
int DEBUG_X_NDS_OS_CreateSemaphore (char * File, long Line,void **sem_handle,int  init_val, char * creatorName);

#define X_NDS_OS_CreateSemaphore(_sem_handle,_init_val,_creatorName)	DEBUG_X_NDS_OS_CreateSemaphore(__FILE__, __LINE__,_sem_handle,_init_val,_creatorName)
#endif

/**************************************************
 *   X_NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - on success.
 *  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_ReleaseSemaphore (void *sem_handle);

#ifdef SEM_DEBUG
int DEBUG_X_NDS_OS_ReleaseSemaphore (char * File, long Line,void *sem_handle);


#define X_NDS_OS_ReleaseSemaphore(_sem_handle)	DEBUG_X_NDS_OS_ReleaseSemaphore(__FILE__, __LINE__,_sem_handle)
#endif

/**************************************************
 *   X_NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - on success.
 *  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_RequestSemaphore (void *sem_handle);

#ifdef SEM_DEBUG
int DEBUG_X_NDS_OS_RequestSemaphore (char * File, long Line,void *sem_handle);

#define X_NDS_OS_RequestSemaphore(_sem_handle)	DEBUG_X_NDS_OS_RequestSemaphore(__FILE__, __LINE__,_sem_handle)
#endif

/**************************************************
 *   X_NDS_OS_RequestSemaphoreWithTimeout
 **************************************************
 * Stops task execution until semaphore is released.
 * On exit semaphore is locked for causing task,
 * if the time-out interval not elapses. Otherwise other
 * task did not return semaphore (time-out interval
 * elapses)!!!
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 *             timeout    - timeout, in ticks of system clock.
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK      - on success.
 *  X_NDS_OS_STATUS_FAIL    - if semaphore handle is invalid.
 *  X_NDS_OS_STATUS_TIMEOUT - if time-out interval elapses.
 */
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem_handle, unsigned long timeout);

#ifdef SEM_DEBUG
int DEBUG_X_NDS_OS_RequestSemaphoreWithTimeout(char * File, long Line,
											   void *sem_handle,
											   unsigned long timeout);
#define X_NDS_OS_RequestSemaphoreWithTimeout(_sem_handle, _timeout)	\
				DEBUG_X_NDS_OS_ReleaseSemaphore(__FILE__, __LINE__,_sem_handle,_timeout)
#endif



/**************************************************
 *   X_NDS_OS_DestroySemaphore
 **************************************************
 * Is called to destroy semaphore
 **************************************************
 * Parameters: sem_handle - pointer to semaphore.
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully destroyed
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
 int X_NDS_OS_DestroySemaphore (void *sem_handle);

/**************************************************
 *   X_NDS_OS_Enter_Critical, X_NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
void   X_NDS_OS_Enter_Critical (void);
void   X_NDS_OS_Exit_Critical (void);

/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  X_NDS_OS_Time_Tick_Per_Sec (void);

/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void   X_NDS_OS_Time_Delay (unsigned long delay);

/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  X_NDS_OS_Get_Time_In_Ticks (void);


/**************************************************/
/**************************************************/
/*     This functions are for future use only     */
/**************************************************/
/**************************************************/

/**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends variable length message to the process
 * defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was successfully sent
 *  X_NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size);

/**************************************************
 *   X_NDS_OS_Get_MessageEx
 **************************************************
 * Receives variable length message sent to the
 * process defined by process_handle.
 * It is a blocking call.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was received
 *  X_NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len);

/**************************************************
 *   X_NDS_OS_Get_Task_Handle
 **************************************************
 * Returns the task id of the current process. 
 * NOTE: The function returns the native OS task ID and not the process handle that was returned in 
 * X_NDS_OS_CreateProcess function !!!. 
 * Since the function might be called within a task that wasn't created via XOSGLUE (i.e. EPG) this
 * function must returned native OS task id.
 * 
 *
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Task_Handle (void);

/**************************************************
 *   X_NDS_OS_Print10
 **************************************************
 * Prints to the debug console using up to 10 arguments
 **************************************************
 * Parameters  format - format of what to be printed
 *             parm   - list of arguments
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
typedef void* X10[10];
int X_NDS_OS_Print10(char* format, X10 parm);


/* Extended portion for XSI engine timer service implementation */

#define X_NDS_OS_TIMER_WAIT_FOREVER     0xFFFFFFFF

void *X_NDS_OS_Create_Timer_Object(void);
unsigned long X_NDS_OS_Get_Time_In_Mseconds(void);
int X_NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period);
int X_NDS_OS_Abort_Timer_Object(void *tobj);

#ifdef SEM_DEBUG
int X_NDS_OS_DisplaySemStat ();
int X_NDS_OS_InitSemDisp ();
int  X_NDS_OS_SetSemName (char * SemName,int SemIndex);
static char *DebugCurrentThread();
int SaveLockStat(char * File,int Line,unsigned long	db_handle,int HandleNumLocks ,int stat, int wait);
#endif

#if defined(XTVSER_CONFIG_WATCHDOG_ON)
typedef enum _DEADLOCK_STATE
{
	DEADLOCK_HANDLING_DISABLED,
	DEADLOCK_HANDLING_ENABLED,
	TASK_SWITCH_HOOK_ADDED
} DEADLOCK_STATE;
void X_NDS_OS_SetDeadLockState(DEADLOCK_STATE state);
#endif /*  XTVSER_CONFIG_WATCHDOG_ON */

#if defined (XTVSER_CONFIG_OS_VXWORKS) && defined (XTVSER_CONFIG_CPU_MIPS)	
	void X_NDS_OS_AddExceptionHook(void);
	#define X_NDS_OS_ADD_EXCEPTION_HOOK() X_NDS_OS_AddExceptionHook()
#else
	#define X_NDS_OS_ADD_EXCEPTION_HOOK()
#endif

extern const char *XOSGLUE_VersionString;

/*****************************************************************************
 *   XOSGLUE_GetTaskInfo
 *****************************************************************************
 * The function will return the task info
 *****************************************************************************
 * Parameters 
 *    p_task_id - task ID (always)
 *    p_task_name - task name whenever it is available. minimum length of 
 *                  the buffer should be X_NDS_MAX_PROC_NAME + 1
 *****************************************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
int XOSGLUE_GetTaskInfo(unsigned long *p_task_id, char **pp_task_name);

/*****************************************************************************
 *   X_NDS_OS_GetStackInfo
 *****************************************************************************
 * The function will return the stack info
 *****************************************************************************
 * Parameters 
 *    p_stack_usage_bytes - stack usage (bytes)
 *    p_total_stack_size_bytes - total stack size (bytes)
 *****************************************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
int X_NDS_OS_GetStackInfo(unsigned long *p_stack_usage_bytes, unsigned long *p_total_stack_size_bytes);

#ifdef __cplusplus
}
#endif

#endif /* _XPORTING_H_ */
