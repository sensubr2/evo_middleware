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
#include <string.h>
#include <pthread.h>
#include "type.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "ucos.h"
#include "ucos_ii.h"
#include "worker_thread_api.h"
#include "worker_thread.h"

/* Static Variables */
static JOB *queue = NULL;
static WORKER_THREAD workerThread[WORKER_THREAD_COUNT];

/* Static Functions */
static void workerThreadMain(void *params);
static JOB* jobGetNext(void);

/* Extern Functions */
extern void OSThreadSetAffinity(int cpus_to_use);

/*
*  Function Name : runWorkerThreads
*  Description   : This function creates the specified number of threads and
*                  function pointer is assigned to the thread.
*  Parameters    :
*                  
*  Returns       : Returns status - Success / Failure
*/
static int32_t runWorkerThreads(void)
{

    int32_t status = ERR_DAVINCI_OK;
    int8_t i = 0;
    DBG((CVR_MJR, MOD_DV3, "Enter"));
    
    for (i = 0; i < WORKER_THREAD_COUNT; i++)
    {
        DBG((CVR_MJR, MOD_TRD, "Creating & Running thread[%d]",i));
        status = OSTaskCreate(workerThreadMain, &workerThread[i].id, 
                             (WORKER_THREAD_UCOS_PRIORITY),
                             (void *)(&(workerThread[i].thread_index)), NULL, 
                             WORKER_THREAD_STACK_SIZE_IN_BYTES); 
        if (status != ERR_DAVINCI_OK)
        {
            DBG((CVR_FTL, MOD_TRD, "FATAL : Task Creation FAILED"));
            status = ERR_DAVINCI_FAILED;
            goto exit;
        }
    }

    exit:
    DBG((CVR_MJR, MOD_TRD, "Exit : status = %d", status));
    return status;
}

 /*
 *  Function Name : WorkerThread_Init
 *  Description   : This function creates the specified number of threads and
 *                  turns them to sleep until invoked by some task
 *  Parameters    :
 *                  
 *  Returns       : 
 */
int32_t WorkerThread_Init(void) /* INTERFACE */
{
    int32_t i = 0;
    int32_t threadCount = WORKER_THREAD_COUNT;
    int32_t status = ERR_DAVINCI_OK;
    
    DBG((CVR_MJR, MOD_TRD, "Enter : threadCount = %d", threadCount));
    status = WorkerThread_JobsLockInit();
    if (status != ERR_DAVINCI_OK)
    {
        status = ERR_DAVINCI_FAILED;
        goto exit;
    }

    for (i = 0; i < threadCount; i++)
    {
        workerThread[i].state = STATE_FREE;
        workerThread[i].event_queue = OSQCreate(
                                        (void **)&workerThread[i].queue_pointers,
                                        WORKER_THREAD_Q_SIZE);
		if(workerThread[i].event_queue == NULL)
		{
			status = ERR_DAVINCI_FAILED;
			DBG((CVR_FTL, MOD_TRD, "FATAL : OS Queue creation FAILED"));
			goto exit;
		}
        workerThread[i].thread_index = i;
    }
    
    status = runWorkerThreads();
    if(status != ERR_DAVINCI_OK)
    {
        status = ERR_DAVINCI_FAILED;
        goto exit;        
    }

    exit:
    DBG((CVR_MJR, MOD_TRD, "Exit : status = %d", status));
    return status;
}

/*
*  Function Name : jobIdGenerateNew
*  Description   : This function generates unique job ID.
*  Parameters    :
*                  
*  Returns       : Unique Job ID.
*/
static int32_t jobIdGenerateNew(void) 
{
    static int32_t i = 1;

    i++; 
    if (i <= 0)
    {
        i = 1; /* takes years to wrap-around */
    }
    return i;
}

/*
*  Function Name : wtGetFreeThread
*  Description   : This function searches for the free thread and gives the
*                  address of that Worker Thread.
*  Parameters    :
*                  
*  Returns       : Address of the free thread.
*/
static WORKER_THREAD* wtGetFreeThread(void)
{
    int32_t i = 0;
    WORKER_THREAD *wtSelected = NULL;

    DBG((CVR_MJR, MOD_TRD, "Enter"));
    
    for (i = 0; i < WORKER_THREAD_COUNT; i++) 
    {
        if (workerThread[i].state == STATE_FREE)
        {
            wtSelected = &workerThread[i];
            workerThread[i].state = STATE_BUSY; /* Busy untill job done */
            break;
        }
    }

    DBG((CVR_MJR, MOD_TRD, "Exit"));
    return wtSelected;
}

