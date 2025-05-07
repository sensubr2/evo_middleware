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

#include <stdint.h>
#include <stdlib.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "system_common.h"

#include "threadpool_log.h"
#include "threadpool_api.h"
#include "threadpool_int.h"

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
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE pool_handle,
    /*! . */
    ThreadPool *tp,
    /*! Must be allocated with CreateThreadPoolJob. */
    ThreadPoolJob * tpj )
{
    THREADPOOL_INT_FreeListFree( pool_handle, &tp->jobFreeList, tpj );
}

/*!
 * \brief Sets the priority of the currently running thread.
 *
 * \internal
 *
 * \return
 *  \li \c 0 on success.
 *      \li \c EINVAL invalid priority or the result of GerLastError.
 */
static int SetPriority(
    /*! . */
    ThreadPriority priority)
{
    return 0;       /* FUSION: We don't allow client threads to play with scheduling parameters */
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
static void BumpPriority(
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE pool_handle,
    /*! . */
    ThreadPool *tp)
{
    int done = 0;
    struct timeval now;
    long diffTime = 0;
    ThreadPoolJob *tempJob = NULL;

    gettimeofday(&now, NULL );
    while( !done ) {
        if( tp->medJobQ.size ) {
            tempJob = ( ThreadPoolJob * ) tp->medJobQ.head.next->item;
            diffTime = DiffMillis( &now, &tempJob->requestTime );
            if( diffTime >= ( tp->attr.starvationTime ) ) {
                /*  If job has waited longer than the starvation time
                    bump priority (add to higher priority Q) */
                StatsAccountMQ( tp, diffTime );
                THREADPOOL_INT_ListDelNode( pool_handle, &tp->medJobQ, tp->medJobQ.head.next, 0 );
                THREADPOOL_INT_ListAddTail( pool_handle, &tp->highJobQ, tempJob );
                continue;
            }
        }
        if( tp->lowJobQ.size ) {
            tempJob = ( ThreadPoolJob * ) tp->lowJobQ.head.next->item;
            diffTime = DiffMillis( &now, &tempJob->requestTime );
            if( diffTime >= ( tp->attr.maxIdleTime ) ) {
                /*  If job has waited longer than the starvation time
                    bump priority (add to higher priority Q) */
                StatsAccountLQ( tp, diffTime );
                THREADPOOL_INT_ListDelNode( pool_handle, &tp->lowJobQ, tp->lowJobQ.head.next, 0 );
                THREADPOOL_INT_ListAddTail( pool_handle, &tp->medJobQ, tempJob );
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
    struct timespec *ts,
    /*! milliseconds in the future. */
    int relMillis)
{
    struct timeval now;
    int sec = relMillis / 1000;
    int milliSeconds = relMillis % 1000;

    gettimeofday( &now, NULL );
    ts->tv_sec = now.tv_sec + sec;
    ts->tv_nsec = ( (now.tv_usec/1000) + milliSeconds ) * 1000000;
}

/*!
 * \brief Sets seed for random number generator. Each thread sets the seed
 * random number generator.
 *
 * \internal
 */
static void SetSeed(THREADPOOL_MGR_t *pool_p)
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

        idu.tid = pool_p->port_apis->tp_pthread_self();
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
 * \internal
 */
static void *WorkerThread(
    /*! arg -> is cast to (ThreadPool *). */
    void *arg)
{
        time_t start = 0;

        ThreadPoolJob *job = NULL;
        ListNode *head = NULL;

        struct timespec timeout;
        int retCode = 0;
        int persistent = -1;
        THREADPOOL_MGR_t *pool_p = (THREADPOOL_MGR_t *) arg;
        ThreadPool *tp = ( ThreadPool * ) pool_p->pool;

        /* Increment total thread count */
        pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );
        tp->totalThreads++;
        tp->pendingWorkerThreadStart = 0;
        pool_p->port_apis->tp_pthread_cond_broadcast( &tp->start_and_shutdown );
        pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

        SetSeed ( pool_p );
        StatsTime( &start );

        while( 1 ) {

            pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );

            if( job ) {
                tp->busyThreads--;
                FreeThreadPoolJob( (THREADPOOL_API_POOLHANDLE) pool_p, tp, job );
                job = NULL;
            }
            retCode = 0;
            tp->stats.idleThreads++;
            tp->stats.totalWorkTime += (double) (StatsTime( NULL ) - start ); /* work time */
            StatsTime( &start ); /* idle time */
                if( persistent == 0 ) {
                tp->stats.workerThreads--;
            } else if( persistent == 1 ) {
                /* Persistent thread becomes a regular thread */
                tp->persistentThreads--;
            }

            /* Check for a job or shutdown */
            while( tp->lowJobQ.size  == 0 &&
                   tp->medJobQ.size  == 0 &&
                   tp->highJobQ.size == 0 &&
                   !tp->persistentJob     && !tp->shutdown ) {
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
                  tp->totalThreads > tp->attr.maxThreads ) ){
                tp->stats.idleThreads--;
                goto exit_function;
            }
            /* NDS: CQ223450: end */


           SetRelTimeout( &timeout, tp->attr.maxIdleTime );
           /* wait for a job up to the specified max time */
           retCode = pool_p->port_apis->tp_pthread_cond_timedwait( &tp->condition,
                                              &tp->mutex, &timeout );

        }
        tp->stats.idleThreads--;
        /* idle time */
        tp->stats.totalIdleTime += (double)(StatsTime(NULL) - start);
        /* work time */
        StatsTime(&start);
        /* bump priority of starved jobs */
        BumpPriority( (THREADPOOL_API_POOLHANDLE) pool_p, tp );
        /* if shutdown then stop */
            if( tp->shutdown ) {
                goto exit_function;
            } else {
            /* Pick up persistent job if available */
                if( tp->persistentJob ) {
                    job = tp->persistentJob;
                    tp->persistentJob = NULL;
                    tp->persistentThreads++;
                    persistent = 1;
                    pool_p->port_apis->tp_pthread_cond_broadcast( &tp->start_and_shutdown );

                } else {
                    tp->stats.workerThreads++;
                    persistent = 0;
                /* Pick the highest priority job */
                    if( tp->highJobQ.size > 0 ) {
                        head = THREADPOOL_INT_ListHead( &tp->highJobQ );
                        job = ( ThreadPoolJob * ) head->item;
                        CalcWaitTime( tp, HIGH_PRIORITY, job );
                        THREADPOOL_INT_ListDelNode( (THREADPOOL_API_POOLHANDLE) pool_p, &tp->highJobQ, head, 0 );
                    } else if( tp->medJobQ.size > 0 ) {
                        head = THREADPOOL_INT_ListHead( &tp->medJobQ );
                        job = ( ThreadPoolJob * ) head->item;
                        CalcWaitTime( tp, MED_PRIORITY, job );
                        THREADPOOL_INT_ListDelNode( (THREADPOOL_API_POOLHANDLE) pool_p, &tp->medJobQ, head, 0 );
                    } else if( tp->lowJobQ.size > 0 ) {
                        head = THREADPOOL_INT_ListHead( &tp->lowJobQ );
                        job = ( ThreadPoolJob * ) head->item;
                        CalcWaitTime( tp, LOW_PRIORITY, job );
                        THREADPOOL_INT_ListDelNode( (THREADPOOL_API_POOLHANDLE) pool_p, &tp->lowJobQ, head, 0 );
                    } else {
                        /* Should never get here */
                        tp->stats.workerThreads--;
                        goto exit_function;
                    }
                }
            }

            tp->busyThreads++;
            pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

        /* In the future can log info */
            if( SetPriority( job->priority ) != 0 ) {
            } else {
            }
        /* run the job */
            job->func( job->arg );
        /* return to Normal */
        SetPriority(DEFAULT_PRIORITY);
    }

exit_function:
    tp->totalThreads--;
    pool_p->port_apis->tp_pthread_cond_broadcast(&tp->start_and_shutdown);
    pool_p->port_apis->tp_pthread_mutex_unlock(&tp->mutex);
    pool_p->port_apis->tp_pthread_cleanup_thread();

    return NULL;
}

