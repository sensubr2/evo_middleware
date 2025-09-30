/*****************************************************************************
*  Copyright (c) 20212 : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IRIS-IMPL
*  Task/Module Name    :  test
*  File Name           :  iris-impl-suite-02-Iriswlogger.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/*
IRIS_TEST_BEGIN
IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase
    S1 : Registration and unregistration of test segment
    S2 : check call to all 'IRIS_IMPL_UTIL_LOG_' logging macros
IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRISW_LOG
    S1 : Registration and unregistration of test segment
    S2 : Mapping of IRISW_LOG_ACTIVE_SEGID to test segment g_IRIS_test_logging_id
    S3 : checks call to all 'IRIS_LOG_' short logging macros using mapped 'IRISW_LOG_ACTIVE_SEGID'
IRIS_TEST_END
*/

#include "iris-impl-util-log.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define DIAG_SEGMENT_NAME "TEST_SEG"

#define TESTSEG_DECLARE_FUNCTION(function)   IRIS_IMPL_UTIL_LOG_DECLARE_FUNC(function)
#define TESTSEG_LOG_FN_ENTRY(function)       IRIS_IMPL_UTIL_LOG_FN_ENTRY(g_IRIS_test_logging_id)
#define TESTSEG_LOG_FN_EXIT(status)          IRIS_IMPL_UTIL_LOG_FN_EXIT(g_IRIS_test_logging_id, status)
#define TESTSEG_LOG_CB_ENTRY()               IRIS_IMPL_UTIL_LOG_CB_ENTRY(g_IRIS_test_logging_id)
#define TESTSEG_LOG_CB_EXIT(status)          IRIS_IMPL_UTIL_LOG_CB_EXIT(g_IRIS_test_logging_id, status)
#define TESTSEG_LOG_PARAMS(message)          IRIS_IMPL_UTIL_LOG_PARAMS(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_RETURN(message)          IRIS_IMPL_UTIL_LOG_RETURN(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_EVENT(message)           IRIS_IMPL_UTIL_LOG_EVENT(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_INFO(message)            IRIS_IMPL_UTIL_LOG_INFO(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_WARN(message)            IRIS_IMPL_UTIL_LOG_WARN(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_MIL(message)             IRIS_IMPL_UTIL_LOG_MIL(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_ERROR(message)           IRIS_IMPL_UTIL_LOG_ERROR(g_IRIS_test_logging_id, message)
#define TESTSEG_LOG_FATAL(message)           IRIS_IMPL_UTIL_LOG_FATAL(g_IRIS_test_logging_id, message)

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase(void);
static void IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_(void);

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_test_logging_id;
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for Suite01 which verifies logger Functionality */
CU_ErrorCode IRIS_IMPL_Suite02_Logger(CU_SuiteInfo *p_suite_info,
                                       const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase),
            IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_),
            IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Test verifies Irismpl logger call works fine.
 */
static void IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase(void)
{
    IRIS_IMPL_STATUS ret_stat;

    TEST_LOG_START();

    /*Register Test component*/
    ret_stat = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment( DIAG_SEGMENT_NAME,
                                                 (uint32_t)strlen(DIAG_SEGMENT_NAME),
                                                 &g_IRIS_test_logging_id);

    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    /*Entry log Test*/
    TESTSEG_LOG_FN_ENTRY(("Entry IRIS_IMPL_TEST_S02_T01_LoggerPositiveCase"));

    /* Basic Loger Test*/
    TESTSEG_LOG_INFO(("TEST INFO SEG Register Successful"));

    TESTSEG_LOG_WARN(("TEST WRAN segID[%d]",g_IRIS_test_logging_id));

    TESTSEG_LOG_MIL(("TEST MIL Status[%d]",ret_stat));

    TESTSEG_LOG_FATAL(("TEST FTL Log[%d]",g_IRIS_test_logging_id));

    TESTSEG_LOG_PARAMS(("TEST PARAM : No Params"));

    TESTSEG_LOG_ERROR(("TEST ERROR : NO ERR"));

    TESTSEG_LOG_EVENT(("TEST EVENT : NO EVENT"));

    /* Exit log Test*/
    TESTSEG_LOG_RETURN(("Return Status[%d]",ret_stat));

    TESTSEG_LOG_FN_EXIT(ret_stat);

    TESTSEG_LOG_CB_EXIT(ret_stat);

    /*UnRegister Test component*/
    ret_stat = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_test_logging_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Test verifies IRISW_LOG_* helper macros
 */
static void IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_(void)
{
    IRIS_IMPL_STATUS ret_stat;

    TEST_LOG_START();

    /*Register Test component*/
    ret_stat = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(DIAG_SEGMENT_NAME,
                                                 (uint32_t)strlen(DIAG_SEGMENT_NAME),
                                                 &g_IRIS_test_logging_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    /* map IRISW_LOG_ACTIVE_SEGID to our test segment g_IRIS_test_logging_id */
    #define IRIS_IMPL_LOG_ACTIVE_SEGID g_IRIS_test_logging_id

    /* Try IRISW_LOG_* macros (to catch any build issues) */
    IRIS_LOG_DECLARE_FUNC("IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_");
    IRIS_LOG_FN_ENTRY("IRIS_IMPL_TEST_S02_T02_VerifyHelperMacros_IRIS_LOG_");
    IRIS_LOG_FN_EXIT(ret_stat);
    IRIS_LOG_CB_ENTRY();
    IRIS_LOG_CB_EXIT(ret_stat);
    IRIS_LOG_PARAMS(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_RETURN(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_EVENT(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_INFO(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_WARN(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_MIL(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_ERROR(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_FATAL(("p1: %s, p2: %d, p3: %p", "Test", 99, NULL));
    IRIS_LOG_ASSERT_EQUAL((3 + 4), 7);

    /*UnRegister Test component*/
    ret_stat = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_test_logging_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/* EOF */
