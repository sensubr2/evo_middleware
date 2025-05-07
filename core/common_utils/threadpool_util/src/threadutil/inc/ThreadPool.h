/*******************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 * * Neither name of Intel Corporation nor the names of its contributors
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

#ifndef THREADPOOL_H
#define THREADPOOL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Size of job free list */
#define JOBFREELISTSIZE 100

#define INFINITE_THREADS -1

#define EMAXTHREADS     (-8 & 1<<29)

/* Invalid Policy */
#define INVALID_POLICY  (-9 & 1<<29)

/* Invalid JOB Id */
#define INVALID_JOB_ID  (-2 & 1<<29)

typedef enum duration {
    SHORT_TERM,
    PERSISTENT
} Duration;

typedef enum priority {
    LOW_PRIORITY,
    MED_PRIORITY,
    HIGH_PRIORITY
} ThreadPriority;

/*! default priority used by THREADPOOL_INT_JobInit */
#define DEFAULT_PRIORITY MED_PRIORITY

/*! default minimum used by THREADPOOL_INT_AttrInit */
#define DEFAULT_MIN_THREADS 1

/*! default max used by THREADPOOL_INT_AttrInit */

/* NDS: CQ947254: start */
#define DEFAULT_MAX_THREADS 5
/* NDS: CQ947254: end */

/*! default stack size used by THREADPOOL_INT_AttrInit */

/* NDS: CQ223450: start */
#define DEFAULT_STACK_SIZE 16384
/* NDS: CQ223450: end */


/*! default jobs per thread used by THREADPOOL_INT_AttrInit */
/* NDS: CQ223450: start */
/* ADE : needs to be changed by config file */
#define DEFAULT_JOBS_PER_THREAD 10
/* EDA */

/*! default starvation time used by THREADPOOL_INT_AttrInit */
#define DEFAULT_STARVATION_TIME 500

/*! default idle time used by THREADPOOL_INT_AttrInit */
#define DEFAULT_IDLE_TIME 10 * 1000

/*! default free routine used THREADPOOL_INT_JobInit */
#define DEFAULT_FREE_ROUTINE NULL

/*! max jobs defined in config file */
#define DEFAULT_MAX_JOBS_TOTAL 10

/*!
 * \brief Statistics.
 *
 * Always include stats because code change is minimal.
 */
#define STATS 1

#ifdef _DEBUG
 #define DEBUG 1
#endif

#include "FreeList.h"
#include "LinkedList.h"
#include <sys/time.h> /* for gettimeofday() */
#include <errno.h>

typedef int PolicyType;

/* #define DEFAULT_POLICY SCHED_OTHER */
#define DEFAULT_POLICY          0   /* FUSION not used anyway, threads are created according to fusion rules */
#define DEFAULT_SCHED_PARAM     0   /* default priority */

typedef void * (*start_routine) (void *arg);

/*! Function for freeing a thread argument. */
typedef void (*free_routine)(void *arg);

/*!
 * @brief   Attributes for thread pool. Used to set and change parameters of thread
 *          pool.
 */
typedef struct THREADPOOLATTR
{
    int minThreads;         /*!< ThreadPool will always maintain at least this many threads. */
    int maxThreads;         /*!< ThreadPool will never have more than this number of threads. */
    size_t stackSize;       /*!< This is the minimum stack size allocated for each thread. */
    int maxIdleTime;        /*!< This is the maximum time a thread will
                                    remain idle before dying (in milliseconds). */
    int jobsPerThread;      /*!< Jobs per thread to maintain. */
    int maxJobsTotal;       /*!< Maximum number of jobs that can be queued totally. */
    int starvationTime;     /*!< the time a low priority or med priority job waits before getting
                                    bumped up a priority (in milliseconds). */
    PolicyType schedPolicy; /*!< scheduling policy to use. */
    /* NDS: CQ947254: start */
    char threadName[256];   /*!< name of the thread */
    /* NDS: CQ947254: end */
} ThreadPoolAttr;

/*! Internal ThreadPool Job. */
typedef struct THREADPOOLJOB
{
    start_routine func;
    void *arg;
    free_routine free_func;
    struct timeval requestTime;
    int priority;
    int jobId;
} ThreadPoolJob;

/*! Structure to hold statistics. */
typedef struct TPOOLSTATS
{
    double totalTimeHQ;
    int totalJobsHQ;
    double avgWaitHQ;
    double totalTimeMQ;
    int totalJobsMQ;
    double avgWaitMQ;
    double totalTimeLQ;
    int totalJobsLQ;
    double avgWaitLQ;
    double totalWorkTime;
    double totalIdleTime;
    int workerThreads;
    int idleThreads;
    int persistentThreads;
    int totalThreads;
    int maxThreads;
    int currentJobsHQ;
    int currentJobsLQ;
    int currentJobsMQ;
}ThreadPoolStats;

/*!
 * \brief A thread pool similar to the thread pool in the UPnP SDK.
 *
 *     Allows jobs to be scheduled for running by threads in a
 *     thread pool. The thread pool is initialized with a
 *     minimum and maximum thread number as well as a max idle time
 *     and a jobs per thread ratio. If a worker thread waits the whole
 *     max idle time without receiving a job and the thread pool
 *     currently has more threads running than the minimum
 *     then the worker thread will exit. If when
 *     scheduling a job the current job to thread ratio
 *     becomes greater than the set ratio and the thread pool currently has
 *     less than the maximum threads then a new thread will
 *     be created.
 */
typedef struct THREADPOOL
{
    tp_pthread_mutex_t mutex;               /*! Mutex to protect job qs. */
    tp_pthread_cond_t condition;            /* condition variable to signal Q */
    tp_pthread_cond_t start_and_shutdown;   /*! Condition variable for start and stop. */
    int lastJobId;                          /*! ids for jobs */
    int volatile shutdown;                  /*! whether or not we are shutting down */
    int totalThreads;                       /*! total number of threads */
    int volatile pendingWorkerThreadStart;  /*! flag that's set when waiting for a new worker thread to start */
    int busyThreads;                        /*! number of threads that are currently executing jobs */

    int persistentThreads;                  /*! number of persistent threads */
    FreeList jobFreeList;                   /*! free list of jobs */
    LinkedList lowJobQ;                     /*! low priority job Q */
    LinkedList medJobQ;                     /*! med priority job Q */
    LinkedList highJobQ;                    /*! high priority job Q */
    ThreadPoolJob *persistentJob;           /*! persistent job */
    ThreadPoolAttr attr;                    /*! thread pool attributes */
    ThreadPoolStats stats;                  /*! statistics */
    /* NDS: CQ223450: start */
    char name[256];                         /*!< name of the threadpool*/
    tp_pthread_t thread[DEFAULT_MAX_THREADS];
    /* NDS: CQ223450: start */
} ThreadPool;

/*!
 * \brief Initializes and starts ThreadPool. Must be called first and
 * only once for ThreadPool.
 *
 * \return
 * \li \c 0 on success.
 * \li \c EAGAIN if not enough system resources to create minimum threads.
 * \li \c INVALID_POLICY if schedPolicy can't be set.
 * \li \c EMAXTHREADS if minimum threads is greater than maximum threads.
 */
int THREADPOOL_INT_Init( THREADPOOL_API_POOLHANDLE   pool_handle );

/*!
 * \brief Adds a job to the thread pool. Job will be run as soon as possible.
 *
 * \return
 *  \li \c 0 on success, nonzero on failure.
 *  \li \c EOUTOFMEM if not enough memory to add job.
 */
int THREADPOOL_INT_Add (
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE   pool_handle,
    /*! valid thread pool pointer. */
    ThreadPool*tp,
    /*! . */
    ThreadPoolJob *job,
    /*! id of job. */
    int *jobId);

