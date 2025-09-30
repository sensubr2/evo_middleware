/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL-EVO
*  Task/Module Name : IRIS-IMPL utils
*  File Name        : iris-impl-util-watchdog.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file implements IRIS_IMPL_UTIL_WATCHDOG which provides a
*                     simple watchdog mechanism.
*                     This is a copy of watchdog.cpp code in mediastreamer
*                     with below simplifications,
*                     * -WATCHDOG- ERROR log is printed once every given
*                       op_error_timeout. MediaStreamer supports a timeout
*                       factor which is increased exponentially which allows
*                       smaller 'op_error_timeout' values without flooding
*                       the logs.
*                     * -WATCHDOG- WARN log is printed only during EndOp
*                       if the operation took more than 'op_warn_timeout' and
*                       less than 'op_error_timeout'. This allows us to set
*                       alarm once for 'op_error_timeout' and cancel it in
*                       EndOp which avoids race conditions and also avoids
*                       having to set alarm from DAI-ALARM callback.
*                     * We maintain one DAI_ALARM_HANDLE per IRIS_IMPL_UTIL_WATCHDOG
*                       registered by clients. It should be possible to
*                       optimise this by having a single ALARM if required.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library includes */
#include <time.h>                   /* For 'struct tm' */

/* HDI includes */
#include "type.h"                   /* For 'TAG' */

/* API includes */
#include "apitype.h"
#include "apirtc.h"

/* CMCF includes */
#include "systemutil_thread.h"      /* For SYSTEMUTIL_THR_Mutex_t */

#include "iris-impl-util-watchdog.h"

#include "iris-impl-types.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-time-utils.h"    /* For IRIS_IMPL_UTIL_GetMonotonicTimeInMs */


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_IMPL_logging_id

/*********************************************************************************/
/* Own macro added purposefully to be easier to change if required in future     */
/*********************************************************************************/
#define WATCHDOG_DECLARE_FUNCTION(function)           IRIS_LOG_DECLARE_FUNC(function)
#define WATCHDOG_LOG_FN_ENTRY(function)               IRIS_LOG_FN_ENTRY(function)
#define WATCHDOG_LOG_FN_EXIT(status)                  IRIS_LOG_FN_EXIT(status)
#define WATCHDOG_LOG_CB_ENTRY()                       IRIS_LOG_CB_ENTRY()
#define WATCHDOG_LOG_CB_EXIT(status)                  IRIS_LOG_CB_EXIT(status)
#define WATCHDOG_LOG_PARAMS(message)                  IRIS_LOG_PARAMS(message)
#define WATCHDOG_LOG_RETURN(message)                  IRIS_LOG_RETURN(message)
#define WATCHDOG_LOG_EVENT(message)                   IRIS_LOG_EVENT(message)
#define WATCHDOG_LOG_INFO(message)                    IRIS_LOG_INFO(message)
#define WATCHDOG_LOG_WARN(message)                    IRIS_LOG_WARN(message)
#define WATCHDOG_LOG_MIL(message)                     IRIS_LOG_MIL(message)
#define WATCHDOG_LOG_ERROR(message)                   IRIS_LOG_ERROR(message)
#define WATCHDOG_LOG_FATAL(message)                   IRIS_LOG_FATAL(message)
#define WATCHDOG_LOG_ASSERT_EQUAL(actual, expected)   IRIS_LOG_ASSERT_EQUAL(actual, expected);

/**
 * @brief Maximum number of threads supported by watchdog, this value needs to
 * enlarged if more watchdogs are added
 */
#define MAX_WATCHDOG_ENTRIES (2u)

/**
 * @brief We check all uncompleted operations every few seconds. We pick a larger
 *        time interval to avoid overloading ALARM component.
 */
#define WATCHDOG_CHECK_INTERVAL_MS  (2000u)

/* The error logging period grows exponentially, up to this limit */
#define MAX_EXPONENTIAL_PERIOD      (30000u)

