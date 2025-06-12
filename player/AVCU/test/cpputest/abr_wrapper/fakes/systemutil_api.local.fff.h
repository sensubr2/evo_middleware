#include "fff.h"

#include <stdint.h>

EXTERN_C
#include <pthread.h>
#include "systemutil_ctx.h"
#include "systemutil_sync.h"
#include "systemutil_thread.h"
END_EXTERN_C

FAKE_VALUE_FUNCTION1(SYSTEM_STATUS,SYSTEMUTIL_SYNC_GetTime,SYSTEMUTIL_SYNC_timespec*)
FAKE_VALUE_FUNCTION3(SYSTEM_STATUS,SYSTEMUTIL_SYNC_CondTimedWait,SYSTEMUTIL_SYNC_Cond_t*,SYSTEMUTIL_THR_Mutex_t*,const SYSTEMUTIL_SYNC_timespec*)
