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
#include "systemobject.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "memman.h"
#include "memman_api.h"
#include "diag.h"
#include "asm_test_suites.h"
#include "asm_test_debug.h"
#include <unistd.h>
#include "asm_test_vgv.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/
#define TEST_ASMLIB_CONFIG_FILE "/NDS/config/asmlib.cfg"
#define TEST_ASMLIB_CONFIG_FILE_BACKUP "/NDS/config/asmlib_backup.cfg"
#define TEST_ASMLIB_CONFIG_FILE_BAD1 "/NDS/config/asmlib_bad1.cfg"

#define TEST_ASM_CONFIG_FILE "/NDS/config/asm.cfg"
#define TEST_ASM_CONFIG_FILE_BACKUP "/NDS/config/asm_backup.cfg"
#define TEST_ASM_CONFIG_FILE_BAD1 "/NDS/config/asm_bad1.cfg"


/*****************************************************************************\
  \Variables
\*****************************************************************************/
ASM_TEST_DECLARE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_0(void);
static int asmTestSuiteCleanup_0(void);
static void asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequest newRunLevel);
static void asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequest newRunLevel);
static void asmTestASM_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel);

static void asmTest0_0(void);
static void asmTest0_1(void);
static void asmTest0_1a(void);
static void asmTest0_2(void);
static void asmTest0_3(void);
static void asmTest0_4(void);
static void asmTest0_5(void);
static void asmTest0_6(void);
static void asmTest0_7(void);
static void asmTest0_8(void);
static void asmTest0_9(void);
static void asmTest0_10(void);
static void asmTest0_11(void);
static void asmTest0_12(void);
static void asmTest0_99(void);
static void asmTest0_13(void);
static void asmTest0_14(void);
static void asmTest0_15(void);
static void asmTest0_16(void);
static void asmTest0_17(void);
static void asmTest0_18(void);


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_0[] = {
	{ "[0.0] asm init test process", asmTest0_0 },
	{ "[0.1] asm init (SYSINIT_RunLevelRequestInitialise)", asmTest0_1 },
	{ "[0.2] asm prepare (SYSINIT_RunLevelRequestPrepare)", asmTest0_2 },
	{ "[0.3] asm activate (SYSINIT_RunLevelRequestActive)", asmTest0_3 },
	{ "[0.4] asm PVR (SYSINIT_RunLevelRequestPVR)", asmTest0_4 },
	{ "[0.5] asm standby (SYSINIT_RunLevelRequestStandby)", asmTest0_5 },
	{ "[0.6] asm shutdown (SYSINIT_RunLevelRequestShutdown)", asmTest0_6 },
	{ "[0.7] asm init (SYSINIT_RunLevelRequestInitialise) with error", asmTest0_7 },
	{ "[0.8] asm prepare (SYSINIT_RunLevelRequestPrepare) with error", asmTest0_8 },
	{ "[0.9] asm activate (SYSINIT_RunLevelRequestActive) with error", asmTest0_9 },
	{ "[0.10] asm PVR (SYSINIT_RunLevelRequestPVR) with error", asmTest0_10 },
	{ "[0.11] asm standby (SYSINIT_RunLevelRequestStandby) with error", asmTest0_11 },
	{ "[0.12] asm shutdown (SYSINIT_RunLevelRequestShutdown) with error", asmTest0_12 },
	{ "[0.13] asm init missing mempool params in config file(SYSINIT_RunLevelRequestInitialise)", asmTest0_1a },
	{ "[0.14] asm shutdown (SYSINIT_RunLevelRequestShutdown)", asmTest0_6 },
	{ "[0.15] asm term test process", asmTest0_99 },
	{ "[0.16] asm run level request Undef state", asmTest0_13 },
	{ "[0.17] asm run level request with an illegal number", asmTest0_14 },
	{ "[0.18] asm shutdown (SYSINIT_RunLevelRequestShutdown) with error and timeout", asmTest0_15 },
	{ "[0.19] Version string", asmTest0_16 },
	{ "[0.20] asm LOWPOWER (SYSINIT_RunLevelRequestLowPower)", asmTest0_17},
	{ "[0.21] asm LOWPOWER (SYSINIT_RunLevelRequestLowPower) with error", asmTest0_18 }

	
	

};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void asmTest0_0(void)
{
	/* setting time */
	int32_t local_offset = 0;
	struct timespec curtime;
	SYSTEMTIME_CLOCK_CALENDAR clockcalendar;
    SYSTEM_STATUS	status;
  
	DIAG_DECLARE_FUNCTION("asmTest0_0");

	clock_gettime(CLOCK_REALTIME, &curtime);
	ASM_TEST_TRY(SYSTEMTIME_Init());
	ASM_TEST_TRY(SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)curtime.tv_sec,&clockcalendar));
	ASM_TEST_TRY(SYSTEMTIME_SetTime(&clockcalendar,local_offset));
	ASM_TEST_TRY(SYSTEMTIME_AddSeconds((SYSTEMTIME_TIMEDATE *)&curtime.tv_sec,SYSTEMTIME_SECS_IN_DAY*30));
	ASM_TEST_TRY(SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)curtime.tv_sec,&clockcalendar));
	ASM_TEST_TRY(SYSTEMTIME_SetFutureOffset(&clockcalendar, local_offset));

	ASM_TEST_TRY(MEMMAN_API_Init());
	ASM_TEST_TRY(MEMMAN_API_MemoryInit(NULL, 1024 * 5 * 1000 /*init size=10kb */, 2048 /*chunk size=2kb */, MEMMAN_API_MEMORY_POOL_NO_LIMIT));

	SYSTEMUTIL_THR_SetProcessName("MW_Process", 11U);

	if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
	{
		status = ASM_TEST_REGISTER_LOGGING_ID();
		status = ASM_TEST_SET_TRACE_SETTINGS();
	}

	ASM_TEST_ITC_InitExternalTask();

	ASM_VGV_STUBS_Init();

	return;
}
/*===========================================================================*/
static void asmTest0_1(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_1");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise);
  return;
}
/*===========================================================================*/
static void asmTest0_1a(void)
{
  
  /* uses modified asm.cfg and asmlib.cfg, should use default values for creating memory pool */
  int res=0;
  DIAG_DECLARE_FUNCTION("asmTest0_1a");


#ifndef STBS
  
  
  ASM_TEST_LOG_FN_ENTRY();
  
  ASM_TEST_LOG_LOW_REPORT_0("ASM ERROR CASE TESTS START");

  /* save good config file and copy bad config file*/
  res = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
  ASM_TEST_LOG_LOW_REPORT_1("backup asmlib config file returned %d ", res);
  ASM_CHECK_TRUE(res==0);

  (void)unlink(STD_CONFIG_NAME);

  res = rename (BAD1_CONFIG_NAME, STD_CONFIG_NAME);
  ASM_TEST_LOG_LOW_REPORT_1("rename asmlib enable_false_config returned %d ", res);
  ASM_CHECK_TRUE(res==0);
  
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise);
  
  /* restore good config file */
  res = rename (STD_CONFIG_NAME, BAD1_CONFIG_NAME);
  ASM_TEST_LOG_LOW_REPORT_1("rename asmlib config to enable_false_config file returned %d ", res);
  ASM_CHECK_TRUE(res==0);

  (void)unlink(STD_CONFIG_NAME);

  res = rename (BAK_CONFIG_NAME, STD_CONFIG_NAME);
  ASM_TEST_LOG_LOW_REPORT_1("restore asmlib config file returned %d ", res);
  ASM_CHECK_TRUE(res==0);
