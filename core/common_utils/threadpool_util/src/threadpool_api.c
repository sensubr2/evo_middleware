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
*  Task/Module Name    : API Functions
*  File Name           : threadpool_api.h
*  Author              : Lokesh B
*  Originated          : 15-Apr-2015
*
*  Description         : This file provides the api's for threadpool utility.
*
******************************************************************************/
#include <stdint.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "system_common.h"

#include "threadpool_log.h"
#include "threadpool_api.h"
#include "threadpool_int.h"

/* ThreadPool Diag log segment id */
DIAG_LOG_uiSegmentId_t  g_tp_diag_segment_id = DIAG_LOG_INVALID_SEGMENTID;

/* ThreadPool Port APIs */
extern THREADPOOL_OSPORT_t g_tp_port_apis;

static int THREADPOOL_INT_PrintMsg(char *msg)
{
    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_INT_PrintMsg");
    THREADPOOL_LOG_FN_ENTRY();

    /* Keep lint happy */
    msg = msg;
    THREADPOOL_LOG_INFO1(("%s", msg));

    THREADPOOL_LOG_FN_EXIT(THREADPOOL_API_STATUS_OK);
    return 0;
}

static int THREADPOOL_INT_PrintErr(char *msg)
{
    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_INT_PrintMsg");
    THREADPOOL_LOG_FN_ENTRY();

    /* Keep lint happy */
    msg = msg;
    THREADPOOL_LOG_INFO1(("%s", msg));

    THREADPOOL_LOG_FN_EXIT(THREADPOOL_API_STATUS_OK);
    return 0;
}

/*******************************************************************************
 *  Function Name : THREADPOOL_API_Init
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise threadpool component.
 *                  - Any DIAG component shall be initialised
 *                  - Any default CONFIG params shall be read
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             This interface must be called before using the other
 *                  interfaces.
 *
 * @post            Threadpool interfaces are ready for use.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_Init (void)
{
    THREADPOOL_API_STATUS status = THREADPOOL_API_STATUS_NOT_OK;

    if(!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_Init()))
    {
#if defined(PRINTF_SUPPORTED)
        /* Using "printf", as log system may not have initialised */
        printf ("%s %d | DIAG_LOG_Init() failed with status: 0x%08X\n",
                    __FILE__, __LINE__, status);
