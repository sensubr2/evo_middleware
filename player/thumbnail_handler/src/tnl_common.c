/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/

/*CRT*/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <pthread.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

/* SYSTEM */
#include "diag_log.h"

#include "tnl_common.h"

#define TNL_COMMON_MS_TO_S (1000L)
#define TNL_COMMON_NS_TO_S (1000000000L)

SYSTEM_STATUS TNL_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_MutexInit");

    stat = SYSTEMUTIL_THR_MutexInit(pmutex, NULL, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Initialise mutex, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_MutexDestroy");

    stat = SYSTEMUTIL_THR_MutexDestroy(pmutex);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Destroy mutex, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_MutexLock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_MutexLock");

    stat = SYSTEMUTIL_THR_MutexLock(pmutex);    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Lock mutex, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_MutexUnlock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_MutexUnlock");

    stat = SYSTEMUTIL_THR_MutexUnlock(pmutex);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Lock mutex, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_CondInit(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_CondInit");

    stat = SYSTEMUTIL_SYNC_CondInit(pcond, false);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Initialise cond, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_CondDestroy(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_CondDestroy");

    stat = SYSTEMUTIL_SYNC_CondDestroy(pcond);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Destroy cond, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t * pcond,
                                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                                        uint32_t timeout_ms)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_SYNC_timespec abs_timeout;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_CondTimedWait");

    if (SYSTEMUTIL_SYNC_GetTime(&abs_timeout) == SYSTEMUTIL_STATUS_OK)
    {
      /* set seconds part of timeout */
      abs_timeout.tv_sec += ((time_t)timeout_ms/(time_t)TNL_COMMON_MS_TO_S);

      /* set nano seconds part timeout */
      abs_timeout.tv_nsec += (long)( (((long)timeout_ms%TNL_COMMON_MS_TO_S) * (TNL_COMMON_NS_TO_S/TNL_COMMON_MS_TO_S)) % TNL_COMMON_NS_TO_S );
      abs_timeout.tv_sec += (long)( (((long)timeout_ms%TNL_COMMON_MS_TO_S) * (TNL_COMMON_NS_TO_S/TNL_COMMON_MS_TO_S)) / TNL_COMMON_NS_TO_S );

      stat = SYSTEMUTIL_SYNC_CondTimedWait(pcond, pmutex, &abs_timeout);
    }

    if (stat == SYSTEMUTIL_STATUS_TIMEDOUT)
    {
        /* errno ramains with its value till another error will happens,
       thus handle ETIMEDOUT only when (err != 0) */
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to wait on conditional BY TIMEOUT"));
    }
    else
    {
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to wait on conditional semaphore, stat=%#x", stat));
    }

    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS TNL_COMMON_CondSignal(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
    SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_COMMON_CondSignal");

    stat = SYSTEMUTIL_SYNC_CondSignal(pcond);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Signal cond, stat=%#x", stat));

    EXCEPTION_HANDLER;

    return stat;
}