/*!
 * \brief Creates a Thread Pool Job. (Dynamically allocated)
 *
 * \internal
 *
 * \return ThreadPoolJob *on success, NULL on failure.
 */
static ThreadPoolJob *CreateThreadPoolJob(
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE pool_handle,
    /*! job is copied. */
    ThreadPoolJob *job,
    /*! id of job. */
    int id,
    /*! . */
    ThreadPool *tp)
    {
        ThreadPoolJob *newJob = NULL;

        newJob = (ThreadPoolJob *)THREADPOOL_INT_FreeListAlloc( pool_handle, &tp->jobFreeList );
        if( newJob ) {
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
 *  \li \c 0 on success, < 0 on failure.
 *  \li \c EMAXTHREADS if already max threads reached.
 *  \li \c EAGAIN if system can not create thread.
 */
static int CreateWorker(
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE   pool_handle,
    /*! A pointer to the ThreadPool object. */
    ThreadPool *tp)
{
    SYSTEM_STATUS rc = SYSTEM_STATUS_OK;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;
    /* NDS: CQ223450: start */
    int i = tp->totalThreads;
    /* NDS: CQ223450: end */

    THREADPOOL_DECLARE_FUNCTION("CreateWorker");
    THREADPOOL_LOG_FN_ENTRY();

    while (tp->pendingWorkerThreadStart) {
        pool_p->port_apis->tp_pthread_cond_wait( &tp->start_and_shutdown, &tp->mutex );
    }

    if( ( tp->attr.maxThreads != INFINITE_THREADS )
        && (( tp->totalThreads + 1 ) > tp->attr.maxThreads) )  {
        return EMAXTHREADS;
    }

    THREADPOOL_LOG_INFO1(( "maxThreads = %d", tp->attr.maxThreads ));

    rc = pool_p->port_apis->tp_pthread_attr_init( &tp->thread[i]);
    rc = pool_p->port_apis->tp_pthread_attr_setdetachstate( &tp->thread[i], SYSTEMUTIL_THR_STATE_JOINABLE);
    rc = pool_p->port_apis->tp_pthread_create( pool_handle, &tp->thread[i], &tp->attr, WorkerThread, (void *) pool_handle );

    if( rc == SYSTEM_STATUS_OK )
    {
        tp->pendingWorkerThreadStart = 1;
        /* wait until the new worker thread starts */
        while (tp->pendingWorkerThreadStart) {
            pool_p->port_apis->tp_pthread_cond_wait( &tp->start_and_shutdown, &tp->mutex );
        }
    }

    if( tp->stats.maxThreads < tp->totalThreads ) {
        tp->stats.maxThreads = tp->totalThreads;
    }

    THREADPOOL_LOG_FN_EXIT(rc);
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
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE   pool_handle,
    /*! A pointer to the ThreadPool object. */
    ThreadPool *tp)
{
    long jobs = 0;
    int threads = 0;

    THREADPOOL_DECLARE_FUNCTION("AddWorker");
    THREADPOOL_LOG_FN_ENTRY();

    jobs = tp->highJobQ.size + tp->lowJobQ.size + tp->medJobQ.size;

    /* NDS: CQ223450: start */
    threads = tp->totalThreads - tp->persistentThreads;
    THREADPOOL_LOG_INFO1(( "jobs = %d\t jobsPerThread = %d\t for tp %s\n",
                                (int)jobs, (int)(jobs/threads), tp->name ));
    /* NDS: CQ223450: end */

    while (threads == 0 ||
           (jobs / threads) >= tp->attr.jobsPerThread
            /* NDS: CQ223450: start: removed the last condition so that threading peaks disappear */
           /*|| (tp->totalThreads == tp->busyThreads)*/ ) {
            /* NDS: CQ223450: end */

        if (CreateWorker(pool_handle, tp) != 0) {
                return;
        }
        threads++;
    }
    THREADPOOL_LOG_FN_EXIT(THREADPOOL_API_STATUS_OK);
}

int THREADPOOL_INT_Init ( THREADPOOL_API_POOLHANDLE   pool_handle )
{
    int retCode = 0;
    int i = 0;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;
    ThreadPool *tp = pool_p->pool;

    assert(pool_p != NULL);

    if (!tp) {
        return EINVAL;
    }

    retCode += pool_p->port_apis->tp_pthread_mutex_init( pool_handle, &tp->mutex, NULL );
    retCode += pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );

    retCode += pool_p->port_apis->tp_pthread_cond_init( &tp->condition, NULL );
    retCode += pool_p->port_apis->tp_pthread_cond_init( &tp->start_and_shutdown, NULL );

    if( retCode != 0 ) {
        return EAGAIN;
    }

    retCode += THREADPOOL_INT_FreeListInit(pool_handle, &tp->jobFreeList, sizeof(ThreadPoolJob), JOBFREELISTSIZE);
    StatsInit( &tp->stats );
    retCode += THREADPOOL_INT_ListInit( pool_handle, &tp->highJobQ, CmpThreadPoolJob, NULL );
    retCode += THREADPOOL_INT_ListInit( pool_handle, &tp->medJobQ, CmpThreadPoolJob, NULL );
    retCode += THREADPOOL_INT_ListInit( pool_handle, &tp->lowJobQ, CmpThreadPoolJob, NULL );

    if (retCode) {
        retCode = EAGAIN;
    } else {
        tp->persistentJob = NULL;
        tp->lastJobId = 0;
        tp->shutdown = 0;
        tp->totalThreads = 0;
        tp->busyThreads = 0;
        tp->persistentThreads = 0;
        tp->pendingWorkerThreadStart = 0;

        /* NDS: CQ223450: start */
        /* allocate all the threads at the beginning */
        for( i = 0; i < tp->attr.maxThreads; ++i) {
        /* NDS: CQ223450: end */
            retCode = CreateWorker(pool_handle, tp);
            if (retCode) {
                break;
            }
        }
    }

    pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

    if( retCode != 0 ) {
        /* clean up if the min threads could not be created */
        THREADPOOL_INT_Shutdown( pool_handle );
    }

    return retCode;
}

int THREADPOOL_INT_Add( THREADPOOL_API_POOLHANDLE pool_handle,
                        ThreadPool *tp,
                        ThreadPoolJob *job,
                        int *jobId)
{
    int rc = EOUTOFMEM;
    int tempId = -1;
    long totalJobs;
    ThreadPoolJob *temp = NULL;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_INT_Add");
    THREADPOOL_LOG_FN_ENTRY();

    if( ( tp == NULL ) || ( job == NULL ) ) {
        return EINVAL;
    }
    pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );

    totalJobs = tp->highJobQ.size + tp->lowJobQ.size + tp->medJobQ.size;
    if (totalJobs >= tp->attr.maxJobsTotal) {
        THREADPOOL_LOG_ERROR(("total jobs = %d, too many jobs", totalJobs));
        goto exit_function;
    }

    if( jobId == NULL )
        jobId = &tempId;

    ( *jobId ) = INVALID_JOB_ID;

    temp = CreateThreadPoolJob( pool_handle, job, tp->lastJobId, tp );

    if( temp == NULL ) {
     goto exit_function;
    }

    if( job->priority == HIGH_PRIORITY ) {
        if( THREADPOOL_INT_ListAddTail( pool_handle, &tp->highJobQ, temp ) )
            rc = 0;
    } else if( job->priority == MED_PRIORITY ) {
        if( THREADPOOL_INT_ListAddTail( pool_handle, &tp->medJobQ, temp ) )
            rc = 0;
    } else {
        if( THREADPOOL_INT_ListAddTail( pool_handle, &tp->lowJobQ, temp ) )
            rc = 0;
    }

    /* AddWorker if appropriate */
    AddWorker( pool_handle, tp );

    /* Notify a waiting thread */
    if( rc == 0 ) {
        pool_p->port_apis->tp_pthread_cond_signal( &tp->condition );

    } else {
        FreeThreadPoolJob( pool_handle, tp, temp );
    }

    ( *jobId ) = tp->lastJobId++;

exit_function:
    pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

    THREADPOOL_LOG_FN_EXIT(rc);
    return rc;
}

