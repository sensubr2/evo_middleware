#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "systemutil_thread.h"
#include "avcu_api.h"

SYSTEM_STATUS AVCU_COMMON_MutexLock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    return mock().returnIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_COMMON_MutexUnlock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    return mock().returnIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
	return AVCU_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
	return AVCU_API_STATUS_OK;
}

}

