/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT CUNIT Internal Function Implementation
*  File Name           :ait_test_internal.h
*  Author              :Tuttu Sunny
*  Originated          :29/04/2011
*
*  Description         :This file contains common function declarations related to
*                       suites and testcases.
*
******************************************************************************/
#ifndef __INC_MHSI_TEST_INTERNAL__
#define __INC_MHSI_TEST_INTERNAL__

/* ANSI Includes */
#include "stdio.h"

/* API Includes */
#include "type.h"

/* Intra Module Includes */
#include "CUError.h"

/* MACRO DECLERATIONS */
#define AIT_CUNIT_STATUS_OK                    (0x00)  /* MHSI CUNIT ok status */
#define AIT_CUNIT_STATUS_NOT_OK                (0x01)  /* MHSI CUNIT not ok status */
#define AIT_CUNIT_STATUS_ALREADY_INITIALIZED   (0x02)  /* MHSI CUNIT already initalized */
#define AIT_CUNIT_STATUS_UNINITILIZED          (0x03)  /* MHSI CUNIT uninitialized */
#define AIT_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num)
#define AIT_CUNIT_EV_TIMEOUT                    0
#define AIT_CUNIT_TEMP_XCONNECTION                       (02)    /* currently hardcoding the value, check for need to change later */

void AIT_CUNIT_Init(void);
void AIT_CUNIT_Run_Tests(void);
void AIT_CUNIT_InitApplication(ULONG n_suites, ULONG suite_from, ULONG suite_to);
CU_ErrorCode AIT_CUNIT_SuiteBasic(ULONG suite_num);
CU_ErrorCode AIT_CUNIT_SuiteTimedoutScenarios(ULONG suite_num);
CU_ErrorCode AIT_CUNIT_SuiteVersionChange(ULONG suite_num);
CU_ErrorCode AIT_CUNIT_SuiteMultipleAITSections(ULONG suite_num);
CU_ErrorCode AIT_CUNIT_SuiteMissingDescriptors(ULONG suite_num);
CU_ErrorCode AIT_CUNIT_SuiteCheckAPIs(ULONG suite_num);

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 *
 *  For the definitions of each of these macros please look at the
 *  associated C-Unit header file definitions.
 *
 *  Note that these macro's replace the C-Unit definitions and are the only ones
 *  we have agreed to use from the C-Unit set of test macro's.
 *
 ******************************************************************************/
#define TEST_ASSERT_EQUAL(actual, expected)   \
/*lint -e717*/      \
do { /*lint -e730*/     \
    CU_ASSERT_EQUAL(actual, expected); /*lint +e730*/  \
} while ( 0 )       \
/*lint +e717*/

#define TEST_ASSERT_PTR_EQUAL(actual, expected)   \
    do{ /*lint -e730*/                                        \
        CU_ASSERT_PTR_EQUAL(actual, expected); /*lint +e730*/  \
    }while(0)

#define TEST_ASSERT_NOT_EQUAL(actual, expected)  \
/*lint -e717*/      \
    do{  /*lint -e730*/                                       \
        CU_ASSERT_NOT_EQUAL(actual, expected); /*lint +e730*/ \
    }while(0)       \
/*lint +e717*/

#define TEST_ASSERT_STRING_EQUAL(actual, expected)   \
    do{  /*lint -e730*/                                           \
        CU_ASSERT_STRING_EQUAL(actual, expected);  /*lint +e730*/ \
    }while(0)

#define TEST_ASSERT_NSTRING_EQUAL(actual, expected, count)   \
    do{ /*lint -e730*/                                                    \
        CU_ASSERT_NSTRING_EQUAL(actual, expected, count);  /*lint +e730*/ \
    }while(0)

#define TEST_PASS(msg)       \
/*lint -e717*/      \
    do                      \
    { /*lint -e730*/                      \
        CU_PASS(msg); /*lint +e730*/      \
    }while(0)       \
/*lint +e717*/

#define TEST_FAIL(msg)       \
/*lint -e717*/      \
    do                      \
    { /*lint -e730*/        \
       CU_FAIL(msg); /*lint +e730*/     \
    }while(0)       \
/*lint +e717*/

#define AIT_CUNIT_DBG(X)      CORE_DBG(X)

typedef ULONG AIT_CUNIT_STATUS;

/* FUNCTION DECLERATIONS */
/* run suites and its respective testcase */
BOOLEAN AIT_CUNIT_AddTestSuite(ULONG no_of_suites, ULONG suite_from, ULONG suite_to);
STATUS AIT_TEST_EnableApplicationType(void);
STATUS AIT_TestAll_Interfaces(void);
STATUS AIT_TestAll_Interfaces_err(void);
STATUS AIT_Test_Interfaces_Set1(void);
STATUS AIT_Test_Interfaces_Set2(void);
STATUS AIT_Test_Interfaces_Set3(void);

#endif /*__INC_MHSI_TEST_INTERNAL__*/