/*
*  Function Name : wtAssignNextJob
*  Description   : This function assignes job to the free thread by invoking
*                  the Worker Thread.
*  Parameters    :
*                  @wt_free (input) - Gives the address of the free thread.
*  Returns       : Returns the status - Success / Failure of job assignment.
*/
static BOOLEAN wtAssignNextJob(WORKER_THREAD* wt_free) 
{
    JOB *nextJob = NULL;
    BOOLEAN assigned = FALSE;
    JOB invokeJob;
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_MJR, MOD_TRD, "Enter"));
    
    nextJob  = &invokeJob;
    status = OSQPostPayload(wt_free->event_queue, WT_JOB_INVOKE, nextJob, sizeof(JOB));
    
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_TRD, "ERROR : Message Queue posting FAILED status = %d",
                            status));
    }
    else
    {
        assigned = TRUE;
    } 

    DBG((CVR_MJR, MOD_TRD, "Exit : Assigned = %d", assigned));
    return assigned; /* This status is not required */

}

/*
*  Function Name : workerThreadMain
*  Description   : This function is Re-entrant which sets CPU affinity, gets the  
*                  message from the Queue and performs task (invoke / kill)
*                  according to the message received.
*  Parameters    :
*                  @params (input) - Gives information about job type, priority,
*                                    function pointer associated, parameters and
*                                    parameter size.
*  Returns       :
*
*  NOTE          : This Function is re-entrant. Do not use static variables
*/
void workerThreadMain(void *params)
{
    int32_t wtIndex = 0;
    int32_t threadStatus = 0;    
    ULONG action = 0;
    OS_PAYLOAD payload = {{0}}; /* Generally 0x40 bytes */
    USHORT payloadSize = 0;
    ULONG event = 0;
    OS_STATUS osstatus = 0;
    JOB *job = NULL;
    
    wtIndex = *((int32_t*)params);
    
    DBG((CVR_MJR, MOD_TRD, "Enter : thread-index = %d Running WT THREAD AFFINITY MASK = %d",
                                    wtIndex, WORKER_THREAD_AFFINITY_MASK));

    OSThreadSetAffinity(WORKER_THREAD_AFFINITY_MASK);

    while (1) /* until killed */
    {
         /* Wait for INVOKE event */
        osstatus = OSQPendPayload(workerThread[wtIndex].event_queue,
                                  &event, &payload, &payloadSize, 0);
        DBG((CVR_MJR, MOD_TRD, "received message (event:%d) - thread[%d]: state[%d] (0= FREE, 1= BUSY)\n",
                                        event, wtIndex, workerThread[wtIndex].state));
        action = event;

        while (1)
        {
            if (action == WT_JOB_INVOKE)
            {
                JOB_DESCRIPTION *jd = NULL;

                WorkerThread_JobsLock();
                DBG((CVR_FRQ, MOD_TRD, "Looking for Pending Jobs"));
                job = jobGetNext();
                
                if (job == NULL) 
                {
                    DBG((CVR_MJR, MOD_TRD, "No More Jobs"));
                    WorkerThread_JobsUnlock();
                    break;  /* This thread will be blocked for new jobs */ 
                }
                else
                {
                    DBG((CVR_FRQ, MOD_TRD, "Hurray processing next job: %d", job->id));
                    WorkerThread_JobsUnlock();
                }

                jd = &(job->jd);
                DBG((CVR_MJR, MOD_TRD, " Thread Id = %d Job priority = %d Start-Time %d", 
                                                wtIndex, jd->priority,OSTimeGet()));
                jd->function(jd->params, jd->paramsSize, job->id);

                WorkerThread_JobFree(jd->params);
                WorkerThread_JobFree(job);
                job = NULL; /* just to be safe */

                continue; 
            }

            if (action == WT_KILL_THREAD)
            {
                goto kill_me; 
            }
        }
        WorkerThread_JobsLock();
        workerThread[wtIndex].state = STATE_FREE;
        WorkerThread_JobsUnlock();
    }
    kill_me:
    
    WorkerThread_JobsLock();    
    /* Never called, unless terminated by event WT_KILL */
    OSThreadExit(workerThread[wtIndex].id, (void*)&threadStatus);
    /* So that this thread will never be scheduled */
    workerThread[wtIndex].state = STATE_KILLED;
    WorkerThread_JobsUnlock();

    DBG((CVR_MJR, MOD_TRD, "Exit : This thread is being killed: id: %d[0x%x]",
                                    wtIndex, wtIndex));
    return; /* Control never comes here */
}    

/*
*  Function Name : invokeAllSleepingThreads
*  Description   : This function finds the free Worker Thread and invokes that 
*                  thread from sleep.
*  Parameters    :
*  Returns       :
*/
static void invokeAllSleepingThreads(void) 
{
    WORKER_THREAD* freeThread = NULL;
    BOOLEAN freeWorkerThreadAvaillable = TRUE; 

    DBG((CVR_FRQ, MOD_TRD, "Enter"));

    while (freeWorkerThreadAvaillable) /*  All threads should be as busy as possible */
    {
        freeThread = wtGetFreeThread();
        if (freeThread != NULL) /* Look for any free thread that can take up a job */
        {
            freeWorkerThreadAvaillable = wtAssignNextJob(freeThread);
            if (freeWorkerThreadAvaillable == TRUE) 
            {
                DBG((CVR_MJR, MOD_TRD, "Next job picked"));
            }
        }
        else
        {
            freeWorkerThreadAvaillable = FALSE; /* No more jobs possible, exit now */
        }
    }
    DBG((CVR_FRQ, MOD_TRD, "Exit"));
}

 /*
 *  Function Name : WorkerThread_JobEnqueue
 *  Description   : This function creates a new Job to be run asynchronously 
 *                  using a thread returns a unique job_id
 *  Parameters    :
 *                  @jd(Input)   - Gives job description which includes
 *                                 priority(the higher, the better), function associated, 
 *                                 parameters for function and parameter size
 *  Returns       : Returns a unique job_id
 */
