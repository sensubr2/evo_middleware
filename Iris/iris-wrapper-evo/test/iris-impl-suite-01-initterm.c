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
*  File Name           :  iris-impl-suite-01-initterm.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/*
IRIS_TEST_BEGIN
IRIS_IMPL_TEST_S01_T01_InitTermPositiveCase
    S1 : Test verifies IRIS-IMPL APIs IRIS_IMPL_API_InitSDK() and IRIS_IMPL_API_TermSDK()
IRIS_TEST_END
*/

#include "iris-impl-api.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S01_T01_InitTermPositiveCase(void);


/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for Suite01 which verifies Init/Term handling */
CU_ErrorCode IRIS_IMPL_Suite01_InitTerm(CU_SuiteInfo *p_suite_info,
                                       const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_TEST_S01_T01_InitTermPositiveCase),
            IRIS_IMPL_TEST_S01_T01_InitTermPositiveCase
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Test verifies that InitSDK() followed by TermSDK() call works fine.
 */
static void IRIS_IMPL_TEST_S01_T01_InitTermPositiveCase(void)
{
    IRIS_IMPL_STATUS ret_stat;

    TEST_LOG_START();

    ret_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/* EOF */
