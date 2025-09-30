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

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "asm_test_suites.h"
#include "asm_test_utils.h"
#include "asm_test_debug.h"




/******************************************************************************\
  \Definitions
\******************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
ASM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_3(void);
static int asmTestSuiteCleanup_3(void);

static void asmTest3_0(void);
static void asmTest3_1(void);
static void asmTest3_2(void);
static void asmTest3_3(void);
static void asmTest3_4(void);
static void asmTest3_5(void);
static void asmTest3_6(void);
static void asmTest3_7(void);
static void asmTest3_99(void);

											


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_3[] = {
	{ "[3.0] Init MCM and ASM session", asmTest3_0 },
	{ "[3.1] Create record session1", asmTest3_1 },
	{ "[3.2] Destroy record session1", asmTest3_2 },
	{ "[3.3] Create live session2", asmTest3_3 },
	{ "[3.4] Create record session2", asmTest3_4 },
	{ "[3.5] Destroy live session2", asmTest3_5 },
	{ "[3.6] Destroy record session2", asmTest3_6 },
	{ "[3.7] Create live session no SCTE35", asmTest3_7 },
	{ "[3.8] Terminate MCM and ASM session", asmTest3_99 }
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

static void asmTest3_0(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_0");

  ASM_TEST_LOG_FN_ENTRY();
	InitAndRegisterMCM();
	InitASMSession();
	return;
}
/*===========================================================================*/
static void asmTest3_1(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_1");

  ASM_TEST_LOG_FN_ENTRY();
	CreateAndRunRecord1();
	return;
}
/*===========================================================================*/
static void asmTest3_2(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_2");

  ASM_TEST_LOG_FN_ENTRY();
	StopAndDestroyRecord1();
	return;
}
/*===========================================================================*/
static void asmTest3_3(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_3");

  ASM_TEST_LOG_FN_ENTRY();
	CreateAndRunLive2();
	return;
}
/*===========================================================================*/
static void asmTest3_4(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_4");

  ASM_TEST_LOG_FN_ENTRY();
	CreateAndRunRecord2();
	return;
}
/*===========================================================================*/
static void asmTest3_5(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_5");

  ASM_TEST_LOG_FN_ENTRY();
	StopAndDestroyLive2();
	return;
}
/*===========================================================================*/
static void asmTest3_6(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_6");

  ASM_TEST_LOG_FN_ENTRY();
	StopAndDestroyRecord2();
	return;
}

/*===========================================================================*/
static void asmTest3_7(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_7");

  ASM_TEST_LOG_FN_ENTRY();
	CreateAndRunLive1NoSCTE();
	StopAndDestroyLive1();
	return;
}
/*===========================================================================*/
static void asmTest3_99(void)
{
  DIAG_DECLARE_FUNCTION("asmTest3_99");

  ASM_TEST_LOG_FN_ENTRY();
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}
/*===========================================================================*/
void ASM_TEST_addSuite_3(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_3, asmTestSuiteCleanup_3); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_3)/sizeof(asmTestSuiteTestsArray_3[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_3[i].pName, asmTestSuiteTestsArray_3[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_3[testNumber].pName, asmTestSuiteTestsArray_3[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_3(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_3(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/