uint32_t WorkerThread_JobEnqueue(JOB_DESCRIPTION *jd) 
{
    JOB *job = NULL;
    JOB *item = NULL;

    DBG((CVR_FRQ, MOD_TRD, "Enter"));

	if(jd == NULL)
	{
		DBG((CVR_ERR, MOD_TRD, "ERROR : input is NULL"));
        return ERR_DAVINCI_FAILED;
	}

    item = (JOB *)WorkerThread_JobMalloc(sizeof(JOB));
    if(item == NULL)
    {
        DBG((CVR_ERR, MOD_TRD, "ERROR : Memory Allocation FAILED"));
        return ERR_DAVINCI_FAILED;
    }
    item->jd = *jd; /* so applicatoin can release the memory */
    item->jd.params = WorkerThread_JobMalloc(jd->paramsSize);
    if (item->jd.params == NULL)
    {
		WorkerThread_JobFree(item);
        DBG((CVR_ERR, MOD_TRD, "ERROR : Memory Allocation FAILED"));
        return ERR_DAVINCI_FAILED;
    }
    memcpy(item->jd.params, jd->params, jd->paramsSize); 
    item->id = jobIdGenerateNew();
    item->next = NULL; /* we're gonna insert at the end of the queue */
    
    WorkerThread_JobsLock();
    if (queue == NULL) /* first item */
    {
        queue = item;
        goto run_a_job_and_exit;
    }
    job = queue;
    if (item->jd.priority > queue->jd.priority)
    {
        item->next = queue;
        queue = item;
        goto run_a_job_and_exit;
    }
    while(job->next != NULL && (job->next->jd.priority >= item->jd.priority))
    {
        job = job->next;
    }
    if(job->next != NULL )
    {
        item->next = job->next;
    }
    job->next = item;

    run_a_job_and_exit:
    invokeAllSleepingThreads();
    WorkerThread_JobsUnlock();
    DBG((CVR_MJR, MOD_TRD, "Exit : New job added to queue - job id: %d", item->id));
    return item->id;
}

/*
*  Function Name : jobGetNext
*  Description   : This function delist from job queue and return the next job
*  Parameters    :
*  Returns       : Returns the information about the Job node.
*/
JOB* jobGetNext(void)
{
    JOB *jobToReturn = NULL;

    DBG((CVR_FRQ, MOD_TRD, "Enter"));
    
    if (queue == NULL)
    {
        return NULL; /* No jobs */
    }
    jobToReturn = queue;
    queue = queue->next;

    DBG((CVR_FRQ, MOD_TRD, "Exit"));    
    return jobToReturn;
}

 /*
 *  Function Name : WorkerThread_JobCancel
 *  Description   : This function cancels the job in the queue 
 *  Parameters   :
 *                  @job_id(Input) - Unique job id
 *  Returns       : Returns the status - Passed / Failed
 */
int32_t WorkerThread_JobCancel(uint32_t job_id)
{
    JOB *job = NULL;
    JOB *cancelled = NULL;

    DBG((CVR_FRQ, MOD_TRD, "Enter"));
    
    WorkerThread_JobsLock();

    if (queue == NULL)
        goto exit_error; /* ERROR - no jobs to cancel */

    if (queue->id == job_id) /* First item to delete */
    {
        cancelled = queue;
        queue = queue->next;
        goto exit_ok;
    }   

    job = queue;
    /* job is highest priority - inserting as next job to run */
    while (job->next != NULL)
    {

        if (job->next->id == job_id)
        {
            cancelled = job->next;
            job->next = cancelled->next;
            break;
        }
        else
        {
            job = job->next;
        }
    }

    if (cancelled == NULL) /* This is redundant check is for readability */
        goto exit_error;
    else
        goto exit_ok;
    
    exit_ok:
    WorkerThread_JobsUnlock();
    DBG((CVR_MJR, MOD_TRD, "Exit : JOB cancelled - job#%d\n", job_id));
    WorkerThread_JobFree(cancelled->jd.params);
    WorkerThread_JobFree(cancelled);
    return 0;
        
    exit_error:
    WorkerThread_JobsUnlock();
    DBG((CVR_MJR, MOD_TRD, "Exit : JOB couldn't be cancelled - job#%d\n", job_id));
    return 1; /* Couldn't be cancelled */
}
