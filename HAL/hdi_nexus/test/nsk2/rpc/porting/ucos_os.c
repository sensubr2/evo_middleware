/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: ucos_os.c $
 * $brcm_Revision: M3_NDS_HDI4/4 $
 * $brcm_Date: 6/16/09 7:42a $
 *
 * Module Description: This file was obtained from NDS.
 *  Copyright (C) 2004  : NDS Ltd.
 * 
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * 
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * 
 * ===========================================================================
 * Purpose: XTV Porting layer for Linux header file
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/os/ucos_os.c $
 * 
 * M3_NDS_HDI4/4   6/16/09 7:42a agadre
 * CSP237016: Update server side components to match version M.
 * 
 * M3_NDS_HDI4/3   5/8/09 9:22a agadre
 * CSP228725: Use the task priority manager to figure out the task
 * priority to use.
 * 
 * M3_NDS_HDI4/2   4/10/09 10:22a agadre
 * CSP208604: Use the standard BKNI interface.
 * 
 * yonglu_97454_NDS_HDI4/3   1/7/08 4:20p yonglu
 * CSP142245:
 * 
 * yonglu_97454_NDS_HDI4/2   11/30/07 4:08p yonglu
 * CSP142245:
 * 
 * yonglu_97454_NDS_HDI4/1   11/15/07 2:57p yonglu
 * CSP142245:
 *
 *
 ***************************************************************************/
#include <stdio.h>
#include "ucos.h"

#include "bstd.h"
#include "bkni.h"
#include "bkni_ucos.h"


#include "ucosdef.h"
#include "xporting.h"
#include "nexus_base.h"

#include "bcmtaskpriority.h"

/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbrivation  - Identifier of process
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
 *  NDS_OS_STATUS_OK    - if task was successfully created
 *  NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */
int X_NDS_OS_CreateProcess (
		char                  *process_abbrivation,
		NDS_OS_MAIN_FUNCTION  *task_main_function,
		int                   priority_index,
		unsigned long         stack_size,
		unsigned long         queue_size,
		int                   queue_item_size,
		unsigned long         *process_handle)
{
	BERR_Code rc;
	BKNI_QHandle     *ptr_que_handl;
	NEXUS_ThreadSettings	ThreadSettings;
	unsigned int			taskPriority;	
	NEXUS_ThreadHandle		taskHandle;	

    ptr_que_handl   = BKNI_Malloc(sizeof(BKNI_QHandle));
	BKNI_Memset(ptr_que_handl, 0, sizeof(BKNI_QHandle));

	rc = BKNI_CreateQ(ptr_que_handl, (uint32_t )queue_size, "NA");
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_CreateProcess: Failed to create que_handl");
		return NDS_OS_STATUS_FAIL;
	}

	*process_handle = (unsigned long )(*ptr_que_handl);

	/* Create the main task here */
	NEXUS_Thread_GetDefaultSettings(&ThreadSettings);
	if (!BCMTaskMgr_GetTaskPriority(priority_index, &taskPriority))
	{
		BKNI_Printf("Unable to allocate task on priority band %d.\n", priority_index);
		BKNI_Fail();
	}
	ThreadSettings.priority = taskPriority;
	taskHandle = NEXUS_Thread_Create("process_abbrivation",
		task_main_function, (void *) NULL,  &ThreadSettings); 	

	if (!taskHandle)
	{
		BKNI_Printf("Failed to create task");
		return NDS_OS_STATUS_FAIL;
	}
	else
	{
		return X_NDS_OS_STATUS_OK;
	}	
}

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
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	return ( X_NDS_OS_Send_MessageEx (process_handle, &message, sizeof(unsigned long)) );
}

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
int X_NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message)
{
	return ( X_NDS_OS_Get_MessageEx (process_handle, message, sizeof(unsigned long)) );
}

/**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void* message, int item_size)
{
	BERR_Code rc;
	BKNI_QHandle que_handl;

	que_handl = (BKNI_QHandle ) process_handle;


	rc = BKNI_SendQ(que_handl, 
					message, 
					(uint32_t )item_size);
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_Send_MessageEx: Failed to send message");
		return NDS_OS_STATUS_FAIL;
	}

	return NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_Get_MessageEx
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_MessageEx (unsigned long process_handle, void *message, int max_len)
{
	BERR_Code rc;
	BKNI_QHandle que_handl;

	que_handl = (BKNI_QHandle ) process_handle;


	rc = BKNI_ReceiveQ(que_handl, 
					   message, 
					   0);
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_Get_MessageEx: Failed to receive message");
		return NDS_OS_STATUS_FAIL;
	}

	return NDS_OS_STATUS_OK;
}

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
 *  NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	BERR_Code rc;

	rc = BKNI_CreateSemaphore((BKNI_SemHandle *)sem_handle, init_val, init_val + 1, NULL);

	//BKNI_Printf("Create semaphore %p init = %d.\n", *sem_handle, init_val);

	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_CreateSemaphore: Failed to create semaphore\n");
		return NDS_OS_STATUS_FAIL;
	}

	if(!(*sem_handle)) return NDS_OS_STATUS_FAIL;
	return NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	BERR_Code rc;

	//BKNI_Printf("X_NDS_OS_ReleaseSemaphore release semaphore %p.\n", sem_handle);

	rc = BKNI_ReleaseSemaphore((BKNI_SemHandle ) sem_handle);
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_ReleaseSemaphore: Failed to release semaphore\n");
		return NDS_OS_STATUS_FAIL;
	}
	return NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	BERR_Code rc;

	//BKNI_Printf("X_NDS_OS_RequestSemaphore Request semaphore %p.\n", sem_handle);
	
	rc = BKNI_AcquireSemaphore((BKNI_SemHandle ) sem_handle, 640000);
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("X_NDS_OS_RequestSemaphore: Failed to request semaphore %p XXError = %d\n", sem_handle, rc);
		return NDS_OS_STATUS_FAIL;
	}
	return NDS_OS_STATUS_OK;
}


/**************************************************
 *   X_NDS_OS_Enter_Critical, X_NDS_OS_Exit_Critical

 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */

void X_NDS_OS_Enter_Critical(void)
{
	BKNI_EnterCriticalSection();
}

void X_NDS_OS_Exit_Critical(void)
{
	BKNI_LeaveCriticalSection();
}

/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
#define MSEC2TICKS(msec)        ((msec+9)/10)

unsigned long X_NDS_OS_Time_Tick_Per_Sec(void)
{
	/* Defined in <bits/time.h> that is included by <sys/times.h> */
/*
bg - Not good:
==============
from times() man page:
NOTES
       The number of clock ticks per second can be obtained using
              sysconf(_SC_CLK_TCK);
       In  POSIX-1996 the symbol CLK_TCK (defined in <time.h>) is mentioned as
       obsolescent. It is obsolete now.
*/

/*	return (CLK_TCK);*/
	unsigned long ticks = MSEC2TICKS(1000);
    return ticks;
}


/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void X_NDS_OS_Time_Delay (unsigned long delay_in_ticks)
{
		OSTimeDly(delay_in_ticks);
}

void X_NDS_OS_Time_Sleep_In_Milliisec (unsigned long sleep_in_millisec)
{
		BKNI_Sleep(sleep_in_millisec);
}
/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Time_In_Ticks (void)
{
	ULONG ticks;

    ticks = OSTimeGet();

	return ticks;
}

