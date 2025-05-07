/* ***************************************************************************
*  Copyright (c) 2013  : Cisco Video Technology India Private Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology India Private Limited
* without whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Graphics
*  Task/Module Name    : Worker Thread Library API Header
*  File Name           : worker_thread.h
*  Author              : Janakiram Raghumandala
*  Originated          : Janakiram Raghumandala
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vvatsyay  $$Date:   Oct 09 2013 16:35:24  $
*
******************************************************************************/

#define WORKER_THREAD_STACK_SIZE_IN_BYTES (WORKER_THREAD_Q_SIZE*1024)

typedef enum
{
    WT_JOB_INVOKE  = 0,
    WT_KILL_THREAD
}THREAD_ACTION;

typedef enum
{
    STATE_FREE = 0,
    STATE_BUSY,
    STATE_KILLED
}THREAD_RUNNING_STATE;

/* JOBS ***************/
typedef struct job__
{
    JOB_DESCRIPTION jd;
    uint32_t id;
    struct job__ *next;
}JOB;


typedef struct
{
    pthread_t id;  /* Not useful for now? */ 
    OS_EVENT *event_queue;
    THREAD_RUNNING_STATE state;
    void *queue_pointers[WORKER_THREAD_Q_SIZE];
    int32_t thread_index;
}WORKER_THREAD;

/*
 *  Function Name : WorkerThread_JobsLockInit
 *  Description   : This function creates the semaphore for controlling the access
 *                  while performing the job in the Worker Thread
 *  Parameters    :                                                                                                                                                                  
 *                  
 *  Returns       : 
 */
int16_t WorkerThread_JobsLockInit(void);

/*
 *  Function Name : WorkerThread_JobsLock
 *  Description   : This function locks the semaphore for controlling the access
 *                  while performing the job in the Worker Thread
 *  Parameters    :                                                                                                                                                                  
 *                  
 *  Returns       : Success / Failure
 */
int16_t WorkerThread_JobsLock(void);

/*
 *  Function Name : WorkerThread_JobsUnlock
 *  Description   : This function unlocks the semaphore for controlling the access
 *                  while performing the job in the Worker Thread
 *  Parameters    :                                                                                                                                                                  
 *                  
 *  Returns       : Success / Failure
 */
int16_t WorkerThread_JobsUnlock(void);

/*
 *  Function Name : WorkerThread_JobMalloc
 *  Description   : This function allocates memory to the required task. The 
 *                  memory is allocated through daVinciHEAP_allocate() and 
 *                  DAVINCI_HEAP_WORKER_THREAD is used to keep track of the memory.
 *  Parameters    :
 *                  @size(Input) - Gives size of the memory allocation required 
 *                                 by the task.
 *
 *  Returns       :
 */
void *WorkerThread_JobMalloc(size_t size);

/*
 *  Function Name : WorkerThread_JobFree
 *  Description   : This function frees allocated memory. The memory was allocated
 *                  through daVinciHEAP_allocate() and DAVINCI_HEAP_WORKER_THREAD was
 *                  used to keep track of the memory.
 *  Parameters    :
 *                  @mem(Input) - gives memory size to be freed, allocated before 
 *                                by the task.
 *
 *  Returns       :
 */
void WorkerThread_JobFree(void *mem);

