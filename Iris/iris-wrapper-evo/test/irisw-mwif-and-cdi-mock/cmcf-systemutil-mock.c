
/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-IMPL-TETS Utils
*  File Name           : cmcf-systemutil-mock.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL system util mock
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <semaphore.h>

#include <stdlib.h>
#include <sched.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#include <sys/prctl.h>  /* For prctl(PR_SET_NAME) */
#include <sys/time.h>

#include "ucos.h"

#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "systemutil_sync.h"

#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_IMPL_logging_id

/* Get system specific minimum stack and page configurations */
#define STACK_SIZE_MIN    ((uint32_t) sysconf(_SC_THREAD_STACK_MIN))
#define PAGESIZE          ((uint32_t) sysconf(_SC_PAGE_SIZE))

#define ADDR_ALIGN(address, value)  (((address) + (value) - 1U) & ~((value) - 1U))  /* <value> assumed to be a power of two */

/* Posix return status values */
#define DAI_OS_POSIX_OK              (0)
#define DAI_OS_POSIX_ERROR           (-1)
#define DAI_OS_POSIX_TIMEOUT         (0)

#define DAI_OS_DECLARE_FUNCTION(function) IRIS_LOG_DECLARE_FUNC(function)
#define DAI_OS_LOG_PARAMS(message)        IRIS_LOG_PARAMS(message)
#define DAI_OS_LOG_RETURN(message)        IRIS_LOG_RETURN(message)
#define DAI_OS_LOG_FN_ENTRY()             IRIS_LOG_FN_ENTRY(function)
#define DAI_OS_LOG_FN_EXIT(status)        IRIS_LOG_FN_EXIT(status)
#define DAI_OS_LOG_EVENT(message)         IRIS_LOG_EVENT(message)
#define DAI_OS_LOG_INFO(message)          IRIS_LOG_INFO(message)
#define DAI_OS_LOG_WARN(message)          IRIS_LOG_WARN(message)
#define DAI_OS_LOG_MIL(message)           IRIS_LOG_MIL(message)
#define DAI_OS_LOG_ERROR(message)         IRIS_LOG_ERROR(message)
#define DAI_OS_LOG_FATAL(message)         IRIS_LOG_FATAL(message)

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_SetDetachState(SYSTEMUTIL_THR_Thread_t * thread,
                                            uint32_t state)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                        SYSTEMUTIL_THR_Thread_t * thread,
                        const char *filename,
                        const char *thread_name )
{
    thread->prio = 5;
    thread->stacksize = (16 * 1024);  /* 16K is the default in our STB platforms */
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_Create (
                        SYSTEMUTIL_THR_Thread_t * thread,
                        const char *thread_name,
                        void *(*start_routine) (void *arg),
                        void *arg,
                        SYSTEMUTIL_CTX_Context ctx )
{
    SYSTEM_STATUS ret_stat = SYSTEMUTIL_STATUS_OK;
    int result;
    pthread_attr_t attr;
    uint32_t stackSize = 0;
    uint32_t alignedSize = 0U;
#ifndef DAI_DISABLE_REALTIME_THREAD_SCHEDULING
    struct sched_param schedParam;
#endif

    do
    {
        /* Validate parameters */
        if(start_routine == NULL || thread == NULL || thread->prio <= 0)
        {
            DAI_OS_LOG_FATAL(("Invalid input parameter"));
            ret_stat = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
            break;
        }

        result = pthread_attr_init(&attr);
        if(result != DAI_OS_POSIX_OK)
        {
            DAI_OS_LOG_FATAL(("pthread_attr_init failed [result:%d errno:%d - %s]",
                            result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

#ifndef DAI_DISABLE_REALTIME_THREAD_SCHEDULING
        result = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
        if(result != DAI_OS_POSIX_OK)
        {
            DAI_OS_LOG_FATAL(("pthread_attr_setinheritsched failed [result:%d errno:%d - %s]",
                              result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        result = pthread_attr_getschedparam(&attr, &schedParam);
        if(result != DAI_OS_POSIX_OK)
        {
            DAI_OS_LOG_FATAL(("pthread_attr_getschedparam failed [result:%d errno:%d - %s]", result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }
        result = pthread_attr_setschedpolicy(&attr, SCHED_RR);
        if(result != DAI_OS_POSIX_OK)
        {
            DAI_OS_LOG_FATAL(("pthread_attr_setschedpolicy failed [result:%d errno:%d - %s]", result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        schedParam.sched_priority = params.priority;
        result = pthread_attr_setschedparam(&attr, &schedParam);
        if(result != DAI_OS_POSIX_OK)
        {
            DAI_OS_LOG_FATAL(("pthread_attr_setschedparam failed [result:%d errno:%d - %s]", result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }
#endif /* !DAI_DISABLE_REALTIME_THREAD_SCHEDULING */

        /* Check if stack size is valid */
        if (thread->stacksize < STACK_SIZE_MIN)
        {
            DAI_OS_LOG_WARN(("stacksize %u is less than STACK_SIZE_MIN(%u), "
                            "setting stack_size = [%u]",
                            thread->stacksize, STACK_SIZE_MIN, STACK_SIZE_MIN));
            stackSize = STACK_SIZE_MIN;
        }
        else
        {
            stackSize = thread->stacksize;
        }

        /* Align stack size to a multiple of page size, assumed to be a power of two */
        alignedSize = ADDR_ALIGN(stackSize, PAGESIZE);
        if (stackSize != alignedSize)
        {
            DAI_OS_LOG_WARN(("Stack size is not a multiple of page size - will be rounded alignedSize [%lu]", alignedSize));
            stackSize = alignedSize;
        }

        thread->stacksize = stackSize;

        DAI_OS_LOG_INFO(("PAGESIZE %u, STACK_SIZE_MIN %u, stacksize %u",
                        PAGESIZE, STACK_SIZE_MIN, thread->stacksize));

        if (0 != pthread_attr_setstacksize(&attr, thread->stacksize))
        {
            DAI_OS_LOG_FATAL(("pthread_attr_setinheritsched failed [result:%d errno:%d - %s]",
                              result, errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        if (pthread_create(&(thread->oThreadId), &attr, start_routine, arg) != 0)
        {
            DAI_OS_LOG_FATAL(("pthread_create failed [errno:%d - %s]",
                            errno, strerror(errno)));
            ret_stat = SYSTEMUTIL_STATUS_FAILED;
        }

        pthread_attr_destroy(&attr);

    } while(0);

    return ret_stat;
}

SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t * thread,
                                void **thread_return)
{
    (void) pthread_join(thread->oThreadId, thread_return);

    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_Init(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_Term(void)
{
    return SYSTEMUTIL_STATUS_OK;
}