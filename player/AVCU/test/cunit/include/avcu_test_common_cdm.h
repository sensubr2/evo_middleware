/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _AVCU_CDM_TEST_COMMON_H_
#define _AVCU_CDM_TEST_COMMON_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <sys/wait.h>

#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "systemlocator.h"
#include "avcu_cdm_api.h"
#include "memman_api.h"
#include "avcu_client_test_cdm_common_cli_svr.h"

#define INP
#define OUTP

#define TO_STRING(...) #__VA_ARGS__
#define AVCU_CDM_TEST_END_OF_VARGS  (-1)

#define AVCU_CDM_TEST_SEM_TIMEOUT                       (5*1000) /* 5 secs */

#define AVCU_CDM_TEST_TRACE_ALL ( \
                    (uint32_t)DIAG_CMN_TRACE_ASSERT     | \
                    (uint32_t)DIAG_CMN_TRACE_FATAL      | \
                    (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                    (uint32_t)DIAG_CMN_TRACE_WARN       | \
                    (uint32_t)DIAG_CMN_TRACE_INFO       | \
                    (uint32_t)DIAG_CMN_TRACE_FN_ENTRY   | \
                    (uint32_t)DIAG_CMN_TRACE_FN_EXIT    | \
                    (uint32_t)DIAG_CMN_TRACE_EVENT      | \
                    (uint32_t)DIAG_CMN_TRACE_PARAMS     | \
                    (uint32_t)DIAG_CMN_TRACE_RETURN   )

#define AVCU_CDM_TEST_NAME                      "AVCU_CDM_TEST"   /*!< \brief Name of the AVCU CDM component */
#define AVCU_CDM_TEST_LOGGING_ID                AVCU_CDM_TEST_LoggingId
#define AVCU_CDM_TEST_DEFINE_LOGGING_ID         uint32_t AVCU_CDM_TEST_LoggingId;
#define AVCU_CDM_TEST_DECLARE_LOGGING_ID        extern uint32_t AVCU_CDM_TEST_LoggingId;
#define AVCU_CDM_TEST_EXISTS_FLAG               (0x80000000)
#define AVCU_CDM_TEST_REGISTER_LOGGING_ID()     \
    DIAG_LOG_RegisterTraceSegment(AVCU_CDM_TEST_NAME, (uint32_t)strlen(AVCU_CDM_TEST_NAME), NULL, (DIAG_LOG_uiSegmentId_t*)&AVCU_CDM_TEST_LoggingId)
#define    AVCU_CDM_TEST_SET_TRACE_SETTINGS()    \
    DIAG_LOG_SetTraceSettings(AVCU_CDM_TEST_LoggingId, AVCU_CDM_TEST_TRACE_ALL)


#define AVCU_CDM_TEST_TRY_S(func)                                                           \
    status = func;                                                                          \
    if (!SYSTEM_STATUS_IS_OK(status))                                                       \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_TEST_TRY_S) %s(): %s failed", \
        __FUNCTION__, #func));                                                              \
        goto E_EXIT;                                                                        \
    }

#ifdef AVCU_CDM_CLIENT_TEST
    extern uint32_t g_avcuClientTestCdm_NumTestsAlreadyRun;

    #define AVCU_CDM_TEST_PRINT_TEST_STARTED()                                                                      \
        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("TEST_STARTED: %s", g_p_avcuClientTestCdm_TestCaseName) );

    #define AVCU_CDM_TEST_PRINT_TEST_FINISHED(pass_is_true)                                                         \
    {                                                                                                               \
        g_avcuClientTestCdm_NumTestsAlreadyRun += (g_avcuClientTestCdm_TestCaseIter + 1);                           \
                                                                                                                    \
        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("TEST_FINISHED (%s): %s. NumTestsForThisTC: %d, TotTestsRun: %d",  \
            ( (pass_is_true) ? "PASSED" : "FAILED"),                                                  \
            g_p_avcuClientTestCdm_TestCaseName,                                                                     \
            (g_avcuClientTestCdm_TestCaseIter + 1),                                                                 \
            g_avcuClientTestCdm_NumTestsAlreadyRun                                                                  \
        ) );                                                                                                        \
    }

    #define AVCU_CDM_TEST_SET_CASE_NAME(e_test_case_name_idx)                                                       \
    {                                                                                                               \
        g_e_avcuClientTestCdm_TestCaseName = e_test_case_name_idx;                                                  \
        g_p_avcuClientTestCdm_TestCaseName = g_avcuClientTestCdm_TestCaseName[g_e_avcuClientTestCdm_TestCaseName];  \
        g_avcuClientTestCdm_TestCaseIter = 0;                                                                       \
        AVCU_CDM_TEST_PRINT_TEST_STARTED();                                                                         \
    }

