
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements ms_port.h over posix.
                           It does not implement all functions. The rest of
                           the function need to be taken from
                           ms_port_posix_common.c.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <semaphore.h> /* for sem_t and functions */
#include <pthread.h> /* threads and mutexes */
#include <sched.h> /* for scheduling policies */
#include <string.h> /* for memset() */

/* project include files */
#include "ms_xdebug.h"
#include "ms_port.h"
#include "ms_error.h"
#include "thread_params.h"
#include <errno.h>


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_THREADS 30
#define MAX_RECURSIVE_MUTEX 5
#define MAX_SEMS 30
#define INVALID -1
typedef struct _THREAD_INFO
{
    XBOOL     	               is_allocated;
    MS_PORT_THREAD_START_FUNC  p_start_func;
    pthread_t 	      	       pthread_handle;
    pthread_attr_t    	       pthread_attributes;
    XBOOL     	      	       has_msg_q;
    int       	      	       msg_q_read_handle;
    int       	      	       msg_q_write_handle;
} THREAD_INFO;

typedef struct _RECURSIVE_PTHREAD_MUTEX
{
    int   referenceCount ;
    pthread_mutex_t pthreadRecursiveMutex ;
    pthread_t lockOwnerThread ;
    XBOOL isAllocated ;

}RECURSIVE_PTHREAD_MUTEX;


typedef struct _SEM_INFO
{
    XBOOL is_allocated;
    sem_t sem;
} SEM_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "MS_PORT");

static RECURSIVE_PTHREAD_MUTEX recursiveMutex[MAX_RECURSIVE_MUTEX] ;

static THREAD_INFO ThreadsInfo[MAX_THREADS];
static SEM_INFO    SemsInfo[MAX_SEMS];

/* init the mutex staticly */
static pthread_mutex_t Mutex = PTHREAD_MUTEX_INITIALIZER;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/* define the prototype of the thread start function */
static void* MS_PORT_POSIX_StartFunction(void *arg);

PUBFUNC void MS_PORT_Recursive_Mutext_Init()
{
    memset(recursiveMutex, 0, sizeof(recursiveMutex));

}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_Init (void)
{
    MS_PORT_Recursive_Mutext_Init();
    memset(ThreadsInfo, 0, sizeof(ThreadsInfo));
    memset(SemsInfo, 0, sizeof(SemsInfo));

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_Term (void)
{
}

PUBFUNC void MS_PORT_CreateRecursiveMutex (_out_  void ** recHndl)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateRecursiveMutex");
    /*
     * search for a correct place..
     */
    int i;
    RECURSIVE_PTHREAD_MUTEX ** recMutex  = (RECURSIVE_PTHREAD_MUTEX **)recHndl;
    XDEBUG_TRACE1_0("MS_PORT_CreateRecursiveMutex");

    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_RECURSIVE_MUTEX  ; i++)
    {
	/* if not allocated */
        if (!recursiveMutex[i].isAllocated)
        {
	    XDEBUG_TRACE1_0("found empty place , createRecursiveMutex");

	    recursiveMutex[i].referenceCount = 0 ;
	    pthread_mutex_init(&recursiveMutex[i].pthreadRecursiveMutex,XNULL);
	    recursiveMutex[i].lockOwnerThread = 0 ;
	    recursiveMutex[i].isAllocated = XTRUE;
	    *recMutex = &recursiveMutex[i] ;
	    break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_RECURSIVE_MUTEX)
    {
	MS_ASSERT_ZERO("Too many recursive threads created");
    }
}

