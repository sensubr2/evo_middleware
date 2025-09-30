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
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           :
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_WATCHDOG_T01_VerifyMultiInitTerm
    S1 : Performs Watchdog Term before Init and verifies Status is Failed
    S2 : Performs Watchdog Init Multiple times and verifies Status is OK
    S3 : Performs Watchdog Term Multiple times and verifies Status is OK
    S4 : Performs Watchdog Term without Init and verifies Status is Failed
IRIS_IMPL_WATCHDOG_T02_VerifyBasicUsecases
    S1 : Initializes Watchdog
    S2 : Registers handle 1 with PLAYER_AUDIO_SWESP_TEST and handle 2 with PLAYER_VIDEO_SWESP_TEST
    S3 : Tries to start OP_NOT_ALLOWED operation when an OP_WARN is already in progress and ends it
    S4 : Starts and ends OP_ERROR with both the handles
    S5 : Unregisters both the handles and terminates Watchdog
IRIS_IMPL_WATCHDOG_T03_VerifyMaxWatchdogLimit
    S1 : Initializes Watchdog
    S2 : Registers handle 1 with PLAYER_AUDIO_SWESP_TEST, handle 2 with PLAYER_VIDEO_SWESP_TEST
    S3 : Registers handle 3 with PLAYER_SWTSP_TEST and verifies status No SPACE is received
    S4 : Unregisters handle 2 and registers handle 3 with PLAYER_VIDEO_SWESP_TEST to receive INVALID_HANDLE
    S5 : Unregisters both the handles and terminates Watchdog
IRIS_IMPL_WATCHDOG_T04_VerifyPeriodicCheckTimer
    S1 : Performs the Watchdog functionality with periodic timer to verify code does not hang or crash
*/
/* IRIS_TEST_END */

#include <unistd.h>     /* For usleep */

/* Unit/Interface under test */
#include "iris-impl-util-watchdog.h"

#include "iris-impl-api.h"       /* For Init/Term SDK */

#include "iris-impl-test-suite.h"
#include "core-rtc-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_WATCHDOG_T01_VerifyMultiInitTerm(void);
static void IRIS_IMPL_WATCHDOG_T02_VerifyBasicUsecases(void);
static void IRIS_IMPL_WATCHDOG_T03_VerifyMaxWatchdogLimit(void);
static void IRIS_IMPL_WATCHDOG_T04_VerifyPeriodicCheckTimer(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    /* Init IRIS-IMPL for logging */
    if (IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_API_InitSDK()))
    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

    if (IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_API_TermSDK()))
    {
        ret = 0;
    }

    TEST_LOG_SUITE_END(f_p_suite_name);

    return ret;
}

static void TestSetUp(void)
{

}

static void TestTearDown(void)
{

}

