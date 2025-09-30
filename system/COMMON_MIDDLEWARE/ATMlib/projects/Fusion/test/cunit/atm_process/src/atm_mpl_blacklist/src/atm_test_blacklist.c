/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

#include "CUnit.h"
#include "Automated.h"
#include "atm_test_debug.h"

/* project include files */
#include "prefs_stub.h"
#include "atm_test_common.h"
//#include "atm_test_blacklist.h"
#include "atmlib_api.h"
#include "atmlib_mpl_blacklist_message.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_BLACKLIST_TEST_0	"[7.0]  set run level to pvr"
#define MPL_BLACKLIST_TEST_99	"[7.99] set run level to shutdown"

#define MPL_BLACKLIST_TEST_1	"[7.1] Blacklist MPL Error scenarios"		
#define MPL_BLACKLIST_TEST_2	"[7.2] Blacklist MPL Error in PREFS scenarios"	

#define MAX_ARRAY_SIZE	DEFAULT_MAX_PAM_SIZE
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);

static void TestInitalizeBlacklistMpl(void);
static void TestBlacklistMplPrefsErros(void);
static void TestBlacklistMplErrors(void);
static void TestTermBlacklistMpl(void);

static void Test_InitMPLError(void);
static void Test_CommonFlow(void);
static void TestNotInitializedBlacklistMpl(void);
static void Test_WrongParameters(void);
static void Test_ExceedMax(void);
static void Test_PREFSErrorInitMPL(void);
static void Test_PREFSErrorStoreArray(void);
static void Test_PREFSErrorGetArray(void);
static void Test_PREFSErrorClearStorage(void);
static void Test_PREFSErrorTerm(void);
static void Test_TermMPL(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_Error[] = {
	{ "[1] Terminate MPL",				TestTermBlacklistMpl},
	{ "[2] Blacklist MPL uninitialized", TestNotInitializedBlacklistMpl},
	{ "[3] Initialize MPL",				TestInitalizeBlacklistMpl},
	{ "[4] Test wrong arguments scenarios",	TestBlacklistMplErrors},
	{ "[5] Terminate MPL",				TestTermBlacklistMpl},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_PREFSError[] = {
	{ "[1] Init  MPL - PREFS error",	TestBlacklistMplPrefsErros},
	{ "[2] Terminate MPL",				TestTermBlacklistMpl},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	{ MPL_BLACKLIST_TEST_1, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_Error},
	{ MPL_BLACKLIST_TEST_2, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_PREFSError},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
	MPL_BLACKLIST_TEST_1,
	MPL_BLACKLIST_TEST_2,
	NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_MplBlacklist(void)
{
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_BLACKLIST_TEST_0, 3, ATM_TEST_RUN_LEVEL_INIT,
														  ATM_TEST_RUN_LEVEL_PREPARE,
													      ATM_TEST_RUN_LEVEL_ACTIVE);
	
	CU_register_suites(SuitesArray); 
		
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_BLACKLIST_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
	
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;
 
	if (TestsNames[i] != NULL)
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
	return(0);
}

/*---------------------------------------------------------------------------*/
static void TestInitalizeBlacklistMpl(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestInitalizeBlacklistMpl)
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_BLACKLIST_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void TestBlacklistMplErrors(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestBlacklistMplErrors)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_Blacklist_Init(NULL);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

	status = ATMLIB_MPL_Blacklist_RegisterCallback(NULL);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_Blacklist_UnRegisterCallback(0x1);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);
}

/*---------------------------------------------------------------------------*/
static void TestNotInitializedBlacklistMpl(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestNotInitializedBlacklistMpl)
	SYSTEM_STATUS status;
		
	status = ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT);

	status = ATMLIB_MPL_Blacklist_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_BLACKLIST_STATUS_OK);

}

/*---------------------------------------------------------------------------*/
static void TestBlacklistMplPrefsErros(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestBlacklistMplPrefsErros)
	SYSTEM_STATUS status;

	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_Error);
	
	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
		
	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_GetMap(PREFS_API_Session_GetMap_Stub_Error);
	
	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_GetMap(PREFS_API_Session_GetMap_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CreateMap(PREFS_API_Session_CreateMap_Stub_Error);
	
	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_GetMap(PREFS_API_Session_GetMap_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CreateMap(PREFS_API_Session_CreateMap_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CommitPermanent(PREFS_API_Session_CommitPermanent_Stub_Error);
	
	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
	
	/*reset stub back to OK*/
	PREFS_STUB_register_PREFS_API_Session_CommitPermanent(PREFS_API_Session_CommitPermanent_Stub_OK);

	status = ATMLIB_MPL_Blacklist_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void TestTermBlacklistMpl(void)
{
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_Blacklist_Term();
	CU_ASSERT(status == ATMLIB_MPL_BLACKLIST_STATUS_OK);
	
	/*reset stubs back to non-error functions*/
	PREFS_STUB_ResetStub();
}

