/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
  This file gives infrastructures for tests to use multi threads in MOR & Fusion.
  In MOR we could use porting layer but we experienced problem with waiting 
  for threads to finish.

  ===========================================================================
  VSS file:    $Workfile: multi_threads_auxiliaries.c $    $Revision: 1 $
  VSS last change:    $Author: nditur $    $Date: 27/9/12 08:00 $    
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include "multi_threads_auxiliaries.h"
#include "TestXtvfs.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* Structure passed to threads */
typedef struct {
	X_NDS_OS_MAIN_FUNCTION* f;
	p_msq_t*		  msq;
} thread_param_t;

#define MTTSTAUX_FIRST_PROCESS_HANDLE           100
#define MTTSTAUX_STATUS_OK               0
#define MTTSTAUX_STATUS_FAIL             1

#define DebugOut printf
#define ErrorOut printf

#ifdef MOR_TEST
/* Printf mutex */
pthread_mutex_t __out_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif
/*****************************************************************************\
  \Static Functions Declarations
\*****************************************************************************/
	
static p_msq_t* PCreateMessageQueue(unsigned long queue_size, int queue_item_size);
static void* task_main_wrapper(void* par);
static void task_cleanup(void* par);
static void PDestroyMessageQueue(p_msq_t* msq);
static void PSemaphoreRequest(p_sema_t* sem);
static void PSemaphoreRelease(p_sema_t* sem);

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/**************************************************
 *    MTTSTAUX_CreateProcess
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
 *  MTTSTAUX_STATUS_OK    - if task was successfully created
 *  MTTSTAUX_STATUS_FAIL  - if task was not created for any reason.
 */

int MTTSTAUX_CreateProcess (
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
    int                 ProcessHandle;

/*   if(stack_size < PTHREAD_STACK_SIZE)*/
/*  stack_size = PTHREAD_STACK_SIZE;*/
	DebugOut("MTTSTAUX_CreateProcess(%s, %p, %d, %lu, %lu, %d, %p)\n",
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
		ErrorOut("MTTSTAUX_CreateProcess:pthread_attr_init");
		return MTTSTAUX_STATUS_FAIL;
	}
	DebugOut("before get stack size\n") ;
	pthread_attr_getstacksize (&attr, &min_stack_size);
	if(stack_size < min_stack_size)
          stack_size = min_stack_size;
	DebugOut("before get stack size and comparing to zero\n") ;
	if(pthread_attr_setstacksize(&attr, stack_size) <= 0)
	{
		ErrorOut("MTTSTAUX_CreateProcess:pthread_attr_setstacksize\n");
	}
	DebugOut("before set detach state\n") ;
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

	DebugOut("before malloc\n") ;
	/* Setup param for thread */
	param = (thread_param_t*) malloc(sizeof(thread_param_t));
	if(!param){
		ErrorOut("NDS_OS_CreateProcess:malloc(sizeof(thread_param_t))");
		return MTTSTAUX_STATUS_FAIL;
	}
	param->f = task_main_function;
	DebugOut("before create message queue\n") ;
	param->msq = PCreateMessageQueue( queue_size, queue_item_size);
	if(!param->msq)
	{
		ErrorOut("NDS_OS_CreateProcess:PCreateMessageQueue");
		return MTTSTAUX_STATUS_FAIL;
	}
	DebugOut("before create thread\n") ;
	/* Create the thread */
	retval = pthread_create(&thread,
			&attr,
			task_main_wrapper,
			param);
	DebugOut("after create thread\n") ;
	if(retval != 0)
	{
		ErrorOut("NDS_OS_CreateProcess:pthread_create\n");
		return MTTSTAUX_STATUS_FAIL;
	}

#ifndef NO_PRIORITY_SCHEDULE
	schedparam.sched_priority = priority_index;
	if(pthread_setschedparam(thread, SCHED_RR, &schedparam) != 0)
	{
		ErrorOut("MTTSTAUX_CreateProcess:pthread_setschedparam\n");
	}
	DebugOut("MTTSTAUX_CreateProcess:PRIO is (%d)\n", schedparam.sched_priority);
#endif
    ProcessHandle =  (unsigned long)param->msq + MTTSTAUX_FIRST_PROCESS_HANDLE;
	DebugOut("MTTSTAUX_CreateProcess:initalized (%p) -> THREADID=%lu\n", param->msq, thread);
 
	/* Set the return values */
	
	*process_handle = ProcessHandle; 

	return MTTSTAUX_STATUS_OK;
}