int THREADPOOL_INT_Remove(THREADPOOL_API_POOLHANDLE pool_handle,
                          ThreadPool *tp,
                          int jobId,
                          ThreadPoolJob *out)
{
    int ret = INVALID_JOB_ID;
    ThreadPoolJob *temp = NULL;
    ListNode *tempNode = NULL;
    ThreadPoolJob dummy;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    if( ( pool_p == NULL) || ( tp == NULL ) ) {
        return EINVAL;
    }

    if( out == NULL ) {
        out = &dummy;
    }
    dummy.jobId = jobId;

    pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );

    tempNode = THREADPOOL_INT_ListFind( &tp->highJobQ, NULL, &dummy );
    if( tempNode ) {
        temp = ( ThreadPoolJob * ) tempNode->item;
        *out = *temp;
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->highJobQ, tempNode, 0 );
        FreeThreadPoolJob( pool_handle, tp, temp );
    ret = 0;
    goto exit_function;
    }

    tempNode = THREADPOOL_INT_ListFind( &tp->medJobQ, NULL, &dummy );

    if( tempNode ) {
        temp = ( ThreadPoolJob * ) tempNode->item;
        *out = *temp;
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->medJobQ, tempNode, 0 );
        FreeThreadPoolJob( pool_handle, tp, temp );
    ret = 0;
    goto exit_function;
    }

    tempNode = THREADPOOL_INT_ListFind( &tp->lowJobQ, NULL, &dummy );

    if( tempNode ) {
        temp = ( ThreadPoolJob * ) tempNode->item;
        *out = *temp;
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->lowJobQ, tempNode, 0 );
        FreeThreadPoolJob( pool_handle, tp, temp );
    ret = 0;
    goto exit_function;
    }

    if( ( tp->persistentJob ) && ( tp->persistentJob->jobId == jobId ) ) {
        *out = *tp->persistentJob;
        FreeThreadPoolJob( pool_handle, tp, tp->persistentJob );
        tp->persistentJob = NULL;
    ret = 0;
    goto exit_function;
    }

