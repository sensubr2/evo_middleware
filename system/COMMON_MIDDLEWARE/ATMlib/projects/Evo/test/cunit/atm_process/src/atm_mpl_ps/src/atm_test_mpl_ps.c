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
#include "atm_test_mpl_ps.h"
#include "atm_test_common.h"
#include "atmlib_mpl_profile_storage.h"
#include "atmlib_mpl_profile_message.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_PS_TEST_0		"[4.0]  set run level to prepare)"
#define MPL_PS_TEST_99		"[4.99] Shutdown the atm in mpl cat(set run level to shutdown)"

#define MPL_PS_TEST_1		"[4.1] No error scenarios"		
#define MPL_PS_TEST_2		"[4.2] Error scenarios"	
#define MPL_PS_TEST_3		"[4.3] Error in PREFS scenarios"	

#define MAX_ARRAY_SIZE	DEFAULT_MAX_PAM_SIZE
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);

static void Test_InitMPL(void);
static void Test_InitMPLError(void);
static void Test_CommonFlow(void);
static void Test_PriorInit(void);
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

static CU_TestInfo TestsArray_NoError[] = {
	{ "[1] Init  MPL",		Test_InitMPL},
	{ "[2] Simple Flow",	Test_CommonFlow},
	{ "[3] Term  MPL",		Test_TermMPL},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Error[] = {
	{ "[1] Call prior to init",		Test_PriorInit},
	{ "[2] Init  MPL",				Test_InitMPL},
	{ "[3] Init  MPL - twice",		Test_InitMPLError},
	{ "[4] Exceed MAX sizes",		Test_ExceedMax},
	{ "[5] Term  MPL",				Test_TermMPL},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_PREFSError[] = {
	{ "[1] Init  MPL - PREFS error",	Test_PREFSErrorInitMPL},
	{ "[2] Init  MPL - no errors",	    Test_InitMPL},
	{ "[3] Store array - PREFS error",	Test_PREFSErrorStoreArray},
	{ "[4] Get array - PREFS error",	Test_PREFSErrorGetArray},
	{ "[5] ClearStorage - PREFS error",	Test_PREFSErrorClearStorage},
	{ "[6] Term - PREFS error",	        Test_PREFSErrorTerm},
	{ "[7] Term  MPL",					Test_TermMPL},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	{ MPL_PS_TEST_1, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_NoError},
	{ MPL_PS_TEST_2, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_Error},
	{ MPL_PS_TEST_3, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_PREFSError},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
	MPL_PS_TEST_1,
	MPL_PS_TEST_2,
	MPL_PS_TEST_3,
	NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_MplProfileStorage(void)
{
	/* init the atm to Prepare state, because in Active state MPL will already be inited*/
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_PS_TEST_0, 2, ATM_TEST_RUN_LEVEL_INIT,
														  ATM_TEST_RUN_LEVEL_PREPARE);
	
	CU_register_suites(SuitesArray); 

	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_PS_TEST_99, 2, ATM_TEST_RUN_LEVEL_ACTIVE,
														  ATM_TEST_RUN_LEVEL_SHUTDOWN);
	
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
static void Test_InitMPL(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InitMPL)
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_PS_Init();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_InitMPLError(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InitMPLError)
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_PS_Init();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
}

/*---------------------------------------------------------------------------*/
static void Test_CommonFlow(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CommonFlow)
	SYSTEM_STATUS status;
	uint8_t array[MAX_ARRAY_SIZE] = {1,2,3,4,5,6,7,8,9,0};
	uint8_t get_array[MAX_ARRAY_SIZE];
	uint8_t * p_get_array;
	uint32_t get_length;
	int cmp = 0;
	
	status = ATMLIB_MPL_PS_StoreByteArray(array, sizeof(array));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);
	
	p_get_array = get_array;
	status = ATMLIB_MPL_PS_GetByteArray(&p_get_array, &get_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);
	
	ATM_TEST_CU_CHECK_P(sizeof(array), get_length);

	cmp = memcmp(array, get_array, get_length);
	ATM_TEST_CU_CHECK_P(cmp, 0);
	
	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);	
}

/*---------------------------------------------------------------------------*/
static void Test_PriorInit(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PriorInit)
	SYSTEM_STATUS status;
	uint8_t array[MAX_ARRAY_SIZE] = {1,2,3,4,5,6,7,8,9,0};
	uint8_t get_array[MAX_ARRAY_SIZE];
	uint8_t * p_get_array;
	uint32_t get_length;
	int cmp = 0;
		
	status = ATMLIB_MPL_PS_StoreByteArray(array, sizeof(array));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	
	p_get_array = get_array;
	status = ATMLIB_MPL_PS_GetByteArray(&p_get_array, &get_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PS_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_NOT_INIT);		
}

/*---------------------------------------------------------------------------*/
static void Test_ExceedMax(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_ExceedMax)
	SYSTEM_STATUS status;
	uint8_t array[MAX_ARRAY_SIZE] = {1,2,3,4,5,6,7,8,9,0};
		
	status = ATMLIB_MPL_PS_StoreByteArray(array, (MAX_ARRAY_SIZE+1));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);
}

