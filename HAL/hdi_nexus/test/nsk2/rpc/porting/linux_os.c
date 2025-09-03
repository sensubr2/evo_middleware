/***************************************************************************
 *     Copyright (c) 2005, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:$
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
 * $brcm_Log: $
 *
 *
 ***************************************************************************/
#include "linuxdef.h"
#include "xporting.h"
#include "p_sema.h"
#include "p_msg.h"


#include <unistd.h>
#include <time.h>
#include <malloc.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/times.h>
#include <sys/time.h>

/* Printf mutex */
pthread_mutex_t __out_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Structure passed to threads */
typedef struct {
	X_NDS_OS_MAIN_FUNCTION* f;
	p_msq_t*	      msq;
} thread_param_t;

/**************************************************
 *    task_cleanup
 **************************************************
 * Cleanup function for threads
 **************************************************
 */
static void task_cleanup(void* par)
{
	thread_param_t* param = (thread_param_t*) par;

	DebugOut("task_main_wrapper:cleanup\n",);

	/* Cleanup */
	PDestroyMessageQueue(param->msq);

	/* Free memory */
	free(param);
}

/**************************************************
 *    task_main_wrapper
 **************************************************
 * Wraps the call to the main function of threads.
 **************************************************
 * Parameters  par  - Pointer to thread_param_t
 *                    structure that contains the
 *                    pointer to the real thread
 *                    main function and additional
 *                    information.
 **************************************************
 */
 