exit_function:
    pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

    return ret;
}

int THREADPOOL_INT_Shutdown(THREADPOOL_API_POOLHANDLE pool_handle)
{
    ListNode *head = NULL;
    ThreadPoolJob *temp = NULL;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;
    ThreadPool *tp = pool_p->pool;

    /* NDS: CQ223450: start */
    int i = 0, l_ret = 0;
    void *threadExitStatus;
    /* NDS: CQ223450: end */

    if( (tp == NULL) ) {
        return EINVAL;
    }

    pool_p->port_apis->tp_pthread_mutex_lock( &tp->mutex );

    /* clean up high priority jobs */
    while( tp->highJobQ.size ) {
        head = THREADPOOL_INT_ListHead( &tp->highJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( pool_handle, tp, temp );
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->highJobQ, head, 0 );
    }
    THREADPOOL_INT_ListDestroy( pool_handle, &tp->highJobQ, 0 );
    /* clean up med priority jobs */
    while( tp->medJobQ.size ) {
        head = THREADPOOL_INT_ListHead( &tp->medJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( pool_handle, tp, temp );
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->medJobQ, head, 0 );
    }
    THREADPOOL_INT_ListDestroy( pool_handle, &tp->medJobQ, 0 );
    /* clean up low priority jobs */
    while( tp->lowJobQ.size ) {
        head = THREADPOOL_INT_ListHead( &tp->lowJobQ );
        temp = ( ThreadPoolJob * ) head->item;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( pool_handle, tp, temp );
        THREADPOOL_INT_ListDelNode( pool_handle, &tp->lowJobQ, head, 0 );
    }
    THREADPOOL_INT_ListDestroy( pool_handle, &tp->lowJobQ, 0 );
    /* clean up long term job */
    if( tp->persistentJob ) {
        temp = tp->persistentJob;
        if( temp->free_func )
            temp->free_func( temp->arg );
        FreeThreadPoolJob( pool_handle, tp, temp );
        tp->persistentJob = NULL;
    }
    /* signal shutdown */
    tp->shutdown = 1;
    pool_p->port_apis->tp_pthread_cond_broadcast( &tp->condition );

    /* wait for all threads to finish */
    while( tp->totalThreads > 0 ) {
        pool_p->port_apis->tp_pthread_cond_wait( &tp->start_and_shutdown, &tp->mutex );
    }

    /* NDS: CQ223450: start */
    for( i = 0; i < tp->attr.maxThreads; ++i)
    {
        l_ret = pool_p->port_apis->tp_pthread_join( &tp->thread[i], (void **)&threadExitStatus);
    }
    /* NDS: CQ223450: end */

    /* destroy condition */
    while( pool_p->port_apis->tp_pthread_cond_destroy( &tp->condition ) != 0 ) {}
    while( pool_p->port_apis->tp_pthread_cond_destroy( &tp->start_and_shutdown ) != 0 ) {}

    THREADPOOL_INT_FreeListDestroy( pool_handle, &tp->jobFreeList );

    pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );

    /* destroy mutex */
    while( pool_p->port_apis->tp_pthread_mutex_destroy( &tp->mutex ) != 0 ) {
    }

    (void)memset(&tp, 0, sizeof(tp));
    return 0;
}