/*---------------------------------------------------------------------------*/
static void Test_PREFSErrorInitMPL(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PREFSErrorInitMPL)
	SYSTEM_STATUS status;
	
	PREFS_STUB_register_PREFS_API_Init(PREFS_API_Init_Stub_Error);
	
	status = ATMLIB_MPL_PS_Init();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_ERROR);
	
	ATM_TEST_LOG_REPORT_0("1");	
	
	PREFS_STUB_register_PREFS_API_Init(PREFS_API_Init_Stub_OK);
	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_Error);
	
	status = ATMLIB_MPL_PS_Init();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_ERROR);
		
	ATM_TEST_LOG_REPORT_0("2");	

	PREFS_STUB_register_PREFS_API_CreateSession(PREFS_API_CreateSession_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_GetMap(PREFS_API_Session_GetMap_Stub_Error);
	
	status = ATMLIB_MPL_PS_Init();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_ERROR);
	
	ATM_TEST_LOG_REPORT_0("3");	
	
	PREFS_STUB_register_PREFS_API_Session_GetMap(PREFS_API_Session_GetMap_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CreateMap(PREFS_API_Session_CreateMap_Stub_Error);
	
	status = ATMLIB_MPL_PS_Init();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_ERROR);
	
	ATM_TEST_LOG_REPORT_0("4");	
	
	PREFS_STUB_register_PREFS_API_Session_CreateMap(PREFS_API_Session_CreateMap_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CommitPermanent(PREFS_API_Session_CommitPermanent_Stub_Error);
	
	status = ATMLIB_MPL_PS_Init();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_ERROR);
	
	ATM_TEST_LOG_REPORT_0("5");	
	
	/*reset stub back to OK*/
	PREFS_STUB_register_PREFS_API_Session_CommitPermanent(PREFS_API_Session_CommitPermanent_Stub_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_PREFSErrorStoreArray(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PREFSErrorStoreArray)
	SYSTEM_STATUS status;
	uint8_t array[MAX_ARRAY_SIZE] = {1,2,3,4,5,6,7,8,9,0};
	
	PREFS_STUB_register_PREFS_API_Map_SetByteArray(PREFS_API_Map_SetByteArray_Stub_Error);
	
	status = ATMLIB_MPL_PS_StoreByteArray(array, sizeof(array));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_Map_SetByteArray(PREFS_API_Map_SetByteArray_Stub_OK);
	PREFS_STUB_register_PREFS_API_Map_SetUint32(PREFS_API_Map_SetUint32_Stub_Error);
	
	status = ATMLIB_MPL_PS_StoreByteArray(array, sizeof(array));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_Map_SetByteArray(PREFS_API_Map_SetByteArray_Stub_OK);
	PREFS_STUB_register_PREFS_API_Map_SetUint32(PREFS_API_Map_SetUint32_Stub_OK);
	PREFS_STUB_register_PREFS_API_Session_CommitPermanent(PREFS_API_Session_CommitPermanent_Stub_Error);
	
	status = ATMLIB_MPL_PS_StoreByteArray(array, sizeof(array));
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static void Test_PREFSErrorGetArray(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PREFSErrorStoreArray)
	SYSTEM_STATUS status;
	uint8_t get_array[MAX_ARRAY_SIZE];
	uint8_t * p_get_array;
	uint32_t get_length;
		
	PREFS_STUB_register_PREFS_API_Map_GetUint32(PREFS_API_Map_GetUint32_Stub_Error);
	
	p_get_array = get_array;
	status = ATMLIB_MPL_PS_GetByteArray(&p_get_array, &get_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_Map_GetUint32(PREFS_API_Map_GetUint32_Stub_OK);	
	PREFS_STUB_register_PREFS_API_Map_GetByteArray(PREFS_API_Map_GetByteArray_Stub_Error);
	
	status = ATMLIB_MPL_PS_GetByteArray(&p_get_array, &get_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);	
}

/*---------------------------------------------------------------------------*/
static void Test_PREFSErrorClearStorage(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PREFSErrorClearStorage)
	SYSTEM_STATUS status;
	
	PREFS_STUB_register_PREFS_API_Map_Remove(PREFS_API_Map_Remove_Stub_Error);
	
	/*call 3 times because we call PREFS_API_Map_Remove() 3 times*/
	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);	

	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);	
}

/*---------------------------------------------------------------------------*/
static void Test_PREFSErrorTerm(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PREFSErrorTerm)
	SYSTEM_STATUS status;
	
	PREFS_STUB_register_PREFS_API_DestroySession(PREFS_API_DestroySession_Stub_Error);

	status = ATMLIB_MPL_PS_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_DestroySession(PREFS_API_DestroySession_Stub_OK);	
	PREFS_STUB_register_PREFS_API_Term(PREFS_API_Term_Stub_Error);
	
	status = ATMLIB_MPL_PS_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PS_STATUS_ERROR);
	
	PREFS_STUB_register_PREFS_API_Term(PREFS_API_Term_Stub_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_TermMPL(void)
{
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_PS_Term();
	CU_ASSERT(status == ATMLIB_MPL_PS_STATUS_OK);
	
	/*reset stubs back to non-error functions*/
	PREFS_STUB_ResetStub();
}