#endif 

  return;
  
}
/*===========================================================================*/
static void asmTest0_2(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_2");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare);
  return;
}
/*===========================================================================*/
static void asmTest0_3(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_3");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestActive);
  return;
}
/*===========================================================================*/
static void asmTest0_4(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_4");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestPVR);
  return;
}

static void asmTest0_5(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_5");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestStandby);
  return;
}
/*===========================================================================*/
static void asmTest0_6(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_6");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown);
  ASM_TEST_Time_Delay(1U);
  return;
}

/*===========================================================================*/
static void asmTest0_7(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_7");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestInitialise);
  return;
}

/*===========================================================================*/
static void asmTest0_8(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_8");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestPrepare);
  return;
}

/*===========================================================================*/
static void asmTest0_9(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_9");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestActive);
  return;
}

/*===========================================================================*/
static void asmTest0_10(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_10");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestPVR);
  return;
}

/*===========================================================================*/
static void asmTest0_11(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_11");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestStandby);
  return;
}

/*===========================================================================*/
static void asmTest0_12(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_12");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestShutdown);
  return;
}

/*===========================================================================*/
static void asmTest0_13(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_13");

  ASM_TEST_LOG_FN_ENTRY();
  
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestUndef);
  return;
}

/*===========================================================================*/
static void asmTest0_14(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_14");

  ASM_TEST_LOG_FN_ENTRY();
  
  asmTestASM_RunLevelRequestWithError((SYSINIT_RunLevelRequest)124);

  ASM_TEST_Time_Delay(1U);

  ASM_TEST_LOG_LOW_REPORT_0("ASM ERROR CASE TESTS END");


  return;
}
/*===========================================================================*/
static void asmTest0_15(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_15");

  ASM_TEST_LOG_FN_ENTRY();
  ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, 1234));

  return;
}