/**
 * @brief A single entry in the watchdog module's array. An entry such as this
 * will be held for each thread registering with the watchdog.
 */
typedef struct _WATCHDOG_ENTRY
{
    const char* p_name;             /*!< @brief name of watchdog, for debug prints */

    const char* p_op_name;          /*!< @brief name of operation, for debug prints */
    uint32_t    op_start_time;      /*!< @brief start time of current operation,
                                                is valid only if rigtmost bit is 1*/
    int         op_warn_timeout;    /*!< @brief max time for operation to end,
                                                if operation is running for longer than
                                                this time, a warning will be printed. */
    int         op_error_timeout;   /*!< @brief max time for operation to end,
                                                if operation is running for longet than
                                                this time, an Assert will be raised. */
    int         op_timeout_factor;  /*!< @brief multiply the min time to elapse before
                                                next error print by the current factor.
                                                Grows exponentially for errors.
                                                Only valid when p_op_name not NULL */
} WATCHDOG_ENTRY;


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/*!< @brief  Array of all watchdog entries  */
static WATCHDOG_ENTRY f_watchdog_entries[MAX_WATCHDOG_ENTRIES];

static uint32_t f_init_ref_count = 0u;

static ULONG f_periodic_check_timer_id;
static int f_periodic_check_timer_ref_count = 0;