PUBFUNC void MS_PORT_DestroyRecursiveMutex (_in_ void * recHndl)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestroyRecursiveMutex");
    /*
     * search for a correct place..
     */
    int i;

    RECURSIVE_PTHREAD_MUTEX * recMutex  = (RECURSIVE_PTHREAD_MUTEX *)recHndl;

    XDEBUG_TRACE1_0("MS_PORT_DestroyRecursiveMutex");

    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_RECURSIVE_MUTEX  ; i++)
    {
	/* if not allocated */
        if (&recursiveMutex[i] == recMutex)
        {
	    recursiveMutex[i].referenceCount = 0 ;

	    recursiveMutex[i].lockOwnerThread = 0 ;

	    recursiveMutex[i].isAllocated = XFALSE ;

	    pthread_mutex_destroy (&recursiveMutex[i].pthreadRecursiveMutex);

	    break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_RECURSIVE_MUTEX)
    {
	MS_ASSERT_ZERO("mutext to destroy not found");
    }
}

PUBFUNC void MS_PORT_AcquireRecursiveMutex(_in_ void *mutexHndl )
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_AcquireRecursiveMutex");

    pthread_t currentThread;
    RECURSIVE_PTHREAD_MUTEX *recMutex = (RECURSIVE_PTHREAD_MUTEX*)mutexHndl ;

    currentThread = pthread_self();

    if( pthread_equal( recMutex->lockOwnerThread, currentThread ) )
    {
	recMutex->referenceCount++;
    }
    else
    {

	pthread_mutex_lock(&recMutex->pthreadRecursiveMutex );

	XDEBUG_TRACE1_1("-----new thread %#p entered , has the mutex----" ,
			pthread_self());
	MS_ASSERT(recMutex->lockOwnerThread == 0) ;

	MS_ASSERT(recMutex->referenceCount == 0);

	recMutex->lockOwnerThread = currentThread;

	recMutex->referenceCount = 1;
    }
}


PUBFUNC void MS_PORT_ReleaseRecursiveMutex(_in_ void *mutexHndl)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseRecursiveMutex");

    RECURSIVE_PTHREAD_MUTEX *recMutex = (RECURSIVE_PTHREAD_MUTEX *)mutexHndl ;

    XDEBUG_TRACE1_0("MS_PORT_ReleaseRecursiveMutex");

    MS_ASSERT(recMutex != XNULL);
    MS_ASSERT(pthread_equal(recMutex->lockOwnerThread , pthread_self())) ;

    MS_ASSERT(recMutex->referenceCount >=1) ;

    recMutex->referenceCount -- ;

    if( recMutex->referenceCount == 0 )
    {
	XDEBUG_TRACE1_1("-----thread  %#p leaved mutex",recMutex->lockOwnerThread );
	recMutex->lockOwnerThread = 0 ;

	pthread_mutex_unlock(&recMutex->pthreadRecursiveMutex );
    }

}

