/*******************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * - Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 * - Neither name of Intel Corporation nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 ******************************************************************************/

/*!
 * \file
 */
#include "system_common.h"
#include "systemconfig.h"
#include "hsa_threadpool_util.h"
#include "hsa_freelist_util.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

#include "type.h"
#include "hsa_int.h"

#include "sqlite3.h"
#include "diag_log.h"
#include "hsa_diag_util.h"
#include "hsa_mem_util.h"

/**************************Global Variables **********************************/
SYSTEMUTIL_CTX_Context gThreadPoolContext = NULL;
ThreadPool gThreadPoolDataInfo = {0};

/**************************internal Variables ********************************/
static uint32_t f_ThreadPriority = 5U;
static int32_t  f_thread_status  = 0;

/**************************internal functions ********************************/
static int32_t ThreadPoolPrintMsg(char *msg);
static int32_t ThreadPoolPrintError(char *msg);

/*!
 * \brief Returns the difference in milliseconds between two timeval structures.
 *
 * \internal
 *
 * \return The difference in milliseconds, time1-time2.
 */
static long DiffMillis(
    /*! . */
    struct timeval *time1,
    /*! . */
    struct timeval *time2)
{
    double temp = 0;

    temp = (double)(time1->tv_sec - time2->tv_sec);
    /* convert to milliseconds */
    temp *= 1000;

    /* convert microseconds to milliseconds and add to temp */
    /* implicit flooring of unsigned long data type */
    temp += (double)((time1->tv_usec - time2->tv_usec) / 1000);

    return (long)temp;
}

#ifdef STATS
/*!
 * \brief Initializes the statistics structure.
 *
 * \internal
 */
static void StatsInit(
    /*! Must be valid non null stats structure. */
    ThreadPoolStats *stats)
{
    stats->totalIdleTime = 0;
    stats->totalJobsHQ = 0;
    stats->totalJobsLQ = 0;
    stats->totalJobsMQ = 0;
    stats->totalTimeHQ = 0;
    stats->totalTimeMQ = 0;
    stats->totalTimeLQ = 0;
    stats->totalWorkTime = 0;
    stats->totalIdleTime = 0;
    stats->avgWaitHQ = 0;
    stats->avgWaitMQ = 0;
    stats->avgWaitLQ = 0;
    stats->workerThreads = 0;
    stats->idleThreads = 0;
    stats->persistentThreads = 0;
    stats->maxThreads = 0;
    stats->totalThreads = 0;
}

/*!
 * \brief
 *
 * \internal
 */
static void StatsAccountLQ(
    /*! . */
    ThreadPool *tp,
    /*! . */
    long diffTime)
{
    tp->stats.totalJobsLQ++;
    tp->stats.totalTimeLQ += (double)diffTime;
}

/*!
 * \brief
 *
 * \internal
 */
static void StatsAccountMQ(
    /*! . */
    ThreadPool *tp,
    /*! . */
    long diffTime)
{
    tp->stats.totalJobsMQ++;
    tp->stats.totalTimeMQ += (double)diffTime;
}

/*!
 * \brief
 *
 * \internal
 */
static void StatsAccountHQ(
    /*! . */
    ThreadPool *tp,
    /*! . */
    long diffTime)
{
    tp->stats.totalJobsHQ++;
    tp->stats.totalTimeHQ += (double)diffTime;
}

/*!
 * \brief Calculates the time the job has been waiting at the specified
 * priority.
 *
 * Adds to the totalTime and totalJobs kept in the thread pool statistics
 * structure.
 *
 * \internal
 */
static void CalcWaitTime(
    /*! . */
    ThreadPool *tp,
    /*! . */
    ThreadPriority p,
    /*! . */
    ThreadPoolJob *job)
{
    struct timeval now;
    long diff;

    assert( tp != NULL );
    assert( job != NULL );

    gettimeofday( &now, NULL );
    diff = DiffMillis( &now, &job->requestTime );
    switch ( p ) {
    case LOW_PRIORITY:
        StatsAccountLQ( tp, diff );
        break;
    case MED_PRIORITY:
        StatsAccountMQ( tp, diff );
        break;
    case HIGH_PRIORITY:
        StatsAccountHQ( tp, diff );
        break;
    default:
        assert( 0 );
    }
}

/*!
 * \brief
 *
 * \internal
 */
static time_t StatsTime(
    /*! . */
    time_t *t)
{
    struct timeval tv;

    gettimeofday( &tv, NULL );
    if (t)
        *t = tv.tv_sec;

    return tv.tv_sec;
}
#else /* STATS */
static void StatsInit( ThreadPoolStats *stats ) {}
static void StatsAccountLQ(ThreadPool *tp, long diffTime) {}
static void StatsAccountMQ(ThreadPool *tp, long diffTime) {}
static void StatsAccountHQ(ThreadPool *tp, long diffTime) {}
static void CalcWaitTime( ThreadPool *tp, ThreadPriority p, ThreadPoolJob *job ) {}
static time_t StatsTime( time_t *t ) { return 0; }
#endif /* STATS */

/*!
 * \brief Compares thread pool jobs.
 *
 * \internal
 */
static int CmpThreadPoolJob(
    void *jobA,
                  void *jobB )
{
    ThreadPoolJob *a = ( ThreadPoolJob * ) jobA;
    ThreadPoolJob *b = ( ThreadPoolJob * ) jobB;

    return a->jobId == b->jobId;
}

/*!
 * \brief Deallocates a dynamically allocated ThreadPoolJob.
 *
 * \internal
 */
static void FreeThreadPoolJob(
    /*! . */
    ThreadPool *tp,
    /*! Must be allocated with CreateThreadPoolJob. */
                   ThreadPoolJob * tpj )
{
    HSA_FreeListFree( &tp->jobFreeList, tpj );
}

/*!
 * \brief Sets the scheduling policy of the current process.
 *
 * \internal
 *
 * \return
 *     \li \c 0 on success.
 *      \li \c result of GetLastError() on failure.
 *
 */