#define AVCU_CDM_TEST_TRY(func)                                                             \
    status = func;                                                                          \
    if (!SYSTEM_STATUS_IS_OK(status))                                                       \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_TEST_TRY) %s(): %s failed", \
        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,               \
        __FUNCTION__, #func));                                                              \
        goto E_EXIT;                                                                        \
    }

#define AVCU_CDM_TEST_TRY_DONT_EXIT(func)                                                   \
    status = func;                                                                          \
    if (!SYSTEM_STATUS_IS_OK(status))                                                       \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_TEST_TRY_DONT_EXIT) %s(): %s failed",                             \
        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,                                   \
        __FUNCTION__, #func)); \
    }

#define AVCU_CDM_TEST_TRY_STRICT(func, status_ok)                                           \
    status = func;                                                                          \
    if (status != status_ok)                                                                \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_TEST_TRY_STRICT) %s(): %s failed",                    \
        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,                                   \
        __FUNCTION__, #func)); \
        goto E_EXIT;                                                                        \
    }

#define AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT(func, status_ok)                                 \
    status = func;                                                                          \
    if (status != status_ok)                                                                \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT) %s(): %s failed", \
        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,                                   \
        __FUNCTION__, #func)); \
    }

#define AVCU_CDM_CHECK_TRUE(bool_value)                                                     \
    do {                                                                                    \
        if ((bool_value) == false)                                                          \
        {                                                                                   \
            CU_FAIL(bool_value);                                                                  \
            DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_CHECK_TRUE) %s(): %s failed", \
            g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,                                   \
            __FUNCTION__, #bool_value)); \
                goto E_EXIT;                                                                \
        }                                                                                   \
    } while(0)

#define AVCU_CDM_CHECK_TRUE_DONT_EXIT(bool_value)                                           \
    do {                                                                                    \
        if ((bool_value) == false)                                                          \
        {                                                                                   \
            CU_FAIL(bool_value);                                                            \
            DIAG_LOG_ERROR(AVCU_CDM_TEST_LoggingId, ("%s Iter: %d **** TEST FAILED **** (AVCU_CDM_CHECK_TRUE_DONT_EXIT) %s(): %s failed", \
            g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,           \
            __FUNCTION__, #bool_value));                                                    \
        }                                                                                   \
    } while(0)

#else /* AVCU_CDM_CLIENT_TEST */

#define AVCU_CDM_TEST_TRY(func)                                                             \
    do {                                                                                    \
        SYSTEM_STATUS    AVCU_TEST_TRY_stat = func;                                         \
        if (!SYSTEM_STATUS_IS_OK(AVCU_TEST_TRY_stat))                                       \
        {                                                                                   \
            CU_FAIL(func);                                                                  \
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_TEST_TRY: %s failed", #func)); \
            break; \
        } \
    } while(0)

#define AVCU_CDM_TEST_TRY_STRICT(func, status_ok)                                           \
    status = func;                                                                          \
    if (status != status_ok)                                                                \
    {                                                                                       \
        CU_FAIL(func);                                                                      \
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_TEST_TRY_STRICT: %s failed", #func)); \
    }

#define AVCU_CDM_TEST_FAILURE(func)                                                         \
    do {                                                                                    \
        SYSTEM_STATUS    AVCU_TEST_FAILURE_stat = func;                                     \
        if (SYSTEM_STATUS_IS_OK(AVCU_TEST_FAILURE_stat))                                    \
        {                                                                                   \
            CU_FAIL(func);                                                                  \
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_TEST_FAILURE: %s failed", #func)); \
            break;                                                                          \
        }                                                                                   \
    } while(0)

#define AVCU_CDM_CHECK_TRUE(bool_value)                                                     \
    do {                                                                                    \
        CU_ASSERT(bool_value);                                                              \
        if ((bool_value) == false)                                                          \
        {                                                                                   \
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_CHECK_TRUE: %s failed", #bool_value)); \
            break;                                                                          \
        }                                                                                   \
    } while(0)

#define AVCU_CDM_TEST_FAILURE_CHECK(func, exp_status)                                       \
    do {                                                                                    \
        SYSTEM_STATUS   AVCU_TEST_FAILURE_stat = func;                                      \
        if (AVCU_TEST_FAILURE_stat != exp_status)                                           \
        {                                                                                   \
            CU_FAIL(func);                                                                  \
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_TEST_FAILURE: %s failed", #func)); \
            break;                                                                          \
        }                                                                                   \
    } while(0)

#define AVCU_CDM_CHECK_TRUE_ALL_ARGS(...)                                                   \
    do {                                                                                    \
        if (!avcuTestCdmCheckAll(__VA_ARGS__, AVCU_CDM_TEST_END_OF_VARGS))                  \
        {                                                                                   \
            CU_assertImplementation(false, __LINE__, ("CU_FAIL(" TO_STRING(__VA_ARGS__) ")"), __FILE__, "", false);\
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CDM_CHECK_TRUE: " TO_STRING(__VA_ARGS__) " failed")); \
            break;                                                                          \
        }                                                                                   \
    } while(0)

#endif /* AVCU_CDM_CLIENT_TEST */

#define USE_MEMPOOL_CHKS

#ifdef USE_MEMPOOL_CHKS
#define AVCU_CDM_MEMPOOL_INIT(mempool, lvl)                                                 \
    {                                                                                       \
        uint32_t i_mem_free##lvl = 0U;                                                      \
        uint32_t e_mem_free##lvl = 0U;                                                      \
                                                                                            \
        i_mem_free##lvl = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);

#define AVCU_CDM_MEMPOOL_CHK(mempool, lvl)                                                  \
        /* chk if memory is freed */                                                        \
        e_mem_free##lvl = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);    \
        if (i_mem_free##lvl != e_mem_free##lvl)                                             \
        {                                                                                   \
            DIAG_LOG_WARN(AVCU_CDM_DIAG_SEG_ID, ("**** TEST FAILED **** AVCU_CDM_TEST_FAILURE: free memory: i=%u ; e=%u ; diff=%d", i_mem_free##lvl, e_mem_free##lvl, (i_mem_free##lvl - e_mem_free##lvl))); \
                                                                                            \
            /* NOTE: if we are leaking, to debug it, enable the call bellow and in MEMMAN make the loglevel as WARN and find the leak */            \
            MEMMAN_API_CheckMemoryP(mempool, MEMMAN_API_MEMSTATUS_ALL);                     \
        }                                                                                   \
    }

#define AVCU_CDM_MEMPOOL_PRINT(mempool, lvl, dbgmsg)                                        \
        /* chk if memory is freed */                                                        \
        e_mem_free##lvl = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);    \
        DIAG_LOG_INFO(AVCU_CDM_DIAG_SEG_ID, ("%s: Mem Used: %d (%d, %d)", dbgmsg, i_mem_free##lvl - e_mem_free##lvl, i_mem_free##lvl, e_mem_free##lvl ));

#define AVCU_CDM_CHK_MEMFREED(mempool, fn)                                                  \
    {                                                                                       \
        uint32_t i_mem_free = 0U;                                                           \
        uint32_t e_mem_free = 0U;                                                           \
                                                                                            \
        i_mem_free = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);    \
                                                                                            \
        status = fn;                                                                        \
                                                                                            \
        /* chk if memory is freed */                                                        \
        e_mem_free = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);    \
        if (i_mem_free != e_mem_free)                                                       \
        {                                                                                   \
            DIAG_LOG_ERROR(AVCU_CDM_DIAG_SEG_ID, ("**** TEST FAILED **** AVCU_CDM_TEST_FAILURE: free memory: i=%u ; e=%u", i_mem_free, e_mem_free)); \
                                                                                            \
            /* NOTE: if we are leaking, to debug it, enable the call bellow and in MEMMAN make the loglevel as WARN and find the leak */            \
            MEMMAN_API_CheckMemoryP(mempool, MEMMAN_API_MEMSTATUS_ALL);                     \
        }                                                                                   \
    }

#else /* USE_MEMPOOL_CHKS */
#define AVCU_CDM_MEMPOOL_INIT(mempool)
#define AVCU_CDM_MEMPOOL_CHK(mempool)
#define AVCU_CDM_CHK_MEMFREED(mempool, fn)
#endif /* USE_MEMPOOL_CHKS */

#endif /* _AVCU_CDM_TEST_COMMON_CDM_H_ */

