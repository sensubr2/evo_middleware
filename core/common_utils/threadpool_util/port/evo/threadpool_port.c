/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Threadpool_Util
*  Task/Module Name    : Internal Functions
*  File Name           : threadpool_int.h
*  Author              : Lokesh B
*  Originated          : 15-Apr-2015
*
*  Description         : Internal module functions.
*
******************************************************************************/
#include <stdint.h>
#include <assert.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "system_common.h"

#include "threadpool_log.h"
#include "threadpool_api.h"
#include "threadpool_int.h"

static int tp_pthread_mutex_init (  THREADPOOL_API_POOLHANDLE pool_handle,
                                    tp_pthread_mutex_t *mutex,
                                    tp_pthread_mutexattr_t *attr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_mutex_init");
    THREADPOOL_LOG_FN_ENTRY();

    assert(pool_p != NULL);
    status = SYSTEMUTIL_THR_MutexInit(mutex, NULL, pool_p->pool_context);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_mutex_init failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_mutex_lock (tp_pthread_mutex_t *mutex)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_mutex_lock");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_MutexLock(mutex);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_mutex_lock failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_mutex_unlock (tp_pthread_mutex_t *mutex)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_mutex_unlock");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_MutexUnlock(mutex);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_mutex_unlock failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_mutex_destroy (tp_pthread_mutex_t *mutex)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_mutex_destroy");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_MutexDestroy(mutex);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_mutex_destroy failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_init (tp_pthread_cond_t *cond, tp_pthread_condattr_t *attr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_init");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondInit(cond, NULL);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_init failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_destroy (tp_pthread_cond_t *cond)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_destroy");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondDestroy(cond);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_destroy failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_signal (tp_pthread_cond_t *cond)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_signal");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondSignal(cond);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_signal failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_broadcast (tp_pthread_cond_t *cond)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_broadcast");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondBroadcast(cond);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_broadcast failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_wait (tp_pthread_cond_t *cond, tp_pthread_mutex_t *mutex)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_wait");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondWait(cond, mutex);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_wait failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cond_timedwait (tp_pthread_cond_t *cond, tp_pthread_mutex_t *mutex, const struct timespec *ts)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_cond_timedwait");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_CondTimedWait(cond, mutex, ts);
    if (SYSTEM_STATUS_NOT_OK == SYSTEM_STATUS_GET_STATUS(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_cond_timedwait failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_attr_init (tp_pthread_attr_t *attr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_attr_init");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_InitThreadParam((SYSTEMUTIL_THR_Thread_t *)attr);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_attr_init failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_attr_destroy (tp_pthread_attr_t *attr)
{
    return SYSTEM_STATUS_OK;
}

static int tp_pthread_attr_setstacksize (tp_pthread_attr_t *attr, size_t stacksize)
{
    return SYSTEM_STATUS_OK;
}

static int tp_pthread_attr_setdetachstate (tp_pthread_t *thread, int state)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_attr_setdetachstate");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_SetDetachState(thread, state);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_attr_setdetachstate failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_create (THREADPOOL_API_POOLHANDLE pool_handle, tp_pthread_t *thread, tp_pthread_attr_t *attr, THREADPOOL_JOB_FUNC func, void *args)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_create");
    THREADPOOL_LOG_FN_ENTRY();

    assert(pool_p != NULL);

    thread->prio = pool_p->thread_priority;
    thread->stacksize = pool_p->pool->attr.stackSize;
    status = SYSTEMUTIL_THR_Create(thread, pool_p->pool->name, func, args, pool_p->pool_context);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_create failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static tp_pthread_t tp_pthread_self (void)
{
    return SYSTEMUTIL_THR_Self();
}

static int tp_pthread_detach (tp_pthread_t *thread)
{
    return SYSTEM_STATUS_OK;
}

static int tp_pthread_join (tp_pthread_t *thread, void **ret)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    THREADPOOL_DECLARE_FUNCTION("tp_pthread_join");
    THREADPOOL_LOG_FN_ENTRY();

    status = SYSTEMUTIL_THR_Join(thread, ret);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        THREADPOOL_LOG_ERROR(("tp_pthread_join failed with %d status", SYSTEM_STATUS_GET_STATUS(status)));
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return SYSTEM_STATUS_GET_STATUS(status);
}

static int tp_pthread_cleanup_thread (void)
{
    int stat;
    SYSTEMUTIL_THR_Exit((void *)&stat);
    return SYSTEM_STATUS_OK;
}

THREADPOOL_OSPORT_t g_tp_port_apis =
{
    /* mutexes functions */
    tp_pthread_mutex_init,
    tp_pthread_mutex_lock,
    tp_pthread_mutex_unlock,
    tp_pthread_mutex_destroy,
    /* conditional variable functions */
    tp_pthread_cond_init,
    tp_pthread_cond_destroy,
    tp_pthread_cond_signal,
    tp_pthread_cond_broadcast,
    tp_pthread_cond_wait,
    tp_pthread_cond_timedwait,
    /* thread functions */
    tp_pthread_attr_init,
    tp_pthread_attr_destroy,
    tp_pthread_attr_setstacksize,
    tp_pthread_attr_setdetachstate,
    tp_pthread_create,
    tp_pthread_self,
    tp_pthread_detach,
    tp_pthread_join,
    tp_pthread_cleanup_thread
};

