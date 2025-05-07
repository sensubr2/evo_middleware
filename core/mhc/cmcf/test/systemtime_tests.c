/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemtime_tests.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Test cases related to STB time.
*
******************************************************************************/
#include <string.h>
#include <stdint.h>
#include "stdbool.h"
#include "system_common.h"
#include "Automated.h"
#include "systemtime.h"

typedef struct CU_test_struct
{
    const char* strName;
    CU_TestFunc pTestFunc;
} CU_test;

SYSTEM_STATUS add_system_time_tests(CU_pSuite pSuite_use_cases_system_time);
static void test_SYSTEMTIME_GetTime_NULLParam_check(void);
static void test_SYSTEMTIME_GetTime_Correct_operation(void);
static void test_SYSTEMTIME_GetTimeMillis_NULLParams_check(void);
static void test_SYSTEMTIME_GetTimeMillis_Correct_operation(void);
static void test_SYSTEMTIME_GetVersionString(void);
static void test_SYSTEMTIME_Init(void);
static void test_SYSTEMTIME_Term(void);

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTime()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 *  TEST CMCF_N0017
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTime_NULLParam_check(void)
{
    SYSTEM_STATUS       status;

    printf("----------------------- Start test_SYSTEMTIME_GetTime_NULLParam_check -------------------------------\n");
    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_GetTime(NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTime()
 *        expecting SYSTEMTIME_STATUS_OK
 *  TEST  CMCF_N0018 CMCF_P0019
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTime_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;

    printf("----------------------- Start test_SYSTEMTIME_GetTime_Correct_operation -------------------------------\n");
    status = SYSTEMTIME_GetTime(&systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    printf("test_SYSTEMTIME_GetTime  systemtime %d \n", systemtime);

}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTimeMillis()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 *  TEST CMCF_N0020
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTimeMillis_NULLParams_check(void)
{
    SYSTEM_STATUS       status;
    SYSTEMTIME_TIMEDATE systemtime;
    uint32_t            milliseconds;

    printf("----------------------- Start test_SYSTEMTIME_GetTimeMillis_NULLParams_check -------------------------------\n");

    /* Check NULL systemtime param causes an error */
    status = SYSTEMTIME_GetTimeMillis(NULL, &milliseconds);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    /* Check NULL milliseconds param causes an error */
    status = SYSTEMTIME_GetTimeMillis(&systemtime, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTimeMillis()
 *        expecting SYSTEMTIME_STATUS_OK
 *  TEST CMCF_P0021
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTimeMillis_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;
    uint32_t                    milliseconds;
    uint32_t                    milliseconds_later;
    uint32_t                    diff;

    printf("----------------------- Start test_SYSTEMTIME_GetTimeMillis_Correct_operation -------------------------------\n");

    status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    printf("test_SYSTEMTIME_GetTimeMillis  systemtime %d milliseconds %d\n",
                                           systemtime, milliseconds);

    /* Wait for 2 milliseconds and re-check time */
    (void)usleep(2000);
    status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds_later);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

    /* milliseconds_later should have moved on, but could have wrapped around,
       so just check it is different*/
    CU_ASSERT_NOT_EQUAL(milliseconds_later,  milliseconds);

}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetVersionString()
 *
 *  TEST CMCF_P0027
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetVersionString(void)
{
    char version_string[COMPONENT_MAX_VERSION_STRING_LENGTH];

    (void)memset(version_string, 0, (size_t)COMPONENT_MAX_VERSION_STRING_LENGTH);

    if(SYSTEMTIME_GetVersionString(version_string) != SYSTEMTIME_VERSION_STATUS_OK)
    {
        CU_FAIL("SYSTEMTIME_GetVersionString returned incorrect status");
    }
    else
    {
        if(version_string[0] == 0)
        {
            CU_FAIL("SYSTEMTIME_GetVersionString returned an invalid string");
        }
    }
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_Init()
 *
 *  TEST CMCF_P0025
 */
/*===========================================================================*/
static void test_SYSTEMTIME_Init(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMTIME_Init();

    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_Term()
 *
 *  TEST CMCF_P0026
 */
/*===========================================================================*/
static void test_SYSTEMTIME_Term(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMTIME_Term();

    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
}

/* ========================================================================= */
/*                           TEST REGISTRATION                               */

/**
 * @Brief
 * @if REQPRO
 *     \xmlonly
 *  <TestDescription name="SYSTEMTIME_Init_Correct_operation" function="test_SYSTEMTIME_Init"/>
 *  <TestDescription name="SYSTEMTIME_GetTime_Param_check" function="test_SYSTEMTIME_GetTime_NULLParam_check"/>
 *  <TestDescription name="SYSTEMTIME_GetTime_Correct_operation" function="test_SYSTEMTIME_GetTime_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_GetTimeMillis_Param_check" function="test_SYSTEMTIME_GetTimeMillis_NULLParams_check"/>
 *  <TestDescription name="SYSTEMTIME_GetTimeMillis_Correct_operation" function="test_SYSTEMTIME_GetTimeMillis_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_GetVersionString_Correct_operation" function="test_SYSTEMTIME_GetVersionString"/>
 *  <TestDescription name="SYSTEMTIME_Term_Correct_operation" function="test_SYSTEMTIME_Term"/>
 *     \endxmlonly
 * @endif
 */
/*===========================================================================*/
static const CU_test f_test_funcs[] =
{
    /* SYSTEMTIME_Init() */
    { "SYSTEMTIME_Init_Correct_operation", test_SYSTEMTIME_Init },

    /* SYSTEM_STATUS SYSTEMTIME_GetTime(); */
    { "SYSTEMTIME_GetTime_NULLParam_check", test_SYSTEMTIME_GetTime_NULLParam_check },
    { "SYSTEMTIME_GetTime_Correct_operation", test_SYSTEMTIME_GetTime_Correct_operation },

    /* SYSTEM_STATUS SYSTEMTIME_GetTimeMillis(); */
    { "SYSTEMTIME_GetTimeMillis_NULLParams_check", test_SYSTEMTIME_GetTimeMillis_NULLParams_check },
    { "SYSTEMTIME_GetTimeMillis_Correct_operation", test_SYSTEMTIME_GetTimeMillis_Correct_operation },

    /* SYSTEMTIME_GetVersionString() */
    { "SYSTEMTIME_GetVersionString_Correct_operation", test_SYSTEMTIME_GetVersionString },

    /* SYSTEMTIME_Term() */
    { "SYSTEMTIME_Term_Correct_operation", test_SYSTEMTIME_Term },

    /* End of test identifier - do not remove! */
    { "END OF TESTS", NULL }
};

/*===========================================================================*/
/**
 * \brief Add the tests to the System Time Test Suite
 *
 */
/*===========================================================================*/
SYSTEM_STATUS add_system_time_tests(CU_pSuite pSuite_use_cases_system_time)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    int           test_num = 0;

    while (f_test_funcs[test_num].pTestFunc != NULL)
    {
        if (CU_add_test(pSuite_use_cases_system_time,
                        f_test_funcs[test_num].strName,
                        f_test_funcs[test_num].pTestFunc) == NULL)
        {
            printf("ERROR: add_system_time_tests() Failed to add test %d \"%s\"\n", test_num, f_test_funcs[test_num].strName);
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            break;
        }
        test_num++;
    }
    return (status);
}