static p_msq_t* PCreateMessageQueue(unsigned long queue_size, int queue_item_size)
{
	p_msq_t* msq;
	int i, j;
	pthread_mutexattr_t attr;
	pthread_condattr_t  wait_attr;
	if(queue_size == 0) return NULL;
	if(queue_item_size <= 0) return NULL;

	/* Allocate the message queue structure */
	msq = (p_msq_t*) malloc(sizeof(p_msq_t));
	if(!msq)
	{
		return NULL;
	}

	/* Allocate the message queue */
	msq->queue = (char**)malloc(queue_size * sizeof(char*));
	if(!msq->queue)
	{
		perror("PCreateMessageQueue:malloc(queue_size)");
		free(msq);
		return NULL;
	}
	memset(msq->queue, 0, queue_size * sizeof(char*));

	/* Create mutex */
	pthread_mutexattr_init(&attr);
	if(pthread_mutex_init(&(msq->mutex), &attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		free(msq);
		return NULL;
	}

	/* Create conditional variable for waiting */
	pthread_condattr_init(&wait_attr);
	if(pthread_cond_init(&(msq->wait), &wait_attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		pthread_condattr_destroy(&wait_attr);
		pthread_mutex_destroy(&(msq->mutex));
		free(msq);
		return NULL;
	}

	/* Allocate the queue items */
	for(i = 0; i < queue_size; i++)
	{
		msq->queue[i] = malloc(queue_item_size);
		if(!msq->queue[i])
		{
			perror("PCreateMessageQueue:malloc(queue_item_size)");
			for(j = 0; j < queue_size; j++)
			{
				if(msq->queue[j]) free(msq->queue[j]);
			}
			free(msq);
			return NULL;
		}
	}

	msq->queue_size = queue_size;
	msq->queue_item_size = queue_item_size;

	msq->queue_head  = 0;
	msq->queue_count = 0;

        /* Clean up */
	pthread_mutexattr_destroy(&attr);
	pthread_condattr_destroy(&wait_attr);

	return msq;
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
 *    task_cleanup
 **************************************************
 * Cleanup function for threads
 **************************************************
 */
static void task_cleanup(void* par)
{
	thread_param_t* param = (thread_param_t*) par;

	DebugOut("task_main_wrapper:cleanup\n");

	/* Cleanup */
	DebugOut("Before destroy message queue\n");
	PDestroyMessageQueue(param->msq);

	/* Free memory */
	DebugOut("Before free memory\n");
	free(param);

	DebugOut("task_main_wrapper:cleanup Ended\n");
}

static void PDestroyMessageQueue(p_msq_t* msq)
{
	int i;
	if(!msq) return;

	DebugOut(" Before pthread_mutex_destroy(&(msq->mutex) \n");
	pthread_mutex_destroy(&(msq->mutex));
	DebugOut(" Before pthread_cond_destroy(&(msq->wait)) \n");
	pthread_cond_destroy(&(msq->wait));

	for(i = 0; i < msq->queue_size; i++)
	{
	       DebugOut(" Before free queue[%d] \n",i);
		if(msq->queue[i]) free(msq->queue[i]);
		msq->queue[i] = NULL;
	}
	free(msq->queue);
	msq->queue = NULL;

	free(msq);

	DebugOut(" End of destroy queue \n");
}

/**************************************************
 *   MTTSTAUX_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  MTTSTAUX_STATUS_OK    - on success.
 *  MTTSTAUX_STATUS_FAIL  - if semaphore handle is invalid.
 */
int MTTSTAUX_RequestSemaphore (void *sem_handle)
{
	DebugOut("MTTSTAUX_RequestSemaphore(%lu)\n", (unsigned long)sem_handle);

	PSemaphoreRequest((p_sema_t*)sem_handle);
	return MTTSTAUX_STATUS_OK;
}

/**************************************************
 *   MTTSTAUX_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  MTTSTAUX_STATUS_OK    - on success.
 *  MTTSTAUX_STATUS_FAIL  - if semaphore handle is invalid.
 */
int MTTSTAUX_ReleaseSemaphore (void *sem_handle)
{
	DebugOut("MTTSTAUX_ReleaseSemaphore(%lu)\n", (unsigned long)sem_handle);

	PSemaphoreRelease((p_sema_t*)sem_handle);
	return MTTSTAUX_STATUS_OK;
}

static void PSemaphoreRequest(p_sema_t* sem)
{
	int out = 0;
	if(!sem) return;

	pthread_mutex_lock(&(sem->mutex));
	do {
		if(sem->semval > 0)
		{
			sem->semval--;
			out = 1;
		}
		else
		{
			pthread_cond_wait(&(sem->wait), &(sem->mutex));
 		}
	} while(!out);
	pthread_mutex_unlock(&(sem->mutex));
}

static void PSemaphoreRelease(p_sema_t* sem)
{
  int ret;
	if(!sem) return;

	pthread_mutex_lock(&(sem->mutex));
	sem->semval++;
	ret = pthread_cond_signal(&(sem->wait)); /* Wake up one waiting thread */
	if (ret) {
	  printf("\n !!!!!PSemaphoreRelease: pthread_cond_signal error !!!!!");
	}
	
	pthread_mutex_unlock(&(sem->mutex));
}

