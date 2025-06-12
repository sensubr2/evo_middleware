#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_common.h"
}

SYSTEM_STATUS AVCU_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
	return AVCU_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
	return AVCU_API_STATUS_OK;
}