int THREADPOOL_INT_AttrInit(ThreadPoolAttr *attr)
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

int THREADPOOL_INT_JobInit(ThreadPoolJob *job, start_routine func, void *arg)
{
    if (!job || !func)
        return EINVAL;

    job->func = func;
    job->arg = arg;
    job->priority = DEFAULT_PRIORITY;
    job->free_func = DEFAULT_FREE_ROUTINE;

    return 0;
}

int THREADPOOL_INT_JobSetPriority(ThreadPoolJob *job, ThreadPriority priority)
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

int THREADPOOL_INT_JobSetFreeFunction(ThreadPoolJob *job, free_routine func)
{
    if(!job)
        return EINVAL;
    job->free_func = func;

    return 0;
}

int THREADPOOL_INT_AttrSetMaxThreads(ThreadPoolAttr *attr, int maxThreads)
{
    if (!attr)
        return EINVAL;
    attr->maxThreads = maxThreads;

    return 0;
}

int THREADPOOL_INT_AttrSetMinThreads(ThreadPoolAttr *attr, int minThreads)
{
    if (!attr)
        return EINVAL;
    attr->minThreads = minThreads;

    return 0;
}

int THREADPOOL_INT_AttrSetStackSize(ThreadPoolAttr *attr, size_t stackSize)
{
    if (!attr)
        return EINVAL;
    attr->stackSize = stackSize;

    return 0;
}

