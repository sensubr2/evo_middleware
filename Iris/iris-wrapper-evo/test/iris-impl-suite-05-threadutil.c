/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-sdk-player/test
*  File Name           :  iris-impl-suite-05-threadutil.c
*  Author              :  Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_S05_T01_ThreadutilPositiveCase
    S1 : Verifies main thread creation with associated resources
*/
/* IRIS_TEST_END */

#include "iris-impl-util-thread.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S05_T01_ThreadutilPositiveCase(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for Suite05 which verifies IRIS-IMPL Thread handlings */
CU_ErrorCode IRIS_IMPL_Suite05_ThreadUtil(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_05_Test_01: Thread level positive use cases
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_S05_T01_ThreadutilPositiveCase),
            IRIS_IMPL_TEST_S05_T01_ThreadutilPositiveCase
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}

/**
 * @brief Tests verifies IRIS-IMPL Thread handling usescases
 */
static void IRIS_IMPL_TEST_S05_T01_ThreadutilPositiveCase(void)
{
    IRIS_IMPL_STATUS ret_stat;

    TEST_LOG_START();

    ret_stat = IRIS_IMPL_UTIL_CreateMainThread();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/* EOF */

