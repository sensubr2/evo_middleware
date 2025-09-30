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
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_T01_VerifyIsNearPtsGreaterOrEqualAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual() API
IRIS_IMPL_TEST_T02_VerifyIsPtsInRangeAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsInRange() API
IRIS_IMPL_TEST_T03_VerifyIsNearPtsGreaterAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsNearPtsGreater() API
IRIS_IMPL_TEST_T04_VerifyPtsAddAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_ADD() API
IRIS_IMPL_TEST_T05_VerifyPtsSubAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_SUB() API
IRIS_IMPL_TEST_T06_VerifyIsPtsNearAPI
    S1 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsNear() API with some typical scenarios without wrap
    S2 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsNear() API with some typical scenarios at wrap point
    S3 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsNear() API at the point where high bit changes from 0 to 1
    S4 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsNear() API at max_expected_pts_diff 0
    S5 : Verifies the working of IRIS_IMPL_UTIL_PTS_IsPtsNear() API having 1 diff with 1 as expected diff
*/
/* IRIS_TEST_END */

/* Unit under test */
#include "iris-impl-util-pts-utils.h"

#include "iris-impl-test-suite.h"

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
static void IRIS_IMPL_TEST_T01_VerifyIsNearPtsGreaterOrEqualAPI(void);
static void IRIS_IMPL_TEST_T02_VerifyIsPtsInRangeAPI(void);
static void IRIS_IMPL_TEST_T03_VerifyIsNearPtsGreaterAPI(void);
static void IRIS_IMPL_TEST_T04_VerifyPtsAddAPI(void);
static void IRIS_IMPL_TEST_T05_VerifyPtsSubAPI(void);
static void IRIS_IMPL_TEST_T06_VerifyIsPtsNearAPI(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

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

/* Function to add all tests which verifies iris-impl-util-pts-utils.c */
CU_ErrorCode IRIS_IMPL_Suite_PtsUtils(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_06_Test_01: SWTSP Construct and Destruct and basic injection.
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_T01_VerifyIsNearPtsGreaterOrEqualAPI),
            IRIS_IMPL_TEST_T01_VerifyIsNearPtsGreaterOrEqualAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_T02_VerifyIsPtsInRangeAPI),
            IRIS_IMPL_TEST_T02_VerifyIsPtsInRangeAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_T03_VerifyIsNearPtsGreaterAPI),
            IRIS_IMPL_TEST_T03_VerifyIsNearPtsGreaterAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_T04_VerifyPtsAddAPI),
            IRIS_IMPL_TEST_T04_VerifyPtsAddAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_T05_VerifyPtsSubAPI),
            IRIS_IMPL_TEST_T05_VerifyPtsSubAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_T06_VerifyIsPtsNearAPI),
            IRIS_IMPL_TEST_T06_VerifyIsPtsNearAPI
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
 * @brief Verifies IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual() API.
 */
static void IRIS_IMPL_TEST_T01_VerifyIsNearPtsGreaterOrEqualAPI(void)
{
    bool result = false;

    TEST_LOG_START();

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                            IRIS_IMPL_UTIL_PTS_FROM_U32(0, 89));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                            IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                            IRIS_IMPL_UTIL_PTS_FROM_U32(0, 91));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFF00));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFF00),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    CU_ASSERT_TRUE(result);

    TEST_LOG_END();
}

/**
 * @brief Verifies IRIS_IMPL_UTIL_PTS_IsPtsInRange() API.
 */
static void IRIS_IMPL_TEST_T02_VerifyIsPtsInRangeAPI(void)
{
    bool result = false;

    TEST_LOG_START();

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 181),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                    IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_TRUE(result);

    TEST_LOG_END();
}

/**
 * @brief Verifies IRIS_IMPL_UTIL_PTS_IsNearPtsGreater() API.
 */
static void IRIS_IMPL_TEST_T03_VerifyIsNearPtsGreaterAPI(void)
{
    bool result = false;

    TEST_LOG_START();

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(0, 89));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                        IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    CU_ASSERT_TRUE(result);

    TEST_LOG_END();
}

/**
 * @brief Verifies IRIS_IMPL_UTIL_PTS_ADD() API.
 */
static void IRIS_IMPL_TEST_T04_VerifyPtsAddAPI(void)
{
    IRIS_IMPL_PTS_t result_pts = IRIS_IMPL_UTIL_PTS_INVALID;
    uint32_t result_high = 0u;
    uint32_t result_low = 0u;

    TEST_LOG_START();

    result_pts = IRIS_IMPL_UTIL_PTS_ADD(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFE), 3);
    result_high = IRIS_IMPL_UTIL_PTS_HIGH(&result_pts);
    result_low = IRIS_IMPL_UTIL_PTS_LOW(&result_pts);
    CU_ASSERT_EQUAL(result_high, 0u);
    CU_ASSERT_EQUAL(result_low, 1u);

    TEST_LOG_END();
}

/**
 * @brief Verifies IRIS_IMPL_UTIL_PTS_SUB() API.
 */
static void IRIS_IMPL_TEST_T05_VerifyPtsSubAPI(void)
{
    IRIS_IMPL_PTS_t result_pts = IRIS_IMPL_UTIL_PTS_INVALID;
    uint32_t result_high = 0u;
    uint32_t result_low = 0u;

    TEST_LOG_START();

    result_pts = IRIS_IMPL_UTIL_PTS_SUB(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0), IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    result_high = IRIS_IMPL_UTIL_PTS_HIGH(&result_pts);
    result_low = IRIS_IMPL_UTIL_PTS_LOW(&result_pts);
    CU_ASSERT_EQUAL(result_high, 1);
    CU_ASSERT_EQUAL(result_low, 0xFFFFFFFF);

    TEST_LOG_END();
}

/**
 * @brief Verifies IRIS_IMPL_UTIL_PTS_IsPtsNear() API.
 */
static void IRIS_IMPL_TEST_T06_VerifyIsPtsNearAPI(void)
{
    bool result = false;

    TEST_LOG_START();


    /* Try some typical scenarios without WRAP */
    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 45));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 45));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFF00),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFF00),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 450));
    CU_ASSERT_TRUE(result);


    /* Try some typical scenarios at the WRAP point */
    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 270));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 270));
    CU_ASSERT_TRUE(result);


    /* Try some scenarios at the point where high bit changes from 0 to 1 (not wrap) */
    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 80));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 100));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 90),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 100));
    CU_ASSERT_TRUE(result);


    /* test max_expected_pts_diff 0 case */
    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 179),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 181),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    CU_ASSERT_FALSE(result);


    /* Try some of the above cases having 1 diff with 1 as expected diff */
    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 179),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 181),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 180),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);

    result = IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0xFFFFFFFF),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0),
                                 IRIS_IMPL_UTIL_PTS_FROM_U32(0, 1));
    CU_ASSERT_TRUE(result);


    TEST_LOG_END();
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */


/* EOF */