int THREADPOOL_INT_AttrSetJobsPerThread(ThreadPoolAttr *attr, int jobsPerThread)
{
    if (!attr)
        return EINVAL;
    attr->jobsPerThread = jobsPerThread;

    return 0;
}

int THREADPOOL_INT_AttrSetMaxIdleTime(ThreadPoolAttr *attr, int maxIdleTime)
{
    if (!attr)
        return EINVAL;
    attr->maxIdleTime = maxIdleTime;

    return 0;
}

int THREADPOOL_INT_AttrSetMaxJobsTotal(ThreadPoolAttr *attr, int maxJobsTotal)
{
    if (!attr)
        return EINVAL;
    attr->maxJobsTotal = maxJobsTotal;

    return 0;
}

int THREADPOOL_INT_AttrSetStarvationTime(ThreadPoolAttr *attr, int starvationTime)
{
    if (!attr)
        return EINVAL;
    attr->starvationTime = starvationTime;

    return 0;
}

/* NDS: CQ947254: start */
int THREADPOOL_INT_AttrSetThreadName(ThreadPoolAttr *attr, char *threadName)
{
    if (!attr)
        return EINVAL;

    /* first clean the previous string, then copy new one */
    (void)memset( attr->threadName, 0, sizeof(attr->threadName) );

    strncpy(attr->threadName, threadName, strlen(threadName));

    return 0;
}
/* NDS: CQ947254: end */

