#include "system_common.h"
#include "systemconfig.h"
#include "ThreadPool.h"
#include "FreeList.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "diag_log.h"


int THREAD_POOL_InitializeThreadPool(void)
{
	return 0;
}

int32_t THREAD_POOL_TermThreadPool(void)
{
	return 0;
}

int THREAD_POOL_JobInit(ThreadPoolJob *job, start_routine func, void *arg)
{
	return 0;
}

int THREAD_POOL_JobSetFreeFunction(ThreadPoolJob *job, free_routine func)
{
	return 0;
}

int THREAD_POOL_JobSetPriority(ThreadPoolJob *job, ThreadPriority priority)
{
	return 0;
}

void *THREAD_POOL_GetThreadPooldata(void)
{
	return NULL;
}

int THREAD_POOL_Add(ThreadPool *tp, ThreadPoolJob *job, int *jobId)
{
	return 0;
}

SYSTEM_STATUS THREAD_POOL_RetrieveConfigParams(const SYSTEMCONFIG_HANDLE * cfg_file_handle)
{
	return SYSTEM_STATUS_OK;
}