#endif
        /* This statement is to avoid empty block in case of release mode */
        status = THREADPOOL_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_RegisterTraceSegment(
                                                    (const char *)THREADPOOL_COMP_NAME,
                                                    (ULONG)strlen((const char *)THREADPOOL_COMP_NAME),
                                                    NULL,
                                                    &g_tp_diag_segment_id)))
    {
#if defined(PRINTF_SUPPORTED)
        /* Using "printf", as log system may not have initialised */
        printf ("%s %d | DIAG_LOG_RegisterTraceSegment() failed with status: 0x%08X\n",
                    __FILE__, __LINE__, status);
#endif
        /* This statement is to avoid empty block in case of release mode */
        status = THREADPOOL_API_STATUS_NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : THREADPOOL_API_Term
 ******************************************************************************/
/*!
 * @brief           This interface is used to terminate threadpool component.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            Threadpool component is terminated.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_Term (void)
{
    return (THREADPOOL_API_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : THREADPOOL_API_CreatePool
 ******************************************************************************/
/*!
 * @brief           This interface is used to create a threadpool that is
 *                  requested by any client.
 *                  It's the client responsiblity to attach/provide valid memory
 *                  allocation api's.
 *
 * @param[in]       pool_params         - parameters related to pool that is
 *                                        being requested to be created.
 *
 * @param[out]      pool_handle         - A valid pool shall be created and
 *                                        pool_handle shall be used to perform
 *                                        all other jobs.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            A valid pool will be initialised & created.
 *
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
typedef void * (*MEM_ALLOCATE) (size_t size);
#endif /*  ENABLE_LP64_SUPPORT */

THREADPOOL_API_STATUS THREADPOOL_API_CreatePool (
                            THREADPOOL_API_POOLPARAMS   *pool_params,
                            THREADPOOL_API_POOLHANDLE   *pool_handle)
{
    THREADPOOL_API_STATUS status = THREADPOOL_API_STATUS_NOT_OK;
    THREADPOOL_MGR_t      *pool_ele = NULL;
    int                   ret = 0;

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_API_CreatePool");
    THREADPOOL_LOG_FN_ENTRY();
#ifdef ENABLE_LP64_SUPPORT
    ThreadPool * threadpool;
    MEM_ALLOCATE    mem_allocate;
#endif /*  ENABLE_LP64_SUPPORT */

    do
    {
        assert(pool_params != NULL);
        assert(pool_params->mem_alloc != NULL);
        assert(pool_params->mem_free != NULL);

        pool_ele = (THREADPOOL_MGR_t *) pool_params->mem_alloc(sizeof(THREADPOOL_MGR_t));
        if (NULL == pool_ele)
        {
            THREADPOOL_LOG_FATAL(("Memory allocation failed"));
            break;
        }

        *pool_handle = (THREADPOOL_API_POOLHANDLE) pool_ele;
#ifdef ENABLE_LP64_SUPPORT
        /* this changes is done to resolve -Wpointer-to-int-cast warning for 64 bit system*/
        mem_allocate = pool_params->mem_alloc;
        pool_ele->pool = mem_allocate(sizeof(ThreadPool));
#else
        pool_ele->pool = (ThreadPool *) pool_params->mem_alloc(sizeof(ThreadPool));
#endif /*  ENABLE_LP64_SUPPORT */

        if (NULL == pool_ele->pool)
        {
            THREADPOOL_LOG_FATAL(("Memory allocation failed"));
            break;
        }

        /* Initialise pool element from pool parameters */
        sprintf(pool_ele->pool->name, pool_params->pool_name);
        pool_ele->mem_alloc = pool_params->mem_alloc;
        pool_ele->mem_free = pool_params->mem_free;

        /* Initialie PORT APIs */
        pool_ele->port_apis = &g_tp_port_apis;

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&pool_ele->pool_context,
                                                             (SYSTEMUTIL_CTX_AllocMemFunc)pool_params->mem_alloc,
                                                             (SYSTEMUTIL_CTX_FreeMemFunc)pool_params->mem_free,
                                                             (SYSTEMUTIL_CTX_PrintMsgFunc)THREADPOOL_INT_PrintMsg,
                                                             (SYSTEMUTIL_CTX_PrintErrFunc)THREADPOOL_INT_PrintErr)))
        {
            status = THREADPOOL_API_STATUS_NOT_OK;
            THREADPOOL_LOG_ERROR(("Failed in SYSTEMUTIL_CTX_ContextCreate"));
            /* Free the allocated memory */
            pool_params->mem_free(pool_ele->pool);
            pool_params->mem_free(pool_ele);
            break;
        }

        /* Init Default Attributes */
        (void) THREADPOOL_INT_AttrInit(&pool_ele->pool->attr);

        /* Override default attributes with given attributes if any */
        if (pool_params->pool_attr->params)
        {
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_MINTHREADS)
            {
                (void)THREADPOOL_INT_AttrSetMinThreads(&pool_ele->pool->attr, pool_params->pool_attr->minThreads);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_MAXTHREADS)
            {
                (void)THREADPOOL_INT_AttrSetMaxThreads(&pool_ele->pool->attr, pool_params->pool_attr->maxThreads);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_THREADPRIO)
            {
                pool_ele->thread_priority = pool_params->pool_attr->threadprio;
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_STACKSIZE)
            {
                (void)THREADPOOL_INT_AttrSetStackSize(&pool_ele->pool->attr, pool_params->pool_attr->stackSize);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_JOBSPERTHREAD)
            {
                (void)THREADPOOL_INT_AttrSetJobsPerThread(&pool_ele->pool->attr, pool_params->pool_attr->jobsPerThread);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_MAXIDLETIME)
            {
                (void)THREADPOOL_INT_AttrSetMaxIdleTime(&pool_ele->pool->attr, pool_params->pool_attr->maxIdleTime);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_MAXJOBSTOTAL)
            {
                (void)THREADPOOL_INT_AttrSetMaxJobsTotal(&pool_ele->pool->attr, pool_params->pool_attr->maxJobsTotal);
            }
            if (pool_params->pool_attr->params & THREADPOOL_ATTR_STARVATIONTIME)
            {
                (void)THREADPOOL_INT_AttrSetStarvationTime(&pool_ele->pool->attr, pool_params->pool_attr->starvationTime);
            }
        }

        /* Init pool */
        ret = THREADPOOL_INT_Init(*pool_handle);
        if (ret != 0)
        {
            THREADPOOL_LOG_ERROR(("THREADPOOL_INT_Init Failed = %d", ret));
            break;
        }

        THREADPOOL_LOG_INFO1(("THREADPOOL_INT_Init Init Success"));
        status = THREADPOOL_API_STATUS_OK;

    } while (0);

    THREADPOOL_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : THREADPOOL_API_DestroyPool
 ******************************************************************************/