/* Function to add all tests which verifies iris-impl-util-watchdog.c */
CU_ErrorCode IRIS_IMPL_Suite_Watchdog(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {

            {
                STRINGIZER(IRIS_IMPL_WATCHDOG_T01_VerifyMultiInitTerm),
                IRIS_IMPL_WATCHDOG_T01_VerifyMultiInitTerm,
            },

            {
                STRINGIZER(IRIS_IMPL_WATCHDOG_T02_VerifyBasicUsecases),
                IRIS_IMPL_WATCHDOG_T02_VerifyBasicUsecases,
            },

            {
                STRINGIZER(IRIS_IMPL_WATCHDOG_T03_VerifyMaxWatchdogLimit),
                IRIS_IMPL_WATCHDOG_T03_VerifyMaxWatchdogLimit,
            },

            {
                STRINGIZER(IRIS_IMPL_WATCHDOG_T04_VerifyPeriodicCheckTimer),
                IRIS_IMPL_WATCHDOG_T04_VerifyPeriodicCheckTimer,
            },

        };

    /* Store suite name for future reference */
    f_p_suite_name = p_suite_info->pName;

    p_suite_info->pInitFunc = SuiteSetUp;
    p_suite_info->pCleanupFunc = SuiteTearDown;

    p_suite_info->pSetUpFunc = TestSetUp;
    p_suite_info->pTearDownFunc = TestTearDown;

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/* ========================================================================= */
/*                          TEST ENTRY FUNCTIONS                             */
/* ========================================================================= */
/**
 * @brief Verifies that Init and Term API of DAI-WATCHDOG support multiple clients.
 */
static void IRIS_IMPL_WATCHDOG_T01_VerifyMultiInitTerm(void)
{
    IRIS_IMPL_STATUS status;
    uint32_t loop_idx;

    TEST_LOG_START();

    /* Term before Init */
    status = IRIS_IMPL_UTIL_WATCHDOG_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);

    for (loop_idx = 0u; loop_idx < 5u; loop_idx++)
    {
        status = IRIS_IMPL_UTIL_WATCHDOG_Init();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    for (loop_idx = 0u; loop_idx < 5u; loop_idx++)
    {
        status = IRIS_IMPL_UTIL_WATCHDOG_Term();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    /* Term without Init */
    status = IRIS_IMPL_UTIL_WATCHDOG_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);

    TEST_LOG_END();
}

/**
 * @brief Verifies DAI-WATCHDOG behavior. Main verification is only manually in
 *        log but test still confirms that code does not crash/hang.
 */
static void IRIS_IMPL_WATCHDOG_T02_VerifyBasicUsecases(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_1;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_2;

    TEST_LOG_START();

    status = IRIS_IMPL_UTIL_WATCHDOG_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_AUDIO_SWESP_TEST", 100u, 200u, &watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_1, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_VIDEO_SWESP_TEST", 100u, 200u, &watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_2, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_1, "OP_WARN");
    /* Try to start another when an op is already in progress - not allowed */
    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_1, "OP_NOT_ALLOWED");
    usleep(150u * 1000u);
    IRIS_IMPL_UTIL_WATCHDOG_EndOp(watchdog_handle_1);

    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_1, "OP_ERROR");
    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_2, "OP_ERROR");
    usleep(300u * 1000u);
    IRIS_IMPL_UTIL_WATCHDOG_EndOp(watchdog_handle_1);
    usleep(200u * 1000u);
    IRIS_IMPL_UTIL_WATCHDOG_EndOp(watchdog_handle_2);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies maximum number of WATCHDOGs
 */
static void IRIS_IMPL_WATCHDOG_T03_VerifyMaxWatchdogLimit(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_1;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_2;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_3;

    TEST_LOG_START();

    status = IRIS_IMPL_UTIL_WATCHDOG_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_AUDIO_SWESP_TEST", 100u, 200u, &watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_1, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_VIDEO_SWESP_TEST", 100u, 200u, &watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_2, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_SWTSP_TEST", 100u, 200u, &watchdog_handle_3);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_NO_SPACE);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_VIDEO_SWESP_TEST", 100u, 200u, &watchdog_handle_3);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_3, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_3);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies DAI-WATCHDOG behavior. Main verification is only manually in
 *        log but test still confirms that code does not crash/hang.
 */
static void IRIS_IMPL_WATCHDOG_T04_VerifyPeriodicCheckTimer(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_1;
    IRIS_IMPL_UTIL_WATCHDOG_HANDLE watchdog_handle_2;

    TEST_LOG_START();

    status = IRIS_IMPL_UTIL_WATCHDOG_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_AUDIO_SWESP_TEST", 100u, 200u, &watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_1, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    status = IRIS_IMPL_UTIL_WATCHDOG_Register("PLAYER_VIDEO_SWESP_TEST", 100u, 200u, &watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(watchdog_handle_2, IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID);

    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_1, "OP_ERROR");
    CORE_RTC_MOCK_WaitAndTriggerTimer();
    IRIS_IMPL_UTIL_WATCHDOG_BeginOp(watchdog_handle_2, "OP_ERROR");
    CORE_RTC_MOCK_WaitAndTriggerTimer();    /* wait one more error print cycle */
    IRIS_IMPL_UTIL_WATCHDOG_EndOp(watchdog_handle_1);
    IRIS_IMPL_UTIL_WATCHDOG_EndOp(watchdog_handle_2);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_2);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_UnRegister(watchdog_handle_1);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_WATCHDOG_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */
