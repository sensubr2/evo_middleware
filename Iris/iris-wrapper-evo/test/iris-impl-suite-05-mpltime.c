/*****************************************************************************
*  Copyright (c) 2022 : SYNAMEDIA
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
*  File Name           :  iris-impl-suite-05-mpltime.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_S05_T01_VerifyGetTime
    S1 : Verifies GetTime API's IRIS_MPL_TIME_GetRealTimeNs and IRIS_MPL_TIME_GetMonotonicTimeNs in between Init_Time and Term_Time
IRIS_IMPL_TEST_S05_T02_VerifyTimeNotAvailable
    S1 : Iitialise the mpl time init
    S2 : Simulates NOT_AVAILABLE status from SYSTEMTIME_GetTime and Verifies GetTime MPL API returns NOT_AVAILABLE
    S3 : Simulates STATUS_FAILED status from SYSTEMTIME_GetTime and Verifies GetTime MPL API returns NOT_AVAILABLE
    S4 : Removes error condition and Verifies GetTime MPL API returns OK
    S5 : Terminate time init
IRIS_IMPL_TEST_S05_T03_VerifyTimeListener
    S1 : Iitialise the mpl time init
    S2 : Registers Listener for Time Available Notification
    S3 : Notifies time available from CORE and verifies MPL listener is invoked
    S4 : Terminate time init
*/
/* IRIS_TEST_END */

/* standard C library and POSIX includes */

#include "systemtime.h"

#include "iris-mpl-time.h"

#include "iris-impl-api.h"
#include "iris-impl-test-suite.h"


#include "cmcf-systemtime-mock.h"
#include "iris-impl-test-core-mock.h"
#include "iris-mpl-infra-time-impl.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */
static bool f_time_listener_notified = false;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S05_T01_VerifyGetTime(void);
static void IRIS_IMPL_TEST_S05_T02_VerifyTimeNotAvailable(void);
static void IRIS_IMPL_TEST_S05_T03_VerifyTimeListener(void);

static void time_available_cb(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */


static void time_available_cb()
{
    f_time_listener_notified = true;
}

/* Function to add all tests for Suite01 which verifies Init/Term handling */
CU_ErrorCode IRIS_IMPL_Suite05_IrisMplTime(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_TEST_S05_T01_VerifyGetTime),
            IRIS_IMPL_TEST_S05_T01_VerifyGetTime
        },

        {

            STRINGIZER(IRIS_IMPL_TEST_S05_T02_VerifyTimeNotAvailable),
            IRIS_IMPL_TEST_S05_T02_VerifyTimeNotAvailable
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_S05_T03_VerifyTimeListener),
            IRIS_IMPL_TEST_S05_T03_VerifyTimeListener
        },

    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Test verifies that InitSDK() followed by TermSDK() call works fine.
 */
static void IRIS_IMPL_TEST_S05_T01_VerifyGetTime(void)
{
    IRIS_MPL_STATUS mpl_time_stat = IRIS_MPL_STATUS_FAILURE;
    IRIS_MPL_TIMESPEC time_ns = {0};

    TEST_LOG_START();

    /* initialise the mpl time init */
    mpl_time_stat = IRIS_MPL_TIME_Init();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);


    /* Verify GetTime MPL APIs */
    mpl_time_stat = IRIS_MPL_TIME_GetRealTimeNs(&time_ns );
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_OK);

    mpl_time_stat = IRIS_MPL_TIME_GetMonotonicTimeNs(&time_ns);
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_OK);

    /* cleanup */
    mpl_time_stat = IRIS_MPL_TIME_Term();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S05_T02_VerifyTimeNotAvailable(void)
{
    IRIS_MPL_STATUS mpl_time_stat = IRIS_MPL_STATUS_FAILURE;
    IRIS_MPL_TIMESPEC time_ns = {0};

    TEST_LOG_START();

    /* initialise the mpl time init */
    mpl_time_stat = IRIS_MPL_TIME_Init();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);


    /* STEP 1: simulate NOT_AVAILABLE status from SYSTEMTIME_GetTime */
    IRIS_SYSTIME_MOCK_GetTime_SetRetVal(SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE);

    /* Verify GetTime MPL API returns NOT_AVAILABLE */
    mpl_time_stat = IRIS_MPL_TIME_GetRealTimeNs(&time_ns);
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_NOT_AVAILABLE);


    /* STEP 2: simulate NOT_AVAILABLE status from SYSTEMTIME_GetTime */
    IRIS_SYSTIME_MOCK_GetTime_SetRetVal(SYSTEMTIME_STATUS_FAILED);

    /* Verify GetTime MPL API returns NOT_AVAILABLE */
    mpl_time_stat = IRIS_MPL_TIME_GetRealTimeNs(&time_ns);
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_NOT_AVAILABLE);


    /* STEP 3: remove simulated error condition */
    IRIS_SYSTIME_MOCK_GetTime_SetRetVal(SYSTEMTIME_STATUS_OK);

    /* Verify GetTime MPL API returns NOT_AVAILABLE */
    mpl_time_stat = IRIS_MPL_TIME_GetRealTimeNs(&time_ns);
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_OK);


    /* cleanup */
    mpl_time_stat = IRIS_MPL_TIME_Term();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S05_T03_VerifyTimeListener(void)
{
    IRIS_MPL_STATUS mpl_time_stat = IRIS_MPL_STATUS_FAILURE;

    TEST_LOG_START();

    /* initialise the mpl time init */
    mpl_time_stat = IRIS_MPL_TIME_Init();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);


    /*Register or set the listener */
    mpl_time_stat = IRIS_MPL_TIME_SetTimeAvailableListener(time_available_cb);
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_MPL_STATUS_OK);

    /* Notify time available from CORE and verify MPL listener invoked */
    IRIS_IMPL_CORE_MOCK_NotifyTimeAvailable();
    CU_ASSERT_TRUE(f_time_listener_notified);


    /* cleanup */
    mpl_time_stat = IRIS_MPL_TIME_Term();
    CU_ASSERT_EQUAL(mpl_time_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/* EOF */