static int SetPolicyType(
    /*! . */
    PolicyType in)
{
    int retVal = 0;
#if 1
    return 0;        /* FUSION: We don't allow client threads to play with scheduling parameters */
#else
    #ifdef __CYGWIN__
     /* TODO not currently working... */
    retVal = 0;
#elif defined(__OSX__) || defined(__APPLE__) || defined(__NetBSD__)
    setpriority(PRIO_PROCESS, 0, 0);
    retVal = 0;
#elif defined(WIN32_OLD)
    retVal = sched_setscheduler(0, in);
#elif defined(_POSIX_PRIORITY_SCHEDULING) && _POSIX_PRIORITY_SCHEDULING > 0
     struct sched_param current;
    int sched_result;

    memset(&current, 0, sizeof(current));
     sched_getparam( 0, &current );
    current.sched_priority = sched_get_priority_min(DEFAULT_POLICY);
    sched_result = sched_setscheduler(0, in, &current);
    retVal = (sched_result != -1 || errno == EPERM) ? 0 : errno;
#else
    retVal = 0;
#endif
#endif
    return retVal;
}

/*!
 * \brief Sets the priority of the currently running thread.
 *
 * \internal
 *
 * \return
 *    \li \c 0 on success.
 *      \li \c EINVAL invalid priority or the result of GerLastError.
 */
static int SetPriority(
    /*! . */
    ThreadPriority priority)
{
    int retVal = 0;
#if 1
    return 0;        /* FUSION: We don't allow client threads to play with scheduling parameters */
#else
    int currentPolicy;
    int minPriority = 0;
    int maxPriority = 0;
    int actPriority = 0;
    int midPriority = 0;
    struct sched_param newPriority;
    int sched_result;

    pthread_getschedparam(ithread_self(), &currentPolicy, &newPriority);
    minPriority = sched_get_priority_min( currentPolicy );
    maxPriority = sched_get_priority_max( currentPolicy );
    midPriority = ( maxPriority - minPriority ) / 2;
    switch ( priority ) {
        case LOW_PRIORITY:
            actPriority = minPriority;
            break;
        case MED_PRIORITY:
            actPriority = midPriority;
            break;
        case HIGH_PRIORITY:
            actPriority = maxPriority;
            break;
        default:
        retVal = EINVAL;
        goto exit_function;
    };

    newPriority.sched_priority = actPriority;

    sched_result = pthread_setschedparam(ithread_self(), currentPolicy, &newPriority);
    retVal = (sched_result == 0 || errno == EPERM) ? 0 : sched_result;

    retVal = 0;
exit_function:
#endif
    return retVal;
}

/*!
 * \brief Determines whether any jobs need to be bumped to a higher priority Q
 * and bumps them.
 *
 * tp->mutex must be locked.
 *
 * \internal
 *
 * \return
 */
static void BumpPriority(ThreadPool *tp)
{
    int done = 0;
    struct timeval now;
    long diffTime = 0;
    ThreadPoolJob *tempJob = NULL;

    gettimeofday(&now, NULL );
    while( !done )
 {
        if( tp->medJobQ.size ) {
            tempJob = ( ThreadPoolJob * ) tp->medJobQ.head.next->item;
            diffTime = DiffMillis( &now, &tempJob->requestTime );
            if( diffTime >= ( tp->attr.starvationTime ) ) {
                //If job has waited longer than the starvation time
                //bump priority (add to higher priority Q)
                StatsAccountMQ( tp, diffTime );
                HSA_ListDelNode( &tp->medJobQ, tp->medJobQ.head.next, 0 );
                HSA_ListAddTail( &tp->highJobQ, tempJob );
                continue;
            }
        }
        if( tp->lowJobQ.size ) {
            tempJob = ( ThreadPoolJob * ) tp->lowJobQ.head.next->item;
            diffTime = DiffMillis( &now, &tempJob->requestTime );
            if( diffTime >= ( tp->attr.maxIdleTime ) ) {
                //If job has waited longer than the starvation time
                //bump priority (add to higher priority Q)
                StatsAccountLQ( tp, diffTime );
                HSA_ListDelNode( &tp->lowJobQ, tp->lowJobQ.head.next, 0 );
                HSA_ListAddTail( &tp->medJobQ, tempJob );
                continue;
            }
        }
        done = 1;
    }
}

/*!
 * \brief Sets the fields of the passed in timespec to be relMillis
 * milliseconds in the future.
 *
 * \internal
 */
static void SetRelTimeout(
    /*! . */
    struct timespec *time_spec,
    /*! milliseconds in the future. */
    int relMillis)
{
    struct timeval now;
    int sec = relMillis / 1000;
    int milliSeconds = relMillis % 1000;

    gettimeofday( &now, NULL );
    time_spec->tv_sec = now.tv_sec + sec;
    time_spec->tv_nsec = ( (now.tv_usec/1000) + milliSeconds ) * 1000000;

}

/*!
 * \brief Sets seed for random number generator. Each thread sets the seed
 * random number generator.
 *
 * \internal
 */
static void SetSeed(void)
{
    struct timeval t;

    gettimeofday(&t, NULL);
    /* NDS: CQ223450: start */

#if defined(WIN32_OLD)
     srand( ( unsigned int )t.tv_usec + /*(unsigned int)osport_pthread_self()*/ );
#elif defined(__FreeBSD__) || defined(__OSX__) || defined(__APPLE__) || defined(STBS)
     srand( ( unsigned int )t.tv_usec /*+ (unsigned int)osport_pthread_self()*/ );
#elif defined(__linux__) || defined(__sun)  || defined(__CYGWIN__) || defined(__GLIBC__)
     srand( ( unsigned int )t.tv_usec /*+ (uint32_t)osport_pthread_self()*/ );
/* NDS: CQ223450: end */
#else
    {
        volatile union {
            volatile pthread_t tid;
            volatile unsigned i;
        } idu;

        idu.tid = SYSTEMUTIL_THR_Self();
        srand( ( unsigned int )t.millitm + idu.i );
    }
#endif
}

/*!
 * \brief Implements a thread pool worker. Worker waits for a job to become
 * available. Worker picks up persistent jobs first, high priority,
 * med priority, then low priority.
 *
 * If worker remains idle for more than specified max, the worker is released.
 *
 * arg -> is cast to (ThreadPool *).
 * \internal
 */
static void *WorkerThread(void *arg)
{
    time_t start = 0;
    ThreadPoolJob *job = NULL;
    ListNode *head = NULL;
    struct timespec timeout;
    int retCode = 0;
    int persistent = -1;
    ThreadPool *tp = ( ThreadPool * ) arg;

    #if defined(WIN32_OLD) && defined(PTW32_STATIC_LIB)
    pthread_win32_thread_attach_np();
    #endif

    //Increment total thread count
    SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
    tp->totalThreads++;
    tp->pendingWorkerThreadStart = 0;
    SYSTEMUTIL_THR_CondBroadcast( (SYSTEMUTIL_THR_Cond_t *)&tp->start_and_shutdown );
    SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

    SetSeed(  );
    StatsTime( &start );

    while(1)
    {
        SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        if( job )
        {
            tp->busyThreads--;
            FreeThreadPoolJob( tp, job );
            job = NULL;
        }

        retCode = 0;
        tp->stats.idleThreads++;
        tp->stats.totalWorkTime += (double) (StatsTime( NULL ) - start ); // work time
        StatsTime( &start ); // idle time
        if( persistent == 0 )
        {
            tp->stats.workerThreads--;
        }
        else if( persistent == 1 )
        {
            /* Persistent thread becomes a regular thread */
            tp->persistentThreads--;
        }

        /* Check for a job or shutdown */
        while( tp->lowJobQ.size  == 0 &&
        tp->medJobQ.size  == 0 &&
        tp->highJobQ.size == 0 &&
        !tp->persistentJob     && !tp->shutdown )
        {
         /* If wait timed out and we currently have more than the
            * min threads, or if we have more than the max threads
            * (only possible if the attributes have been reset)
            * let this thread die. */


         /* NDS: CQ223450: start */
         /* that won't happen anymore, as all the threads will be allocated at the
              * early beginning, no thread on the fly */
            if( ( retCode == ETIMEDOUT &&
            tp->totalThreads > tp->attr.minThreads ) ||
            ( tp->attr.maxThreads != -1 &&
            tp->totalThreads > tp->attr.maxThreads ) )
            {
                tp->stats.idleThreads--;
                goto Exit;
            }
        /* NDS: CQ223450: end */


            SetRelTimeout( &timeout, tp->attr.maxIdleTime );
            //wait for a job up to the specified max time
            retCode = ((SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondTimedWait( (SYSTEMUTIL_THR_Cond_t *)&tp->condition,
                                    (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex, &timeout))?0:-1);


        }
        tp->stats.idleThreads--;
        /* idle time */
        tp->stats.totalIdleTime += (double)(StatsTime(NULL) - start);
        /* work time */
        StatsTime(&start);
        /* bump priority of starved jobs */
        BumpPriority( tp );
        /* if shutdown then stop */
        if( tp->shutdown )
        {
            goto Exit;
        }
        else
        {
            /* Pick up persistent job if available */
            if( tp->persistentJob )
            {
                job = tp->persistentJob;
                tp->persistentJob = NULL;
                tp->persistentThreads++;
                persistent = 1;
                SYSTEMUTIL_THR_CondBroadcast( (SYSTEMUTIL_THR_Cond_t *)&tp->start_and_shutdown );
            }
            else
            {
                tp->stats.workerThreads++;
                persistent = 0;
                /* Pick the highest priority job */
                if( tp->highJobQ.size > 0 )
                {
                    head = HSA_ListHead( &tp->highJobQ );
                    job = ( ThreadPoolJob * ) head->item;
                    CalcWaitTime( tp, HIGH_PRIORITY, job );
                    HSA_ListDelNode( &tp->highJobQ, head, 0 );
                }
                else if( tp->medJobQ.size > 0 )
                {
                    head = HSA_ListHead( &tp->medJobQ );
                    job = ( ThreadPoolJob * ) head->item;
                    CalcWaitTime( tp, MED_PRIORITY, job );
                    HSA_ListDelNode( &tp->medJobQ, head, 0 );
                }
                else if( tp->lowJobQ.size > 0 )
                {
                    head = HSA_ListHead( &tp->lowJobQ );
                    job = ( ThreadPoolJob * ) head->item;
                    CalcWaitTime( tp, LOW_PRIORITY, job );
                    HSA_ListDelNode( &tp->lowJobQ, head, 0 );
                }
                else
                {
                    /* Should never get here */
                    tp->stats.workerThreads--;
                    goto Exit;
                }
            }
        }

        tp->busyThreads++;
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        /* In the future can log info */
        if( SetPriority( job->priority ) != 0 )
        {
        }
        else
        {
        }

        /* run the job */
        job->func( job->arg );
        /* return to Normal */
        SetPriority(DEFAULT_PRIORITY);
    }

Exit:
    tp->totalThreads--;
    SYSTEMUTIL_THR_CondBroadcast((SYSTEMUTIL_THR_Cond_t *)&tp->start_and_shutdown);
    SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
    HSA_CleanupThread();
    return NULL;
}

/*!
 * \brief Creates a Thread Pool Job. (Dynamically allocated)
 *
 * \internal
 * job - job is copied
 * id -  id of job
 * \return ThreadPoolJob *on success, NULL on failure.
 */
static ThreadPoolJob *CreateThreadPoolJob( ThreadPoolJob *job,
            int id, ThreadPool *tp)
{
    ThreadPoolJob *newJob = NULL;

    newJob = (ThreadPoolJob *)HSA_FreeListAlloc( &tp->jobFreeList );
    if( newJob )
    {
        *newJob = *job;
        newJob->jobId = id;
        gettimeofday( &newJob->requestTime, NULL );
    }

    return newJob;
}

/*!
 * \brief Creates a worker thread, if the thread pool does not already have
 * max threads.
 *
 * \remark The ThreadPool object mutex must be locked prior to calling this
 * function.
 *
 * \internal
 *
 * \return
 *    \li \c 0 on success, < 0 on failure.
 *    \li \c EMAXTHREADS if already max threads reached.
 *    \li \c EAGAIN if system can not create thread.
 */
static int CreateWorker(
    /*! A pointer to the ThreadPool object. */
    ThreadPool *tp)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    int rc = -1;
    /* NDS: CQ223450: start */
    int i = tp->totalThreads;

    HSA_DECLARE_FUNCTION(("CreateWorker"));
    /* NDS: CQ223450: end */

    /* if a new worker is the process of starting, wait until it fully starts */
    while (tp->pendingWorkerThreadStart)
    {
        SYSTEMUTIL_THR_CondWait((SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown, (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex);
    }

    if( ( tp->attr.maxThreads != INFINITE_THREADS )
        && (( tp->totalThreads + 1 ) > tp->attr.maxThreads) )
    {
        return EMAXTHREADS;
    }

   HSA_DBG_LOW(("maxThreads = %d",tp->attr.maxThreads ));

    /* NDS: CQ947254: start */
#ifdef NDS_CODE_ORIGIN
    ithread_attr_init(&attr);
    ithread_attr_setstacksize(&attr, tp->attr.stackSize);
    rc = ithread_create(&temp, &attr, WorkerThread, tp);
    ithread_attr_destroy(&attr);

#else
    status = SYSTEMUTIL_THR_InitThreadParam( (SYSTEMUTIL_THR_Thread_t *)&tp->thread[i]);
    status |= SYSTEMUTIL_THR_SetDetachState( (SYSTEMUTIL_THR_Thread_t *)&tp->thread[i], SYSTEMUTIL_THR_STATE_JOINABLE);
    status |= THREAD_P0OL_ThreadCreate( &tp->thread[i], tp->attr.stackSize, tp->attr.threadName, WorkerThread, tp );
#endif
    /* NDS: CQ947254: end */

    if(SYSTEM_STATUS_IS_OK(status))
    {
        rc = 0;
        tp->pendingWorkerThreadStart = 1;
        /* wait until the new worker thread starts */
        while( tp->pendingWorkerThreadStart )
        {
            SYSTEMUTIL_THR_CondWait((SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown, (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex);
        }
    }

    if( tp->stats.maxThreads < tp->totalThreads )
    {
        tp->stats.maxThreads = tp->totalThreads;
    }

    HSA_EXIT(rc);
    return rc;
}

/*!
 * \brief Determines whether or not a thread should be added based on the
 * jobsPerThread ratio. Adds a thread if appropriate.
 *
 * \remark The ThreadPool object mutex must be locked prior to calling this
 * function.
 *
 * \internal
 */
static void AddWorker(
    /*! A pointer to the ThreadPool object. */
    ThreadPool *tp)
{
    long jobs = 0;
    int threads = 0;

    jobs = tp->highJobQ.size + tp->lowJobQ.size + tp->medJobQ.size;

    /* NDS: CQ223450: start */
    threads = tp->totalThreads - tp->persistentThreads;
    //printf("jobs = %d\t jobsPerThread = %d\t for tp %s\n", (int)jobs, (int)(jobs/threads), tp->name);
    /* NDS: CQ223450: end */

    while (threads == 0 ||
           (jobs / threads) >= tp->attr.jobsPerThread
            /* NDS: CQ223450: start: removed the last condition so that threading peaks disappear */
            /*|| (tp->totalThreads == tp->busyThreads)*/ )
   {
            /* NDS: CQ223450: end */

        if (CreateWorker(tp) != 0)
        {
                return;
        }
        threads++;
    }
}

/******************************************************************************
 *  Function Name : HSA_InitializeThreadPool
 *****************************************************************************/
/*!
 *  \brief          This function provides an interface for initialization
 *                  threadpool related things.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Thread pool will be ready.
 *
 *****************************************************************************/
int HSA_InitializeThreadPool(void)
{
    int  rc = -1;

    HSA_DECLARE_FUNCTION("InitializeThreadPool");
    HSA_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&gThreadPoolContext,
            (SYSTEMUTIL_CTX_AllocMemFunc)HSA_MEM_UTIL_Malloc,
            (SYSTEMUTIL_CTX_FreeMemFunc)HSA_MEM_UTIL_Free,
            (SYSTEMUTIL_CTX_PrintMsgFunc)ThreadPoolPrintMsg,
            (SYSTEMUTIL_CTX_PrintErrFunc)ThreadPoolPrintError)) )
    {
        HSA_WARN(("Failed in SYSTEMUTIL_CTX_ContextCreate"));
    }
    else
    {
        HSA_DBG_LOW(("Created SYSTEMUTIL context"));
        rc = 0;
    }

    if( HSA_API_Init(&gThreadPoolDataInfo, NULL, "gSendThreadPool") != THREAD_POOL_SUCCESS )
    {
        rc = -1;
        HSA_WARN(("Failed in ThreadPoolInit"));
    }

    if(rc == -1)
    {
        (void) SYSTEMUTIL_CTX_ContextDestroy(gThreadPoolContext);
    }

    HSA_EXIT(rc);
    return rc;
}

/******************************************************************************
 *  Function Name : HSA_RetrieveConfigParams
 *****************************************************************************/
/*!
 *  \brief          This function provides an interface to retrive the
 *                  thread pool realted parameter from cfg file.
 *
 *  \param[IN]      SYSTEMCONFIG_HANDLE (cfg file handle)
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
SYSTEM_STATUS HSA_RetrieveConfigParams(const SYSTEMCONFIG_HANDLE * cfg_file_handle)
{
    SYSTEM_STATUS l_ret         = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS return_status = SYSTEMCONFIG_STATUS_NOT_OK;
    uint32_t jobsperthread = 0U,
             noofthreads = 0U;
    uint8_t  string_name[ 32 ]="";
    uint32_t string_len = 0U;
    uint32_t l_stacksize = 0U;
    ThreadPool * tp;

    HSA_DECLARE_FUNCTION("ThreadPoolRetrieveConfigParams");
    HSA_ENTRY();

    tp = &gThreadPoolDataInfo;

    (void)memset(tp,0, sizeof(ThreadPool));

    (void)HSA_AttrInit(&tp->attr);

    string_len = sizeof(string_name);

    if( !SYSTEM_STATUS_IS_OK(l_ret = SYSTEMCONFIG_GetIntegerValue(*cfg_file_handle,
                                            "SYSTEMUTIL_THREAD",
                                            "THREAD_STACKSIZE",
                                            &l_stacksize)) )
    {
        HSA_ERROR(("Failed to get thread stack size flags"));
    }
    else if( !SYSTEM_STATUS_IS_OK(l_ret = SYSTEMCONFIG_GetIntegerValue(*cfg_file_handle,
                                            "SYSTEMUTIL_THREAD",
                                            "THREAD_PRIO",
                                            &f_ThreadPriority)) )
    {
        HSA_ERROR(("Failed to get thread priority flags"));
    }
    else if( !SYSTEM_STATUS_IS_OK(l_ret = SYSTEMCONFIG_GetStringValue( *cfg_file_handle,
                                            "SYSTEMUTIL_THREAD",
                                            "THREAD_NAME",
                                            &string_len,
                                            string_name)) )
    {
        HSA_ERROR(("Failed to get thread name"));
    }
    else if( !SYSTEM_STATUS_IS_OK(l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle,
                                            "SYSTEMUTIL_THREAD",
                                            "JOBS_PER_THREAD",
                                            &jobsperthread)))
    {
        HSA_ERROR(("Failed to get jobs_per_threads value"));
    }
    else if( !SYSTEM_STATUS_IS_OK(l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle,
                                             "SYSTEMUTIL_THREAD",
                                             "SENDPOOL_THREAD_NUMBER",
                                             &noofthreads)) )
    {
        HSA_ERROR(("Failed to get the number of threads"));
    }
    else
    {
        (void)HSA_AttrSetJobsPerThread(&tp->attr, (int) jobsperthread);

        (void)NDS_HSA_AttrSetThreadName(&tp->attr, string_name);

        (void)HSA_AttrSetMaxThreads(&tp->attr, (int) noofthreads);

        (void)HSA_AttrSetStackSize(&tp->attr, (size_t)l_stacksize);

        HSA_DBG_LOW(("for tp %s, jobsperthread = %d maxthread = %d",
                                               tp->name,
                                               tp->attr.jobsPerThread,
                                               tp->attr.maxThreads));
        return_status = SYSTEMCONFIG_STATUS_OK;
    }

    HSA_EXIT(return_status);

    return return_status;
}

int HSA_API_Init(ThreadPool *tp, ThreadPoolAttr *attr, /* NDS: CQ223450: start */ char *name /* NDS: CQ223450: end */)
{
    int retCode = 0;
    int i = 0;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if (!tp)
    {
        return EINVAL;
    }

    /* NDS: CQ223450: start */
    sprintf(tp->name, name);
    /* NDS: CQ223450: end */

    status = SYSTEMUTIL_THR_MutexInit((SYSTEMUTIL_THR_Mutex_t*)&tp->mutex, NULL, gThreadPoolContext);
    status |= SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

    status |= SYSTEMUTIL_THR_CondInit( (SYSTEMUTIL_THR_Cond_t *)&tp->condition, NULL );
    status |= SYSTEMUTIL_THR_CondInit( (SYSTEMUTIL_THR_Cond_t *)&tp->start_and_shutdown, NULL );

    if( !SYSTEM_STATUS_IS_OK(status))
    {
        return EAGAIN;
    }

    /* NDS: CQ947254: start */
#ifdef NDS_CODE_ORIGIN
    if( attr )
    {
        tp->attr = *attr;
    }
    else
    {
        HSA_AttrInit( &tp->attr );
    }

    if( SetPolicyType( tp->attr.schedPolicy ) != 0 )
    {
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
        SYSTEMUTIL_THR_MutexDestroy( (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex );
        SYSTEMUTIL_THR_CondDestroy( (SYSTEMUTIL_THR_Cond_t*)&tp->condition );
        SYSTEMUTIL_THR_CondDestroy( (SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown );

        return INVALID_POLICY;
    }
#endif
        /* NDS: CQ947254: end */

    retCode += HSA_FreeListInit(
    &tp->jobFreeList, sizeof(ThreadPoolJob), HSA_JOBFREELISTSIZE);
    StatsInit( &tp->stats );
    retCode += HSA_ListInit( &tp->highJobQ, CmpThreadPoolJob, NULL );
    retCode += HSA_ListInit( &tp->medJobQ, CmpThreadPoolJob, NULL );
    retCode += HSA_ListInit( &tp->lowJobQ, CmpThreadPoolJob, NULL );
    if (retCode)
    {
        retCode = EAGAIN;
    }
    else
    {
        tp->persistentJob = NULL;
        tp->lastJobId = 0;
        tp->shutdown = 0;
        tp->totalThreads = 0;
        tp->busyThreads = 0;
        tp->persistentThreads = 0;
        tp->pendingWorkerThreadStart = 0;

        /* NDS: CQ223450: start */
        /* allocate all the threads at the beginning */
        for( i = 0; i < tp->attr.maxThreads; ++i)
        {
            /* NDS: CQ223450: end */
            retCode = CreateWorker(tp);
            if (retCode)
            {
                break;
            }
        }
    }

    SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

    if( retCode != 0 )
    {
        //clean up if the min threads could not be created
        HSA_Shutdown( tp );
    }

        return retCode;
}

int HSA_AddPersistent(ThreadPool *tp, ThreadPoolJob *job, int *jobId)
{
        int ret = 0;
        int tempId = -1;
        ThreadPoolJob *temp = NULL;

        if (!tp || !job) {
                return EINVAL;
        }
        if (!jobId) {
                jobId = &tempId;
        }
        ( *jobId ) = INVALID_JOB_ID;

        SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        /* Create A worker if less than max threads running */
        if( tp->totalThreads < tp->attr.maxThreads ) {
            CreateWorker( tp );
        } else {
            //if there is more than one worker thread
            //available then schedule job, otherwise fail
            if( ( tp->totalThreads - tp->persistentThreads ) - 1 == 0 ) {
                ret = EMAXTHREADS;
                goto exit_function;
            }
        }

        /* NDS: CQ223450: start */
        /* (no change in the code) always force this case so that UPNP doesn't create threads on the fly */
        temp = CreateThreadPoolJob( job, tp->lastJobId, tp );
        /* NDS: CQ223450: end */

        if( temp == NULL ) {
            ret = EOUTOFMEM;
        goto exit_function;
        }
        tp->persistentJob = temp;

        /* Notify a waiting thread */
        SYSTEMUTIL_THR_CondSignal( (SYSTEMUTIL_THR_Cond_t *)&tp->condition );

        /* wait until long job has been picked up */
        while( tp->persistentJob != NULL ) {
            SYSTEMUTIL_THR_CondWait((SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown, (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex);
        }
        ( *jobId ) = tp->lastJobId++;

exit_function:
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
        return ret;
}

int HSA_Add(ThreadPool *tp, ThreadPoolJob *job, int *jobId)
{
        int rc = EOUTOFMEM;
        int tempId = -1;
        long totalJobs;
        ThreadPoolJob *temp = NULL;

        HSA_DECLARE_FUNCTION (("ThreadPoolAdd"));
    if( (!tp)  || (!job) )
        {
            return EINVAL;
        }
        SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        totalJobs = tp->highJobQ.size + tp->lowJobQ.size + tp->medJobQ.size;
        if (totalJobs >= tp->attr.maxJobsTotal)
        {
            HSA_ERROR(("total jobs = %d, too many jobs", totalJobs));
            goto Exit;
        }

        if( jobId == NULL )
            jobId = &tempId;
        *jobId = INVALID_JOB_ID;

        temp = CreateThreadPoolJob( job, tp->lastJobId, tp );
        if( !temp )
        {
             goto Exit;
        }

        if( job->priority == HIGH_PRIORITY )
        {
            if( HSA_ListAddTail( &tp->highJobQ, temp ) )
                rc = 0;
        }
        else if( job->priority == MED_PRIORITY )
        {
            if( HSA_ListAddTail( &tp->medJobQ, temp ) )
                rc = 0;
        }
        else
        {
            if( HSA_ListAddTail( &tp->lowJobQ, temp ) )
                rc = 0;
        }

        //AddWorker if appropriate
        AddWorker( tp );

        //Notify a waiting thread
        if( rc == 0 )
        {
            SYSTEMUTIL_THR_CondSignal( (SYSTEMUTIL_THR_Cond_t *)&tp->condition );
        }
        else
        {
            FreeThreadPoolJob( tp, temp );
        }

        ( *jobId ) = tp->lastJobId++;

Exit:
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
        return rc;
    }

int HSA_Remove(ThreadPool *tp, int jobId, ThreadPoolJob *out)
{
        int ret = INVALID_JOB_ID;
        ThreadPoolJob *temp = NULL;
        ListNode *tempNode = NULL;
        ThreadPoolJob dummy;

        if( tp == NULL ) {
            return EINVAL;
        }

        if( out == NULL ) {
            out = &dummy;
        }
        dummy.jobId = jobId;

        SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        tempNode = HSA_ListFind( &tp->highJobQ, NULL, &dummy );
        if( tempNode ) {
            temp = ( ThreadPoolJob * ) tempNode->item;
            *out = *temp;
            HSA_ListDelNode( &tp->highJobQ, tempNode, 0 );
            FreeThreadPoolJob( tp, temp );
        ret = 0;
        goto exit_function;
        }

        tempNode = HSA_ListFind( &tp->medJobQ, NULL, &dummy );

        if( tempNode ) {
            temp = ( ThreadPoolJob * ) tempNode->item;
            *out = *temp;
            HSA_ListDelNode( &tp->medJobQ, tempNode, 0 );
            FreeThreadPoolJob( tp, temp );
        ret = 0;
        goto exit_function;
        }

        tempNode = HSA_ListFind( &tp->lowJobQ, NULL, &dummy );

        if( tempNode ) {
            temp = ( ThreadPoolJob * ) tempNode->item;
            *out = *temp;
            HSA_ListDelNode( &tp->lowJobQ, tempNode, 0 );
            FreeThreadPoolJob( tp, temp );
        ret = 0;
        goto exit_function;
        }

        if( ( tp->persistentJob ) && ( tp->persistentJob->jobId == jobId ) ) {
            *out = *tp->persistentJob;
            FreeThreadPoolJob( tp, tp->persistentJob );
            tp->persistentJob = NULL;
        ret = 0;
        goto exit_function;
        }

exit_function:
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        return ret;
    }

int HSA_GetAttr(ThreadPool *tp, ThreadPoolAttr *out)
{
    if (!tp || !out)
            return EINVAL;

        if( !tp->shutdown ) {
            SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
        }

        *out = tp->attr;

        if( !tp->shutdown ) {
            SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
        }

        return 0;
    }

int HSA_SetAttr(ThreadPool *tp, ThreadPoolAttr *attr)
{
        int retCode = 0;
        ThreadPoolAttr temp;
        int i = 0;

        if( tp == NULL ) {
            return EINVAL;
        }

        SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        if( attr != NULL ) {
            temp = ( *attr );
        } else {
            HSA_AttrInit( &temp );
        }

        if( SetPolicyType( temp.schedPolicy ) != 0 ) {
            SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
            return INVALID_POLICY;
        }

        tp->attr = ( temp );

        if( tp->totalThreads < tp->attr.minThreads )    //add threads
        {
            for( i = tp->totalThreads; i < tp->attr.minThreads; i++ ) {
                retCode = CreateWorker( tp );
                if( retCode != 0 ) {
                    break;
                }
            }
        }
        SYSTEMUTIL_THR_CondSignal( (SYSTEMUTIL_THR_Cond_t *)&tp->condition );  //signal changes

        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

        if( retCode != 0 ) {
            //clean up if the min threads could not be created
            HSA_Shutdown( tp );
        }

        return retCode;
    }

int HSA_Shutdown(ThreadPool *tp)
{
    ListNode *head = NULL;
    ThreadPoolJob *temp = NULL;

    /* NDS: CQ223450: start */
    int i = 0, l_ret = 0;
    void *threadExitStatus;

    HSA_DECLARE_FUNCTION (("ThreadPoolShutdown"));
    /* NDS: CQ223450: end */

    if( tp == NULL ) {
        return EINVAL;
    }

    SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

    //clean up high priority jobs
    while( tp->highJobQ.size ) {
        head = HSA_ListHead( &tp->highJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( tp, temp );
        HSA_ListDelNode( &tp->highJobQ, head, 0 );
    }
    HSA_ListDestroy( &tp->highJobQ, 0 );
    /* clean up med priority jobs */
    while( tp->medJobQ.size ) {
        head = HSA_ListHead( &tp->medJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( tp, temp );
        HSA_ListDelNode( &tp->medJobQ, head, 0 );
    }
    HSA_ListDestroy( &tp->medJobQ, 0 );
    /* clean up low priority jobs */
    while( tp->lowJobQ.size ) {
        head = HSA_ListHead( &tp->lowJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( tp, temp );
        HSA_ListDelNode( &tp->lowJobQ, head, 0 );
    }
    HSA_ListDestroy( &tp->lowJobQ, 0 );
    /* clean up long term job */
    if( tp->persistentJob ) {
        temp = tp->persistentJob;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( tp, temp );
        tp->persistentJob = NULL;
    }
    /* signal shutdown */
    tp->shutdown = 1;
    SYSTEMUTIL_THR_CondBroadcast( (SYSTEMUTIL_THR_Cond_t *)&tp->condition );

    //wait for all threads to finish
    while( tp->totalThreads > 0 ) {
        SYSTEMUTIL_THR_CondWait( (SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown, (SYSTEMUTIL_THR_Mutex_t*)&tp->mutex );
    }

    /* NDS: CQ223450: start */
    for( i = 0; i < tp->attr.maxThreads; ++i)
    {
        HSA_DBG_LOW(("thread to be destroyed = %#x",&tp->thread[i] ));

        l_ret = SYSTEMUTIL_THR_Join( &tp->thread[i], (void **)&threadExitStatus);

        if( l_ret != THREAD_POOL_SUCCESS)
        {
          HSA_ERROR(("Thread cannot be joined, status = %#x", l_ret));
        }
    }
    /* NDS: CQ223450: end */

    //destroy condition
    while( !SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondDestroy((SYSTEMUTIL_THR_Cond_t*)&tp->condition ))) {}
    while( !SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondDestroy((SYSTEMUTIL_THR_Cond_t*)&tp->start_and_shutdown ))) {}

    HSA_FreeListDestroy( &tp->jobFreeList );

    SYSTEMUTIL_THR_MutexUnlock((SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );

    //destroy mutex
    while( !SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexDestroy((SYSTEMUTIL_THR_Mutex_t*)&tp->mutex ))) { }

    return 0;
}

int HSA_AttrInit(ThreadPoolAttr *attr)
{
    if (!attr)
            return EINVAL;
        attr->jobsPerThread = DEFAULT_JOBS_PER_THREAD;
        attr->maxIdleTime = DEFAULT_IDLE_TIME;
        attr->maxThreads = DEFAULT_MAX_THREADS;
        attr->minThreads = DEFAULT_MIN_THREADS;
        attr->stackSize      = DEFAULT_STACK_SIZE;
        attr->schedPolicy = DEFAULT_POLICY;
        attr->starvationTime = DEFAULT_STARVATION_TIME;
        attr->maxJobsTotal = DEFAULT_MAX_JOBS_TOTAL;

        return 0;
    }

int HSA_JobInit(ThreadPoolJob *job, start_routine func, void *arg)
{
    if (!job || !func)
            return EINVAL;
        job->func = func;
        job->arg = arg;
        job->priority = DEFAULT_PRIORITY;
        job->free_func = DEFAULT_FREE_ROUTINE;

        return 0;
    }

int HSA_JobSetPriority(ThreadPoolJob *job, ThreadPriority priority)
{
    if (!job)
            return EINVAL;
    if (priority == LOW_PRIORITY ||
        priority == MED_PRIORITY ||
            priority == HIGH_PRIORITY ) {
            job->priority = priority;
            return 0;
        } else {
            return EINVAL;
        }
    }

int HSA_JobSetFreeFunction(ThreadPoolJob *job, free_routine func)
{
    if(!job)
            return EINVAL;
        job->free_func = func;

        return 0;
    }

int HSA_AttrSetMaxThreads(ThreadPoolAttr *attr, int maxThreads)
{
    if (!attr)
            return EINVAL;
        attr->maxThreads = maxThreads;

        return 0;
    }

int HSA_AttrSetMinThreads(ThreadPoolAttr *attr, int minThreads)
{
    if (!attr)
            return EINVAL;
        attr->minThreads = minThreads;

        return 0;
    }

int HSA_AttrSetStackSize(ThreadPoolAttr *attr, size_t stackSize)
{
        if (!attr)
                return EINVAL;
        attr->stackSize = stackSize;

        return 0;
}

int HSA_AttrSetIdleTime(ThreadPoolAttr *attr, int idleTime)
{
    if (!attr)
            return EINVAL;
        attr->maxIdleTime = idleTime;

        return 0;
    }

int HSA_AttrSetJobsPerThread(ThreadPoolAttr *attr, int jobsPerThread)
{
    if (!attr)
            return EINVAL;
        attr->jobsPerThread = jobsPerThread;

        return 0;
    }

int HSA_AttrSetStarvationTime(ThreadPoolAttr *attr, int starvationTime)
{
    if (!attr)
            return EINVAL;
    attr->starvationTime = starvationTime;

        return 0;
    }

int HSA_AttrSetSchedPolicy(ThreadPoolAttr *attr, PolicyType schedPolicy)
{
    if (!attr)
            return EINVAL;
        attr->schedPolicy = schedPolicy;

        return 0;
    }

int HSA_AttrSetMaxJobsTotal(ThreadPoolAttr *attr, int maxJobsTotal)
{
    if (!attr)
            return EINVAL;
        attr->maxJobsTotal = maxJobsTotal;

        return 0;
}

/* NDS: CQ947254: start */
int NDS_HSA_AttrSetThreadName(ThreadPoolAttr *attr, char *threadName)
{
    if (!attr)
            return EINVAL;

    /* first clean the previous string, then copy new one */
    (void)memset( attr->threadName, 0, sizeof(attr->threadName) );

    (void)strncat(attr->threadName, threadName, sizeof(attr->threadName) - 1U );

    return 0;
}
/* NDS: CQ947254: end */

#ifdef STATS
void HSA_PrintStats(ThreadPoolStats *stats)
{
    assert( stats != NULL );
    if (stats == NULL) {
        return;
    }

#ifdef __FreeBSD__
        /* NDS: CQ169607: start */
    printf("ThreadPoolStats at Time: %d\n", StatsTime(NULL));
#else /* __FreeBSD__ */
    printf("ThreadPoolStats at Time: %ld\n", StatsTime(NULL));
        /* NDS: CQ169607: end */
#endif /* __FreeBSD__ */
    printf( "High Jobs pending: %d\n", stats->currentJobsHQ);
    printf( "Med Jobs Pending: %d\n", stats->currentJobsMQ);
    printf( "Low Jobs Pending: %d\n", stats->currentJobsLQ);
    printf( "Average Wait in High Priority Q in milliseconds: %f\n", stats->avgWaitHQ);
    printf( "Average Wait in Med Priority Q in milliseconds: %f\n", stats->avgWaitMQ);
    printf( "Averate Wait in Low Priority Q in milliseconds: %f\n", stats->avgWaitLQ);
    printf( "Max Threads Active: %d\n", stats->maxThreads);
    printf( "Current Worker Threads: %d\n", stats->workerThreads);
    printf( "Current Persistent Threads: %d\n", stats->persistentThreads);
    printf( "Current Idle Threads: %d\n", stats->idleThreads);
    printf( "Total Threads : %d\n", stats->totalThreads);
    printf( "Total Time spent Working in seconds: %f\n", stats->totalWorkTime);
    printf( "Total Time spent Idle in seconds : %f\n", stats->totalIdleTime);
}

int HSA_GetStats( ThreadPool *tp, ThreadPoolStats *stats )
{
    if (tp == NULL || stats == NULL) {
        return EINVAL;
    }

    //if not shutdown then acquire mutex
    if (!tp->shutdown) {
        SYSTEMUTIL_THR_MutexLock((SYSTEMUTIL_THR_Mutex_t *)&tp->mutex);
    }

    *stats = tp->stats;
    if (stats->totalJobsHQ > 0) {
        stats->avgWaitHQ = stats->totalTimeHQ / stats->totalJobsHQ;
    } else {
        stats->avgWaitHQ = 0;
    }

    if( stats->totalJobsMQ > 0 ) {
        stats->avgWaitMQ = stats->totalTimeMQ / stats->totalJobsMQ;
    } else {
        stats->avgWaitMQ = 0;
    }

    if( stats->totalJobsLQ > 0 ) {
        stats->avgWaitLQ = stats->totalTimeLQ / stats->totalJobsLQ;
    } else {
        stats->avgWaitLQ = 0;
    }

    stats->totalThreads = tp->totalThreads;
    stats->persistentThreads = tp->persistentThreads;
    stats->currentJobsHQ = (int)HSA_ListSize( &tp->highJobQ );
    stats->currentJobsLQ = (int)HSA_ListSize( &tp->lowJobQ );
    stats->currentJobsMQ = (int)HSA_ListSize( &tp->medJobQ );

    //if not shutdown then release mutex
    if( !tp->shutdown ) {
        SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)&tp->mutex );
    }

    return 0;
}

#endif /* STATS */

/******************************************************************************
 *  Function Name : THREAD_P0OL_ThreadCreate
 *****************************************************************************/
/*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      thread - vaild strut.
 *                  stacksize - stack size of thread
 *                  threadName - thread name
 *                  Fun - function pointer to start the thread operation
 *                  param - user param
 *
 *  \param[OUT]     thread - use future use.
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
SYSTEM_STATUS THREAD_P0OL_ThreadCreate(osport_thread_t* thread, uint32_t stacksize,
                                       char *threadName, start_routine Fun, void* param)
{
    static int l_j = 0;
    char threadFullName[255]="";
    SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

    HSA_DECLARE_FUNCTION("ThreadCreate");
    HSA_ENTRY();

    /* set the priority and stacksize */
    thread->prio = f_ThreadPriority ;
    thread->stacksize = stacksize;

    (void)snprintf(threadFullName, sizeof(threadFullName), "%s_%d", threadName, ++l_j);

    HSA_DBG_LOW(("thread to be created = %#x thrName = %s",
                                                thread, threadFullName ));


    l_ret = SYSTEMUTIL_THR_Create( thread, threadFullName, Fun, param,
                                            gThreadPoolContext);
    if (l_ret != SYSTEMUTIL_STATUS_OK)
    {
        HSA_WARN(("Thread cannot be created, error code = %d",
                                                            l_ret));
    }

    return l_ret;
}

/******************************************************************************
 *  Function Name : HSA_CleanupThread
 *****************************************************************************/
/*!
 *  \brief          This function provides an interface to exit the thread.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
int32_t HSA_CleanupThread(void)
{
    int ret = 0;

#if defined(WIN32_OLD) && defined(PTW32_STATIC_LIB)
    ret = !pthread_win32_thread_detach_np();
#endif

    SYSTEMUTIL_THR_Exit((void*)&f_thread_status);

    return ret;
}

/******************************************************************************
 *  Function Name : HSA_TermThreadPool
 *****************************************************************************/
/*!
 *  \brief          This function provides an interface terminating the
 *                  threadpool related things.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Thread pool will exit.
 *
 *****************************************************************************/
int32_t HSA_TermThreadPool(void)
{
    HSA_Shutdown(&gThreadPoolDataInfo);
    (void)SYSTEMUTIL_CTX_ContextDestroy(gThreadPoolContext);
    (void)SYSTEMCONFIG_Term();

    return 0;
}

/******************************************************************************
 *  Function Name : HSA_GetThreadPooldata
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      void
 *
 *
 *  \param[OUT]     None
 *
 *  \return         address of the gThreadPoolDataInfo variable.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
void *HSA_GetThreadPooldata(void)
{
	return &gThreadPoolDataInfo;
}

/******************************************************************************
 *  Function Name : ThreadPoolPrintMsg
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      msg
 *
 *  \param[OUT]     None
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
static int32_t ThreadPoolPrintMsg(char *msg)
{
    HSA_DECLARE_FUNCTION("ThreadPoolPrintMsg");
    HSA_ENTRY();

    /* Keep lint happy */
    msg = msg;

    HSA_DBG_LOW(("%s", msg));

    HSA_EXIT(0);
    return 0;
}

/******************************************************************************
 *  Function Name : ThreadPoolPrintError
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      msg
 *
 *  \param[OUT]     None
 *
 *  \return         0  - Upon success.
 *                  -1 - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
static int32_t ThreadPoolPrintError(char *msg)
{
    HSA_DECLARE_FUNCTION("ThreadPoolPrintError");
    HSA_ENTRY();

    /* Keep lint happy */
    msg = msg;

    HSA_ERROR(("%s", msg));

    HSA_EXIT(0);

    return 0;
}


