#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
#include <string.h>
extern "C" {
#include "systemutil_common.h"
#include "systemutil_sync.h"
}




SYSTEM_STATUS SYSTEMUTIL_SYNC_GetTime(SYSTEMUTIL_SYNC_timespec *ts)
{
    mock().actualCall("SYSTEMUTIL_SYNC_GetTime").withOutputParameterOfType("SYSTEMUTIL_SYNC_timespec", "ts", ts);

    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_SYNC_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t* cond, SYSTEMUTIL_THR_Mutex_t* mutex, const SYSTEMUTIL_SYNC_timespec* abs_timeout)
{
    mock().actualCall("SYSTEMUTIL_SYNC_CondTimedWait").withParameterOfType("SYSTEMUTIL_SYNC_timespec", "abs_timeout",  abs_timeout);

    return SYSTEMUTIL_STATUS_OK;
}