/*!
 * \brief Removes a job from the thread pool. Can only remove jobs which
 * are not currently running.
 *
 * \return
 *  \li \c 0 on success, nonzero on failure.
 *  \li \c INVALID_JOB_ID if job not found.
 */
int THREADPOOL_INT_Remove(
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE   pool_handle,
    /*! valid thread pool pointer. */
    ThreadPool *tp,
    /*! id of job. */
    int jobId,
    /*! space for removed job. */
    ThreadPoolJob *out);

/*!
 * \brief Shuts the thread pool down. Waits for all threads to finish.
 * May block indefinitely if jobs do not exit.
 *
 * \return 0 on success, nonzero on failure
 */
int THREADPOOL_INT_Shutdown(
    /*! valid pool handle */
    THREADPOOL_API_POOLHANDLE   pool_handle);

/*!
 * \brief Initializes thread pool job. Sets the priority to default defined
 * in ThreadPool.h. Sets the free_routine to default defined in ThreadPool.h.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_JobInit(
    /*! must be valid thread pool attributes. */
    ThreadPoolJob *job,
    /*! function to run, must be valid. */
    start_routine func,
    /*! argument to pass to function. */
    void *arg);

/*!
 * \brief Sets the max threads for the thread pool attributes.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_JobSetPriority(
    /*! must be valid thread pool attributes. */
    ThreadPoolJob *job,
    /*! value to set. */
    ThreadPriority priority);

/*!
 * \brief Sets the max threads for the thread pool attributes.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_JobSetFreeFunction(
    /*! must be valid thread pool attributes. */
    ThreadPoolJob *job,
    /*! value to set. */
    free_routine func);

/*!
 * \brief Initializes thread pool attributes. Sets values to defaults defined
 * in ThreadPool.h.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrInit(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr);

/*!
 * \brief Sets the max threads for the thread pool attributes.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetMaxThreads(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! value to set. */
    int maxThreads);

/*!
 * \brief Sets the min threads for the thread pool attributes.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetMinThreads(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! value to set. */
    int minThreads);

/*!
 * \brief Sets the stack size for the thread pool attributes.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetStackSize(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! value to set. */
    size_t stackSize);

/*!
 * \brief Sets the jobs per thread ratio
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetJobsPerThread(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! number of jobs per thread to maintain. */
    int jobsPerThread);

/*!
 * \brief Sets the maximum idle time.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetMaxIdleTime(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! maximum idle time */
    int maxIdleTime);

/*!
 * \brief Sets the maximum jobs.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetMaxJobsTotal(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! maximum jobs */
    int maxJobsTotal);

/*!
 * \brief Sets the starvation time.
 *
 * \return Always returns 0.
 */
int THREADPOOL_INT_AttrSetStarvationTime(
    /*! must be valid thread pool attributes. */
    ThreadPoolAttr *attr,
    /*! set the starvation time */
    int starvationTime);

/* NDS: CQ947254: start */
int THREADPOOL_INT_AttrSetThreadName(ThreadPoolAttr *attr, char *threadName);
/* NDS: CQ947254: end */


/*!
 * \brief Returns various statistics about the thread pool.
 *
 * Only valid if STATS has been defined.
 *
 * \return Always returns 0.
 */
#ifdef STATS
    int THREADPOOL_INT_GetStats( THREADPOOL_API_POOLHANDLE pool_handle,
                                 THREADPOOL_STATS_TAG *statistics );
#else
    static inline int THREADPOOL_INT_GetStats( THREADPOOL_API_POOLHANDLE pool_handle,
                                               THREADPOOL_STATS_TAG *statistics ) {}
#endif

/*!
 * \brief
 */
#ifdef STATS
    void THREADPOOL_INT_PrintStats(THREADPOOL_STATS_TAG statistics);
#else
    static inline void THREADPOOL_INT_PrintStats(THREADPOOL_STATS_TAG statistics) {}
#endif

#ifdef __cplusplus
}
#endif

#endif /* THREADPOOL_H */