#ifdef STATS
void THREADPOOL_INT_PrintStats(THREADPOOL_STATS_TAG statistics)
{
    ThreadPoolStats *stats = (ThreadPoolStats *)statistics;

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_INT_PrintStats");
    THREADPOOL_LOG_FN_ENTRY();

    assert( stats != NULL );
    if (stats == NULL) {
        return;
    }

    THREADPOOL_LOG_INFO1(("ThreadPoolStats at Time: %ld\n", StatsTime(NULL)));
    THREADPOOL_LOG_INFO1(("High Jobs pending: %d\n", stats->currentJobsHQ));
    THREADPOOL_LOG_INFO1(("Med Jobs Pending: %d\n", stats->currentJobsMQ));
    THREADPOOL_LOG_INFO1(("Low Jobs Pending: %d\n", stats->currentJobsLQ));
    THREADPOOL_LOG_INFO1(("Average Wait in High Priority Q in milliseconds: %f\n", stats->avgWaitHQ));
    THREADPOOL_LOG_INFO1(("Average Wait in Med Priority Q in milliseconds: %f\n", stats->avgWaitMQ));
    THREADPOOL_LOG_INFO1(("Averate Wait in Low Priority Q in milliseconds: %f\n", stats->avgWaitLQ));
    THREADPOOL_LOG_INFO1(("Max Threads Active: %d\n", stats->maxThreads));
    THREADPOOL_LOG_INFO1(("Current Worker Threads: %d\n", stats->workerThreads));
    THREADPOOL_LOG_INFO1(("Current Persistent Threads: %d\n", stats->persistentThreads));
    THREADPOOL_LOG_INFO1(("Current Idle Threads: %d\n", stats->idleThreads));
    THREADPOOL_LOG_INFO1(("Total Threads : %d\n", stats->totalThreads));
    THREADPOOL_LOG_INFO1(("Total Time spent Working in seconds: %f\n", stats->totalWorkTime));
    THREADPOOL_LOG_INFO1(("Total Time spent Idle in seconds : %f\n", stats->totalIdleTime));

    THREADPOOL_LOG_FN_EXIT(THREADPOOL_API_STATUS_OK);
}

int THREADPOOL_INT_GetStats( THREADPOOL_API_POOLHANDLE pool_handle, THREADPOOL_STATS_TAG *statistics )
{
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;
    ThreadPool *tp = pool_p->pool;
    ThreadPoolStats *stats = &tp->stats;

    if (tp == NULL || stats == NULL) {
        return EINVAL;
    }

    /* if not shutdown then acquire mutex */
    if (!tp->shutdown) {
        pool_p->port_apis->tp_pthread_mutex_lock(&tp->mutex);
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
    stats->currentJobsHQ = (int)THREADPOOL_INT_ListSize( &tp->highJobQ );
    stats->currentJobsLQ = (int)THREADPOOL_INT_ListSize( &tp->lowJobQ );
    stats->currentJobsMQ = (int)THREADPOOL_INT_ListSize( &tp->medJobQ );

    /* if not shutdown then release mutex */
    if( !tp->shutdown ) {
        pool_p->port_apis->tp_pthread_mutex_unlock( &tp->mutex );
    }

    return 0;
}

#endif /* STATS */