/*!
 * @brief           This interface is used to destroy a threadpool that is
 *                  already created.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[out]      None
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            pool will be destroyed.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_DestroyPool (
                            THREADPOOL_API_POOLHANDLE   pool_handle)
{
    THREADPOOL_API_STATUS status = THREADPOOL_API_STATUS_NOT_OK;
    THREADPOOL_MGR_t      *pool_ele = (THREADPOOL_MGR_t *) pool_handle;

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_API_DestroyPool");
    THREADPOOL_LOG_FN_ENTRY();

    assert(pool_ele != NULL);

    if (0 == THREADPOOL_INT_Shutdown(pool_handle))
    {
        pool_ele->mem_free(pool_ele->pool);
        pool_ele->mem_free(pool_ele);
        status = THREADPOOL_API_STATUS_OK;
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : THREADPOOL_API_AddJob
 ******************************************************************************/
/*!
 * @brief           This interface is used to create a job in a valid threadpool.
 *                  Job will be run as soon as possible.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[in]       priority            - Job priority, see #THREADPOOL_JOB_PRIORITY.
 *
 * @param[in]       start_func          - function to run, must be valid.
 *
 * @param[in]       arg                 - argument to pass to function.
 *
 * @param[in]       free_func           - free function to free the arg parameter,
 *                                        pass NULL if managed by client.
 *
 * @param[out]      job_handle          - a valid job_handle.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised & a valid is created.
 *
 * @post            Job is created successfully.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_AddJob (
                            THREADPOOL_API_POOLHANDLE   pool_handle,
                            THREADPOOL_JOB_PRIORITY     priority,
                            THREADPOOL_JOB_FUNC         start_func,
                            void                        *arg,
                            THREADPOOL_JOB_FREE_FUNC    free_func,
                            THREADPOOL_API_JOB_HANDLE   *job_handle)
{
    THREADPOOL_API_STATUS status = THREADPOOL_API_STATUS_OK;
    THREADPOOL_MGR_t      *pool_ele = (THREADPOOL_MGR_t *) pool_handle;
    int                   jobId = 0;
    ThreadPoolJob         job = {0};
    ThreadPool            *tp = pool_ele->pool;

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_API_AddJob");
    THREADPOOL_LOG_FN_ENTRY();

    assert(pool_ele != NULL);

    job.arg = arg;
    job.free_func = free_func;
    job.func = start_func;
    job.priority = (int) priority;

    if (0 != THREADPOOL_INT_Add(pool_handle, tp, &job, &jobId))
    {
        THREADPOOL_LOG_ERROR(( "Add Job failed" ));
        status = THREADPOOL_API_STATUS_NOT_OK;
    }
    else
    {
        *job_handle = jobId;
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : THREADPOOL_API_RemoveJob
 ******************************************************************************/
/*!
 * @brief           This interface is used to remove a job from a valid threadpool.
 *                  Can only remove jobs which are not currently running.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[in]       priority            - Job priority, see #THREADPOOL_JOB_PRIORITY.
 *
 * @param[in]       start_func          - function to run, must be valid.
 *
 * @param[in]       arg                 - argument to pass to function.
 *
 * @param[out]      None
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised & a valid is created.
 *
 * @post            Job is created successfully.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_RemoveJob (
                            THREADPOOL_API_POOLHANDLE   pool_handle,
                            THREADPOOL_API_JOB_HANDLE   job_handle)
{
    THREADPOOL_API_STATUS status = THREADPOOL_API_STATUS_OK;
    THREADPOOL_MGR_t      *pool_ele = (THREADPOOL_MGR_t *) pool_handle;
    ThreadPool            *tp = pool_ele->pool;
    ThreadPoolJob         out = {0};

    THREADPOOL_DECLARE_FUNCTION("THREADPOOL_API_RemoveJob");
    THREADPOOL_LOG_FN_ENTRY();

    assert(pool_ele != NULL);

    if (0 != THREADPOOL_INT_Remove(pool_handle, tp, job_handle, &out))
    {
        THREADPOOL_LOG_ERROR(( "Remove Job failed" ));
        status = THREADPOOL_API_STATUS_NOT_OK;
    }

    THREADPOOL_LOG_FN_EXIT(status);
    return status;
}