static void* task_main_wrapper(void* par)
{
	thread_param_t* param = (thread_param_t*) par;

	fprintf(stderr, "New VerifierThread (PID=%d, PPID=%d)\n",
			getpid(), getppid());

	if(!param)
	{
		pthread_exit(NULL);
		return NULL;
	}

	/* Initialize the thread */
	/*************************/

	/* Install a cleanup function */
	pthread_cleanup_push(task_cleanup, par);

	/* Call the NDS thread main function */
	/*************************************/
	DebugOut("task_main_wrapper(%p, %p)\n", param->f, param->msq);
	param->f(NULL);





	/* Execute the cleanup function */
	/********************************/
	DebugOut("task_main_wrapper(%p, %p) TERMINATED\n",
			param->f, param->msq);
	pthread_cleanup_pop(1);

	/* Exit the thread */
	/*******************/
	pthread_exit(NULL); /* Never returns */
}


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
#define ErrorOut printf
int X_NDS_OS_CreateProcess (
		char                  *process_abbrivation,
		X_NDS_OS_MAIN_FUNCTION  *task_main_function,
		int                   priority_index,
		unsigned long         stack_size,
		unsigned long         queue_size,
		int                   queue_item_size,
		unsigned long         *process_handle)
{
	int retval;
	pthread_t           thread;
	pthread_attr_t      attr;
#ifndef NO_PRIORITY_SCHEDULE
	struct sched_param  schedparam;
#endif
	thread_param_t*     param;
	size_t              min_stack_size;
	/*   if(stack_size < PTHREAD_STACK_SIZE) */
        /*  stack_size = PTHREAD_STACK_SIZE; */
	DebugOut("X_NDS_OS_CreateProcess(%s, %p, %d, %lu, %lu, %d, %p)\n",
			process_abbrivation,
			task_main_function,
			priority_index,
			stack_size,
			queue_size,
			queue_item_size,
			process_handle);

	/* Set thread attributes */
	if(pthread_attr_init(&attr) != 0)
	{
		ErrorOut("X_NDS_OS_CreateProcess:pthread_attr_init");
		return NDS_OS_STATUS_FAIL;
	}
	pthread_attr_getstacksize (&attr, &min_stack_size);
	if(stack_size < min_stack_size)
          stack_size = min_stack_size;

ErrorOut("\nmin_stack_siz = %d stack_size = %d \n",min_stack_size,stack_size);
	if(pthread_attr_setstacksize(&attr, stack_size) <= 0)
	{
		ErrorOut("X_NDS_OS_CreateProcess:pthread_attr_setstacksize");
		/*		return NDS_OS_STATUS_FAIL; */
	}
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

	/* Setup param for thread */
	param = (thread_param_t*) malloc(sizeof(thread_param_t));
	if(!param){
		ErrorOut("X_NDS_OS_CreateProcess:malloc(sizeof(thread_param_t))");
		return NDS_OS_STATUS_FAIL;
	}
	param->f = task_main_function;
	param->msq = PCreateMessageQueue( queue_size, queue_item_size);
	if(!param->msq)
	{
		ErrorOut("X_NDS_OS_CreateProcess:PCreateMessageQueue");
		return NDS_OS_STATUS_FAIL;
	}

	/* Create the thread */
	retval = pthread_create(&thread,
			&attr,
			task_main_wrapper,
			param);
	if(retval != 0)
	{
		ErrorOut("X_NDS_OS_CreateProcess:pthread_create");
		return NDS_OS_STATUS_FAIL;
	}

#ifndef NO_PRIORITY_SCHEDULE
	/* if(pthread_attr_setschedpolicy(&attr, SCHED_OTHER) != 0)
	 if(pthread_attr_setschedpolicy(&attr, SCHED_RR))
	 if(pthread_attr_setschedpolicy(&attr, SCHED_FIFO))
	 {
		 ErrorOut("NDS_OS_CreateProcess:pthread_attr_setschedpolicy");
		 return NDS_OS_STATUS_FAIL;
	 }
*/
	schedparam.sched_priority =  X_NDS_OS_LASTPRIORITY - priority_index ;
	if(pthread_setschedparam(thread, SCHED_RR, &schedparam) != 0)
	{
		ErrorOut("X_NDS_OS_CreateProcess:pthread_setschedparam");
		/*		return NDS_OS_STATUS_FAIL; */
	}
	DebugOut("X_NDS_OS_CreateProcess:PRIO is (%d)\n", schedparam.sched_priority);
#endif

	DebugOut("NDS_OS_CreateProcess:initalized (%p) -> THREADID=%lu\n", param->msq, thread);

	/* Set the return values */
	*process_handle = (unsigned long)param->msq;

	return X_NDS_OS_STATUS_OK;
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
	p_msq_t* msq;

	msq = (p_msq_t*) process_handle;

	DebugOut("X_NDS_OS_Send_Message(%lu, %lX)\n", process_handle, message);

	if(PSendMessage(msq, message, item_size) != 0)
	{
		DebugOut("X_NDS_OS_Send_Message(%lu, %lX) FAILED\n", process_handle, message);
		return NDS_OS_STATUS_FAIL;
	}
	DebugOut("X_NDS_OS_Send_Message(%lu, %lX) done\n", process_handle, message);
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
	p_msq_t* msq;


	msq = (p_msq_t*) process_handle;

	DebugOut("X_NDS_OS_Get_Message(%lu, %p)\n", process_handle, message);

	if(PReceiveMessage(msq, message, max_len) != 0)
	{
		DebugOut("X_NDS_OS_Get_Message(%lu, %p) FAILED\n", process_handle, message);
		return NDS_OS_STATUS_FAIL;
	}
	DebugOut("X_NDS_OS_Get_Message(%lu, %p) done \n", process_handle, message);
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
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i)\n", sem_handle, init_val);

	*sem_handle = PSemaphoreCreate(init_val);
	if(!(*sem_handle)) return NDS_OS_STATUS_FAIL;
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i) -> %lu\n", sem_handle, init_val, *((unsigned long*)sem_handle));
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
	DebugOut("NDS_OS_ReleaseSemaphore(%lu)\n", (unsigned long)sem_handle);

	PSemaphoreRelease((p_sema_t*)sem_handle);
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
	DebugOut("X_NDS_OS_RequestSemaphore(%lu)\n", (unsigned long)sem_handle);
	
	PSemaphoreRequest((p_sema_t*)sem_handle);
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
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void X_NDS_OS_Enter_Critical(void)
{
	DebugOut("X_NDS_OS_Enter_Critical()\n",);
	pthread_mutex_lock(&mutex);
}

void X_NDS_OS_Exit_Critical(void)
{
	DebugOut("X_NDS_OS_Exit_Critical()\n",);
	pthread_mutex_unlock(&mutex);
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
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
    return (sysconf(_SC_CLK_TCK));
}


/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void X_NDS_OS_Time_Delay (unsigned long delay)
{
	struct timeval tv;
	unsigned long ticks_per_second = X_NDS_OS_Time_Tick_Per_Sec();    
	tv.tv_sec  = delay / ticks_per_second;
	tv.tv_usec = (delay % ticks_per_second) * (1000000 / ticks_per_second);
	select(0, NULL, NULL, NULL, &tv);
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
	struct tms currentTime;
	register clock_t ticks;

	/* times() returns the current system time in ticks */
    ticks = times(&currentTime);


	return ticks;
}