/*===========================================================================*/
/*
  NOTE: If create_msg_q equals XFALSE, the p_message_q_handle is allowed to be
  a NULL pointer. IT MUST BE IGNORED
*/
PUBFUNC void MS_PORT_CreateThread (
    const char                *p_thread_name,
    MS_PORT_THREAD_START_FUNC  thread_start_func,
    MS_PORT_THREAD_TYPE        thread_type,
    XBOOL                      create_msg_q,
    uint32_t                  *p_msg_q_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateThread");

    struct sched_param  param;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            priority = 0;
    uintptr_t            stack_size = 0;
#else
    int                 priority;
    unsigned long       stack_size;
#endif /* ENABLE_LP64_SUPPORT */
    unsigned int        i;
    int                 res;
    MS_STATUS           ms_status = MS_STATUS_OK;


    /* find a free entry */
    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_THREADS  ; i++)
    {
	/* if not allocated */
        if (!ThreadsInfo[i].is_allocated)
        {
            ThreadsInfo[i].is_allocated = XTRUE;
	    ThreadsInfo[i].p_start_func = thread_start_func;
            break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_THREADS)
    {
	MS_ASSERT_ZERO("Too many threads created");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }


    /* create message queue if needed */
    if (create_msg_q)
    {
	MS_PORT_PipeCreate(&ThreadsInfo[i].msg_q_read_handle,
			   &ThreadsInfo[i].msg_q_write_handle);
	ThreadsInfo[i].has_msg_q = XTRUE;
    }

    /* resolve the priority and stack size for the given thread id */
    THREAD_PARAMS_GetThreadParams(thread_type, &priority, &stack_size);

    /* init the attributes */

    if (pthread_attr_init(&ThreadsInfo[i].pthread_attributes) != 0)
    {
	MS_ASSERT_ZERO("failed to initialize pthread attributes");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* set the scheduling params */
    /* posix subset defined that only SCHED_RR is supported */
    res = pthread_attr_setschedpolicy(&ThreadsInfo[i].pthread_attributes, SCHED_RR);
    if (res != 0)
    {
 	MS_ASSERT_ZERO("failed to set scheduling params to FIFO real-time scheduling");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* higher values are high priority - so priority 1 maps to highest value for posix */
    MS_ASSERT(((sched_get_priority_max(SCHED_RR) - priority) + 1) > 0);
    param.sched_priority = (sched_get_priority_max(SCHED_RR) - priority) + 1;
    res = pthread_attr_setschedparam(&ThreadsInfo[i].pthread_attributes, &param);
    if (res != 0)
    {
 	MS_ASSERT_ZERO("failed to set scheduling params");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* pthread_attr_setstacksize not supported by POSIX subset */
    /* if the thread defined an explicit stack size */
/*     if (stack_size > 0) */
/*     { */
/* 	if (pthread_attr_setstacksize( */
/* 		&ThreadsInfo[i].pthread_attributes, stack_size) != 0) */
/* 	{ */
/* 	    MS_ASSERT_ZERO("failed to set stack size"); */
/* 	    XERR_RAISE(ms_status, MS_STATUS_OS_ERROR); */
/* 	} */
/*     } */

    if((res= pthread_create(&ThreadsInfo[i].pthread_handle,
		      &ThreadsInfo[i].pthread_attributes,
		      MS_PORT_POSIX_StartFunction,
		      (void*)i)) != 0)
    {

	XDEBUG_ERR1_3("failed to create thread , errno %d , errnostring %s , res = %d",
	   errno ,  MS_PORT_ErrnumToString(errno) , res);
	MS_ASSERT_ZERO("failed to create thread");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* if requested to create a message queue the handle to mesage queue
       is returned in the output param */
    if (create_msg_q == XTRUE)
    {
	MS_ASSERT(p_msg_q_handle != XNULL);
	*p_msg_q_handle = i;
    }

    XDEBUG_TRACE1_4("Created thread:%s thread_index:%d priority:%d ID:%u",
		    p_thread_name,
		    i,
		    param.sched_priority,
		    ThreadsInfo[i].pthread_handle);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when creating thread");
    }
}


/*===========================================================================*
 *        NOTE: the thread is terminated along with
 *        the entire system and initialized with the entire system.
 *        there is no need to zero the used thread handle as while
 *        initialization the entire data structure will be zeroed.
 */
PUBFUNC void MS_PORT_DestructMsgQ(uint32_t msg_q_handle)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestructMsgQ");

    MS_STATUS ms_status = MS_STATUS_OK;


    /* make sure we can get a message */
    if (!ThreadsInfo[msg_q_handle].is_allocated ||
	!ThreadsInfo[msg_q_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
		       "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeClose(ThreadsInfo[msg_q_handle].msg_q_read_handle);

    MS_PORT_PipeClose(ThreadsInfo[msg_q_handle].msg_q_write_handle);


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when closing a thread");
    }


}


/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetThreadID(void)
{
    return (uint32_t)(int)pthread_self();
}

/*===========================================================================*/
PUBFUNC void MS_PORT_SendMessage (uint32_t  thread_handle,
				  void     *p_msg,
				  uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_SendMessage");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure we can send a message */
    if (!ThreadsInfo[thread_handle].is_allocated ||
	!ThreadsInfo[thread_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
		       "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeWrite(ThreadsInfo[thread_handle].msg_q_write_handle,
		      p_msg,
		      msg_size);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when sending a message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_GetMessage(uint32_t  thread_handle,
				void     *p_msg,
				uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetMessage");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure we can get a message */
    if (!ThreadsInfo[thread_handle].is_allocated ||
	!ThreadsInfo[thread_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
		       "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeRead(ThreadsInfo[thread_handle].msg_q_read_handle,
		      p_msg,
		      msg_size);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when getting a message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_CreateSemaphore (void **sem_handle,
				      int  init_val)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateSemaphore");

    unsigned int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    pthread_mutex_lock(&Mutex);
    for (i=0; i<MAX_SEMS ; i++)
    {
	/* if not allocated */
        if (!SemsInfo[i].is_allocated)
        {
	    SemsInfo[i].is_allocated = XTRUE;
            break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free semaphore */
    if (i == MAX_SEMS)
    {
	MS_ASSERT_ZERO("Too many semaphore created");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    if (sem_init(&SemsInfo[i].sem, 0, init_val) != 0)
    {
	MS_ASSERT_ZERO("Failed to initalize semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    *sem_handle = (void*)i;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}
/*===========================================================================*/
PUBFUNC void MS_PORT_DestroySemaphore (void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestroySemaphore");
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t i = (uintptr_t)sem_handle;
#else
    unsigned int i = (unsigned int)sem_handle;
#endif /* ENABLE_LP64_SUPPORT */
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to destroy unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* destroy the semaphore */
    if (sem_destroy(&SemsInfo[i].sem) != 0)
    {
	MS_ASSERT_ZERO("failed to destroy the semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* deallocate */
    SemsInfo[i].is_allocated = XFALSE;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_AcquireSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_RequestSemaphore");
#ifdef ENABLE_LP64_SUPPORT
        uintptr_t i = (uintptr_t)sem_handle;
#else
        unsigned int i = (unsigned int)sem_handle;
#endif /* ENABLE_LP64_SUPPORT */
    int          res = 0; 
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    do 
    {
       res = sem_wait(&SemsInfo[i].sem);
    } while ((res == -1) && (errno == EINTR));


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}


/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_AcquireSemaphoreWithTimeout(void *sem_handle,const struct timespec *ts)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_RequestSemaphoreWithTimeout");


#ifdef ENABLE_LP64_SUPPORT
        uintptr_t i = (uintptr_t)sem_handle;
#else
        unsigned int i = (unsigned int)sem_handle;
#endif /* ENABLE_LP64_SUPPORT */

    MS_STATUS ms_status = MS_STATUS_OK;



    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    if(sem_timedwait(&SemsInfo[i].sem, ts) == -1)
    {
	MS_ASSERT_ZERO("semaphore timed out");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);

    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_ReleaseSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseSemaphore");

#ifdef ENABLE_LP64_SUPPORT
        uintptr_t i = (uintptr_t)sem_handle;
#else
        unsigned int i = (unsigned int)sem_handle;
#endif /* ENABLE_LP64_SUPPORT */
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    sem_post(&SemsInfo[i].sem);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "time out when waiting on semaphore.");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_JoinThreads(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_JoinThreads");
    XDEBUG_WARN2_0("this function does noting in ms_port_posix.c");
    return;
}


/**
 * @brief
 *
 * @param arg
 *
 * @return
 */
static void* MS_PORT_POSIX_StartFunction(void *arg)
{
#ifdef ENABLE_LP64_SUPPORT
        uintptr_t i = (uintptr_t)arg;
#else
        unsigned int i = (unsigned int)arg;
#endif /* ENABLE_LP64_SUPPORT */

    /* call the start function */
    ThreadsInfo[i].p_start_func(NULL);

    return NULL;
}

