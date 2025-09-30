#include "cloud_sync_mock_internal.h"
#include "threadpool_api.h"

THREADPOOL_API_STATUS THREADPOOL_API_Init (void)
{
    return THREADPOOL_API_STATUS_OK;
}

THREADPOOL_API_STATUS THREADPOOL_API_CreatePool (
                            THREADPOOL_API_POOLPARAMS   *pool_params,
                            THREADPOOL_API_POOLHANDLE   *pool_handle)
{
    return THREADPOOL_API_STATUS_OK;
}

THREADPOOL_API_STATUS THREADPOOL_API_AddJob (
                            THREADPOOL_API_POOLHANDLE   pool_handle,
                            THREADPOOL_JOB_PRIORITY     priority,
                            THREADPOOL_JOB_FUNC         start_func,
                            void                        *arg,
                            THREADPOOL_JOB_FREE_FUNC    free_func,
                            THREADPOOL_API_JOB_HANDLE   *job_handle)
{
    start_func(arg);
    return THREADPOOL_API_STATUS_OK;
}

THREADPOOL_API_STATUS THREADPOOL_API_DestroyPool (
                            THREADPOOL_API_POOLHANDLE   pool_handle)
{
    return THREADPOOL_API_STATUS_OK;
}

THREADPOOL_API_STATUS THREADPOOL_API_Term (void)
{
    return (THREADPOOL_API_STATUS_OK);
}