/* mutex used for protecting all above data structures from multi-thread access */
static SYSTEMUTIL_THR_Mutex_t f_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void iris_impl_util_Watchdog_AlarmCallback(ULONG timer_id, TAG user_data);
static void iris_impl_util_Watchdog_DumpEntries(void);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Init(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMUTIL_STATUS_FAILED;

    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_Init");

    if (!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMUTIL_THR_MutexLock(&f_lock))))
    {
        WATCHDOG_LOG_FATAL(("SYSTEMUTIL_THR_MutexLock() failed with 0x%08X", sys_stat));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        f_init_ref_count++;

        if (!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMUTIL_THR_MutexUnlock(&f_lock))))
        {
            WATCHDOG_LOG_FATAL(("SYSTEMUTIL_THR_MutexUnlock() failed with 0x%08X",
                                sys_stat));
        }
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Term(void)
{
    IRIS_IMPL_STATUS ret_status = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS sys_stat = SYSTEMUTIL_STATUS_FAILED;

    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_Term");

    if (!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMUTIL_THR_MutexLock(&f_lock))))
    {
        WATCHDOG_LOG_FATAL(("SYSTEMUTIL_THR_MutexLock() failed with 0x%08X",
                            sys_stat));
    }
    else
    {
        if (f_init_ref_count == 0)
        {
            WATCHDOG_LOG_ERROR(("IRIS_IMPL_UTIL_WATCHDOG_Term() called before IRIS_IMPL_UTIL_WATCHDOG_Init()"));
        }
        else
        {
            if (f_init_ref_count == 1u)
            {
                /* Last client, so do cleanup of resources if any */
            }

            f_init_ref_count--;
            ret_status = IRIS_IMPL_STATUS_OK;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMUTIL_THR_MutexUnlock(&f_lock))))
        {
            WATCHDOG_LOG_FATAL(("SYSTEMUTIL_THR_MutexUnlock() failed with 0x%08X",
                                sys_stat));
        }
    }

    return ret_status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Register(const char* p_watchdog_name,
                                        int op_warn_timeout,
                                        int op_error_timeout,
                                        IRIS_IMPL_UTIL_WATCHDOG_HANDLE *p_handle)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_NO_SPACE;
    uint32_t idx = 0u;

    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_Register");

    (void) SYSTEMUTIL_THR_MutexLock(&f_lock);

    for (idx = 0u; idx < MAX_WATCHDOG_ENTRIES; idx++)
    {
        if (f_watchdog_entries[idx].p_name == NULL)
        {
            *p_handle = idx;
            ret_stat = IRIS_IMPL_STATUS_OK;
            break;
        }
    }

    if (IRIS_IMPL_STATUS_OK == ret_stat)
    {
        f_watchdog_entries[*p_handle].p_name = p_watchdog_name;
        f_watchdog_entries[*p_handle].op_warn_timeout = op_warn_timeout;
        f_watchdog_entries[*p_handle].op_error_timeout = op_error_timeout;
        f_watchdog_entries[*p_handle].p_op_name = NULL;

        WATCHDOG_LOG_INFO(("-WATCHDOG- added watchdog %s, op_warn_timeout = %d, op_error_timeout = %d, handle = %d",
                           f_watchdog_entries[*p_handle].p_name,
                           f_watchdog_entries[*p_handle].op_warn_timeout,
                           f_watchdog_entries[*p_handle].op_error_timeout,
                           *p_handle));

        if (0u == f_periodic_check_timer_ref_count)
        {
            STATUS call_stat = NOT_OK;

            /* Set an alarm to check all watchdogs every few milliseconds */
            call_stat = APISetTimerCallback(WATCHDOG_CHECK_INTERVAL_MS,
                                            NULL, iris_impl_util_Watchdog_AlarmCallback,
                                            &f_periodic_check_timer_id);
            if (OK != call_stat)
            {
                WATCHDOG_LOG_FATAL(("-WATCHDOG- Failed to set alarm for watchdog"));
            }
            else
            {
                f_periodic_check_timer_ref_count++;
            }
        }
        else
        {
            f_periodic_check_timer_ref_count++;
        }
    }
    else
    {
        WATCHDOG_LOG_FATAL(("-WATCHDOG- Maximum watchdog reached. See list below"));
        iris_impl_util_Watchdog_DumpEntries();
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&f_lock);

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_UnRegister(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle)
{
    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_UnRegister");

    (void) SYSTEMUTIL_THR_MutexLock(&f_lock);

    WATCHDOG_LOG_INFO(("-WATCHDOG- removing watchdog %s with handle = %d",
                       f_watchdog_entries[handle].p_name, handle));
    f_watchdog_entries[handle].p_name = NULL;

    f_periodic_check_timer_ref_count--;
    if (0 == f_periodic_check_timer_ref_count)
    {
        if (OK != APIClearTimerCallback(f_periodic_check_timer_id))
        {
            WATCHDOG_LOG_FATAL(("-WATCHDOG- APIClearTimerCallback() FAILED"));
        }
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&f_lock);

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
void IRIS_IMPL_UTIL_WATCHDOG_BeginOp(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle, const char* p_op_name)
{
    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_BeginOp");

    if (f_watchdog_entries[handle].p_op_name)
    {
        WATCHDOG_LOG_FATAL(("-WATCHDOG- watchdog '%s' has op '%s' already in progress !!!",
                            f_watchdog_entries[handle].p_name,
                            f_watchdog_entries[handle].p_op_name));
    }
    else
    {
        f_watchdog_entries[handle].op_start_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
        f_watchdog_entries[handle].p_op_name = p_op_name;

        /* initially don't limit the prints */
        f_watchdog_entries[handle].op_timeout_factor = 1;
    }
}

/*============================================================================*/
void IRIS_IMPL_UTIL_WATCHDOG_EndOp(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle)
{
    WATCHDOG_DECLARE_FUNCTION("IRIS_IMPL_UTIL_WATCHDOG_EndOp");

    uint32_t time_taken = (IRIS_IMPL_UTIL_GetMonotonicTimeInMs() -
                                    f_watchdog_entries[handle].op_start_time);

    if (time_taken >= f_watchdog_entries[handle].op_error_timeout)
    {
        WATCHDOG_LOG_ERROR(("-WATCHDOG- watchdog '%s' op '%s' started at %u took %u ms to complete, halt value %u",
                            f_watchdog_entries[handle].p_name, f_watchdog_entries[handle].p_op_name,
                            f_watchdog_entries[handle].op_start_time, time_taken,
                            f_watchdog_entries[handle].op_error_timeout));
    }
    else if (time_taken >= f_watchdog_entries[handle].op_warn_timeout)
    {
        WATCHDOG_LOG_WARN(("-WATCHDOG- watchdog '%s' op '%s' started at %u took %u ms to complete, warn value %u",
                           f_watchdog_entries[handle].p_name, f_watchdog_entries[handle].p_op_name,
                           f_watchdog_entries[handle].op_start_time, time_taken,
                           f_watchdog_entries[handle].op_warn_timeout));
    }
    else
    {
        /* All good */
    }

    f_watchdog_entries[handle].p_op_name = NULL;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void iris_impl_util_Watchdog_AlarmCallback(ULONG timer_id, TAG user_data)
{
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
    uint32_t idx;

    WATCHDOG_DECLARE_FUNCTION("iris_impl_util_Watchdog_AlarmCallback");

    for (idx = 0u; ((idx < MAX_WATCHDOG_ENTRIES) &&
                    (f_watchdog_entries[idx].p_name != NULL)); idx++)
    {
        /* copy the entry to prevent race condition from EndOp() which runs on
         * client thread */
        WATCHDOG_ENTRY entry = f_watchdog_entries[idx];

        if (entry.p_op_name != NULL)
        {
            /* Take time after copy to avoid start_time being greater than current_time */
            uint32_t current_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
            uint32_t time_taken = current_time - entry.op_start_time;

            if (time_taken > entry.op_error_timeout * entry.op_timeout_factor)
            {
                WATCHDOG_LOG_ERROR(("-WATCHDOG- watchdog '%s' started op '%s' at "
                                    "time %u, time diff = %u, halt value %u",
                                    entry.p_name, entry.p_op_name, entry.op_start_time,
                                    time_taken, entry.op_error_timeout));

                /* Beginning from first error print, we enlarge timeout exponentially.
                 * There is a race condition here that op_timeout_factor could be
                 * inconsistent if EndOp and BeginOp happens one after another
                 * very quickly. But the worst that could happen is that error
                 * prints for a stuck call only start after MAX_EXPONENTIAL_PERIOD
                 * so this is considered as not a problem.
                 */
                if (MAX_EXPONENTIAL_PERIOD > time_taken)
                {
                    f_watchdog_entries[idx].op_timeout_factor *= 2;
                }
                else
                {
                    /* once reached MAX_EXPONENTIAL_PERIOD, factor grows linearly */
                    f_watchdog_entries[idx].op_timeout_factor +=
                                (uint32_t)(MAX_EXPONENTIAL_PERIOD / entry.op_error_timeout);
                }
            }
        }
    }

    (void) SYSTEMUTIL_THR_MutexLock(&f_lock);

    if (f_periodic_check_timer_ref_count)
    {
        STATUS call_stat = NOT_OK;

        /* Set an alarm to check all watchdogs again after few milliseconds */
        call_stat = APISetTimerCallback(WATCHDOG_CHECK_INTERVAL_MS,
                                        NULL, iris_impl_util_Watchdog_AlarmCallback,
                                        &f_periodic_check_timer_id);
        if (OK != call_stat)
        {
            WATCHDOG_LOG_FATAL(("-WATCHDOG- Failed to set alarm for watchdog"));
        }
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&f_lock);

#endif
}

/*---------------------------------------------------------------------------*/
static void iris_impl_util_Watchdog_DumpEntries(void)
{
    uint32_t idx;

    for (idx = 0u; idx < MAX_WATCHDOG_ENTRIES; idx++)
    {
        WATCHDOG_LOG_WARN(("idx %u: %s", idx, f_watchdog_entries[idx].p_name));
    }
}