/*===========================================================================*/
static void asmTest0_16(void)
{
	char versionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];
	DIAG_DECLARE_FUNCTION("asmTest0_16");


	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_GetVersionString(versionString));
	return;
}

/*===========================================================================*/
static void asmTest0_17(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_17");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequestLowPower);
  return;
}

/*===========================================================================*/
static void asmTest0_18(void)
{
  DIAG_DECLARE_FUNCTION("asmTest0_18");

  ASM_TEST_LOG_FN_ENTRY();
  asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequestLowPower);
  return;
}

/*===========================================================================*/
static void asmTest0_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest0_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_ITC_TermExternalTask();

	ASM_TEST_DeleteTestQueues();
	(void)DIAG_LOG_Term();
	(void)MEMMAN_API_Term();
	return;
}
/*===========================================================================*/
void ASM_TEST_addSuite_0(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_0, asmTestSuiteCleanup_0); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_0)/sizeof(asmTestSuiteTestsArray_0[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_0[i].pName, asmTestSuiteTestsArray_0[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_0[testNumber].pName, asmTestSuiteTestsArray_0[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}
/*===========================================================================*/
static void asmTestASM_RunLevelRequest(SYSINIT_RunLevelRequest newRunLevel){
  DIAG_DECLARE_FUNCTION("asmTestASM_RunLevelRequest");

  ASM_TEST_LOG_LOW_REPORT_1("Request ASM new run level =%d", newRunLevel);
	ASM_TEST_TRY(ASM_RunLevelRequest(newRunLevel, 1234));
	asmTestASM_RunLevelRequestNotification(newRunLevel);
}

/*===========================================================================*/
static void asmTestASM_RunLevelRequestWithError(SYSINIT_RunLevelRequest newRunLevel)
{
  DIAG_DECLARE_FUNCTION("asmTestASM_RunLevelRequestWithError");

  ASM_TEST_LOG_LOW_REPORT_1("Request ASM new run level =%d", newRunLevel);
	ASM_TEST_FAILURE(ASM_RunLevelRequest(newRunLevel, 1234));
}

/*===========================================================================*/
static void asmTestASM_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel){
	SYSINIT_API_RunLevelNotification newRunLevelNotification;

  DIAG_DECLARE_FUNCTION("asmTestASM_RunLevelRequestNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	CU_ASSERT_EQUAL_FATAL(newRunLevel, newRunLevelNotification);
	ASM_TEST_LOG_LOW_REPORT_2("Received runlevel=%d, requested runlevel=%d", newRunLevelNotification, newRunLevel);
}

/*===========================================================================*/
static int asmTestSuiteInit_0(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_0(void)
{
	return 0; /* SUCCESS */
}

