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
#ifndef _THREADPOOL_INT_H
#define _THREADPOOL_INT_H

#ifdef __cplusplus
extern "C" {
#endif

/*! @brief  Threadpool context */
typedef SYSTEMUTIL_CTX_Context  THREADPOOL_Context_t;

#define tp_pthread_mutex_t      SYSTEMUTIL_THR_Mutex_t
#define tp_pthread_mutexattr_t  SYSTEMUTIL_THR_MutexAttr_t
#define tp_pthread_cond_t       SYSTEMUTIL_THR_Cond_t
#define tp_pthread_condattr_t   SYSTEMUTIL_THR_CondAttr_t
#define tp_pthread_attr_t       void
#define tp_pthread_t            SYSTEMUTIL_THR_Thread_t

#include "ThreadPool.h"

typedef struct _THREADPOOL_OSPORT_
{
    /*! @brief  mutexes functions */
    int (*tp_pthread_mutex_init)        (THREADPOOL_API_POOLHANDLE pool_handle, tp_pthread_mutex_t *mutex, tp_pthread_mutexattr_t *attr);
    int (*tp_pthread_mutex_lock)        (tp_pthread_mutex_t *mutex);
    int (*tp_pthread_mutex_unlock)      (tp_pthread_mutex_t *mutex);
    int (*tp_pthread_mutex_destroy)     (tp_pthread_mutex_t *mutex);

    /*! @brief  conditional variable functions */
    int (*tp_pthread_cond_init)         (tp_pthread_cond_t *cond, tp_pthread_condattr_t *attr);
    int (*tp_pthread_cond_destroy)      (tp_pthread_cond_t *cond);
    int (*tp_pthread_cond_signal)       (tp_pthread_cond_t *cond);
    int (*tp_pthread_cond_broadcast)    (tp_pthread_cond_t *cond);
    int (*tp_pthread_cond_wait)         (tp_pthread_cond_t *cond, tp_pthread_mutex_t *mutex);
    int (*tp_pthread_cond_timedwait)    (tp_pthread_cond_t *cond, tp_pthread_mutex_t *mutex, const struct timespec *ts);

    /*! @brief  thread functions */
    int (*tp_pthread_attr_init)         (tp_pthread_attr_t *attr);
    int (*tp_pthread_attr_destroy)      (tp_pthread_attr_t *attr);
    int (*tp_pthread_attr_setstacksize) (tp_pthread_attr_t *attr, size_t stacksize);
    int (*tp_pthread_attr_setdetachstate) (tp_pthread_t *thread, int state);
    int (*tp_pthread_create)            (THREADPOOL_API_POOLHANDLE pool_handle, tp_pthread_t *thread, tp_pthread_attr_t *attr, THREADPOOL_JOB_FUNC func, void *args);
    tp_pthread_t (*tp_pthread_self)     (void);
    int (*tp_pthread_detach)            (tp_pthread_t *thread);
    int (*tp_pthread_join)              (tp_pthread_t *thread, void **ret);
    int (*tp_pthread_cleanup_thread)    (void);
} THREADPOOL_OSPORT_t;

/*! @brief  Internal threadpool structure */
typedef struct _THREADPOOL_MGR_
{
    THREADPOOL_Context_t    pool_context;               /*!< context in which port api's will execute */
    void *                  (*mem_alloc) (size_t size); /*!< malloc function to use by this threadpool */
    void                    (*mem_free) (void*);        /*!< free function to be used */
    THREADPOOL_OSPORT_t     *port_apis;                 /*!< port api's that are used */
    ThreadPool              *pool;                      /*!< internal threadpool */
    uint32_t                thread_priority;            /*!< default thread priority to use */
} THREADPOOL_MGR_t;

#ifdef __cplusplus
}
#endif

#endif /* _THREADPOOL_INT_H */

