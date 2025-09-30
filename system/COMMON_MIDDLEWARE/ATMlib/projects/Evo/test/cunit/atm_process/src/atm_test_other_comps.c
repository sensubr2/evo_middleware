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
#include <fcntl.h>

#include "sysinit_api.h"
#include "atm_test_suites.h"
#include "atm_test_debug.h"
#include "ssm_common.h"
#include "pcat_view.h"
/******************************************************************************\
  \Definitions
\******************************************************************************/
ATM_TEST_DEFINE_LOGGING_ID

#define MAX_TEST_NAMES 25
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char *TestsNames[MAX_TEST_NAMES];
static int TestNamesCounter = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int StoreTestName(char* test_name);

void SSM_RunLevel(void);

void PCAT_RunLevel(void);

void SBM_RunLevel(void);

void SBM_Request_PVR_RunLevel(void);

void SBM_Request_LP_RunLevel(void);

void SSM_RunLevelTerm(void);

void PCAT_RunLevelTerm(void);

void SBM_RunLevelTerm(void);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo ATM_TEST_OtherCompsArray[] = {
		{ "[0]SSM Run level  (init->prepare->active)",				   SSM_RunLevel},
		{ "[1]PCAT Run level (init->prepare->active->PVR)",		   	   PCAT_RunLevel},
		{ "[2]PCAT Run level (term)",		   	   	   PCAT_RunLevelTerm},
		{ "[3]SSM Run level  (term)",				   SSM_RunLevelTerm},	
		{ "[4]SBM Run level (init->prepare->active->PVR)",		   	   SBM_RunLevel},
		{ "[5]SBM Run level (term)",		   	   	   SBM_RunLevelTerm},
		{ "[6]SBM Run level (PVR)",    SBM_Request_PVR_RunLevel},
		{ "[7]SBM Run level (Lowpower)",    SBM_Request_LP_RunLevel},
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void ATM_TEST_OtherCompsSuite(const char *suiteName, int numOfTests, ...)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_OtherCompsSuite)
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	StoreTestName(suiteName);
	pSuite = CU_add_suite(suiteName, Init_PrintTestName, ATM_TEST_NULL); 
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(ATM_TEST_OtherCompsArray)/sizeof(ATM_TEST_OtherCompsArray[0])); i++){
            CU_add_test(pSuite, ATM_TEST_OtherCompsArray[i].pName, ATM_TEST_OtherCompsArray[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
        
		ATM_TEST_LOG_REPORT_1("TEST: %s", suiteName);

		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
           	CU_add_test(pSuite, ATM_TEST_OtherCompsArray[testNumber].pName, ATM_TEST_OtherCompsArray[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*---------------------------------------------------------------------------*/
void ATM_TEST_AddSuite_InitCompsPreATM(void)
{
	ATM_TEST_OtherCompsSuite("InitCompsPreATM",2,0,1);
}
/*---------------------------------------------------------------------------*/
void ATM_TEST_AddSuite_TermCompsPreATM(void)
{
	ATM_TEST_OtherCompsSuite("TermCompsPreATM",2,2,3);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
static int StoreTestName(char* test_name)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(StoreTestName)
	if (TestNamesCounter < MAX_TEST_NAMES)
	{
		TestsNames[TestNamesCounter] = test_name;
		TestNamesCounter++;
	}
	else
	{
		ATM_TEST_LOG_REPORT_1("Increase MAX_TEST_NAMES. Should be greater than:[%d]", MAX_TEST_NAMES);
	}
	return (0);
}

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;

	if ((i < TestNamesCounter) && (i < MAX_TEST_NAMES))
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return (0);
}


/*---------------------------------------------------------------------------*/
void SSM_RunLevel(void)
{
	/* initialize the ssm server */
	SYSTEM_STATUS status = SSM_STATUS_OK;
	SYSINIT_API_RunLevelNotification newRunLevelNotification;
	status = SSM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = SSM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = SSM_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
}

/*---------------------------------------------------------------------------*/
void PCAT_RunLevel(void)
{
	/* initialize pcat */
	SYSTEM_STATUS status = PCAT_VIEW_STATUS_OK;
	SYSINIT_API_RunLevelNotification newRunLevelNotification;
	
	status = PCAT_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = PCAT_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = PCAT_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
		
	status = PCAT_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
}
/*---------------------------------------------------------------------------*/
void SBM_RunLevel(void)
{
	/* initialize sbm */
	SYSTEM_STATUS status = SYSINIT_STATUS_OK;
	SYSINIT_API_RunLevelNotification newRunLevelNotification;
	
	status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
		
	status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
}


void SBM_Request_PVR_RunLevel(void)
{
    SYSTEM_STATUS status = SYSINIT_STATUS_OK;
    SYSINIT_API_RunLevelNotification newRunLevelNotification;

    status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234U);
    CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

    ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
            ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
            sizeof(newRunLevelNotification), &newRunLevelNotification);
}

void SBM_Request_LP_RunLevel(void)
{
    SYSTEM_STATUS status = SYSINIT_STATUS_OK;
    SYSINIT_API_RunLevelNotification newRunLevelNotification;

    status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestLowPower, 1234U);
    CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);

    ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
            ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
            sizeof(newRunLevelNotification), &newRunLevelNotification);
}

/*---------------------------------------------------------------------------*/
void SSM_RunLevelTerm(void)
{
}
/*---------------------------------------------------------------------------*/
void PCAT_RunLevelTerm(void)
{
}
/*---------------------------------------------------------------------------*/
void SBM_RunLevelTerm(void)
{
/*
	SYSTEM_STATUS status = SYSINIT_STATUS_OK;
	SYSINIT_API_RunLevelNotification newRunLevelNotification;
	
	status = SBM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, 1234U);
	CU_ASSERT_EQUAL(status,SYSINIT_STATUS_OK);
	
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);
		*/
}
