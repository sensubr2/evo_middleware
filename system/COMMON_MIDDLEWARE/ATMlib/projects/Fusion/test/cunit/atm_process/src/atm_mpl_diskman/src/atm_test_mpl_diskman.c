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
#include "atm_test_mpl_diskman.h"
#include "pdm_fs_stub.h"
#include "atm_test_common.h"
#include "atmlib_mpl_disk_man.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_DM_TEST_0		"[5.0]  set run level to prepare"
#define MPL_DM_TEST_99		"[5.99] Shutdown the atm - set run level to shutdown"

#define MPL_DM_TEST_1		"[5.1] No error scenarios"		
#define MPL_DM_TEST_2		"[5.2] Error scenarios"	
#define MPL_DM_TEST_3		"[5.3] Error in PDM_FS scenarios"	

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
static void Test_PDM_FS_ErrorInitMPL(void);
static void Test_PDM_FSErrorTerm(void);
static void Test_DiskRequestErrorCases(void);
static void Test_DiskStateErrorCases(void);
static void Test_TermMPL(void);
static void Test_Reset_PDM_FS_Stubs(void);

static void cb_state_listener(ATMLIB_MPL_DISK_MAN_STATE disk_state);
/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_NoError[] = {
	{ "[1] Need to Term MPL (in order to Init again)",		Test_TermMPL},
	{ "[2] Init  MPL",		Test_InitMPL},
	{ "[4] Term  MPL",		Test_TermMPL},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Error[] = {
	{ "[1] Call prior to init",		Test_PriorInit},
	{ "[2] Init  MPL",				Test_InitMPL},
	{ "[3] Init  MPL - twice",		Test_InitMPLError},
	{ "[5] Term  MPL",				Test_TermMPL},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_PDM_FS_Error[] = {
	{ "[1] Init  MPL - PDM_FS error",	Test_PDM_FS_ErrorInitMPL},
	{ "[2] Init  MPL - no errors",	    Test_InitMPL},
	{ "[3] Error in DiskRequest API",	Test_DiskRequestErrorCases},
	{ "[4] Term  MPL after diskrequest",Test_TermMPL},
	{ "[5] Init  MPL after diskrequest",Test_InitMPL},
	{ "[6] Error in DiskState", 		Test_DiskStateErrorCases},
	{ "[7] Term - PDM_FS error",	    Test_PDM_FSErrorTerm},
	{ "[9] Reset Stubs",				Test_Reset_PDM_FS_Stubs},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	{ MPL_DM_TEST_1, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_NoError},
	{ MPL_DM_TEST_2, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_Error},
	{ MPL_DM_TEST_3, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_PDM_FS_Error},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
	MPL_DM_TEST_1,
	MPL_DM_TEST_2,
	MPL_DM_TEST_3,
	NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_MplDiskMan(void)
{
	/* init the atm to Active state, because in PVR state MPL will already be inited*/
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_DM_TEST_0, 3, ATM_TEST_RUN_LEVEL_INIT,
														 ATM_TEST_RUN_LEVEL_PREPARE,
													     ATM_TEST_RUN_LEVEL_ACTIVE);
	
	CU_register_suites(SuitesArray); 
		
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_DM_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
	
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
	
	status = ATMLIB_MPL_DISK_MAN_Init(cb_state_listener);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_InitMPLError(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InitMPLError)
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_DISK_MAN_Init(cb_state_listener);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);
}

/*---------------------------------------------------------------------------*/
static void Test_PriorInit(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PriorInit)
	SYSTEM_STATUS status;
	bool val_bool;
	
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(&val_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(&val_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(E_ATMLIB_MPL_DISK_MAN_STATE_NONE);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_DISK_MAN_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);	
}

/*---------------------------------------------------------------------------*/
static void Test_PDM_FS_ErrorInitMPL(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PDM_FS_ErrorInitMPL)
	SYSTEM_STATUS status;
	
	PDM_FS_STUB_register_PDM_FS_Init(PDM_FS_Init_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_Init(cb_state_listener);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	PDM_FS_STUB_register_PDM_FS_Init(PDM_FS_Init_Stub_OK);
	PDM_FS_STUB_register_PDM_FS_RegisterStateListener(PDM_FS_RegisterStateListener_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_Init(cb_state_listener);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	PDM_FS_STUB_register_PDM_FS_RegisterStateListener(PDM_FS_RegisterStateListener_Stub_OK);	
}

/*---------------------------------------------------------------------------*/
static void Test_PDM_FSErrorTerm(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PDM_FS_ErrorTermMPL)
	SYSTEM_STATUS status;
	
	PDM_FS_STUB_register_PDM_FS_Term(PDM_FS_Term_Stub_Error);
	PDM_FS_STUB_register_PDM_FS_UnregisterStateListener(PDM_FS_UnregisterStateListener_Stub_Error);
	
	/*term always returns OK*/
	status = ATMLIB_MPL_DISK_MAN_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
	
	PDM_FS_STUB_register_PDM_FS_Term(PDM_FS_Term_Stub_OK);
	PDM_FS_STUB_register_PDM_FS_Term(PDM_FS_Term_Stub_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_DiskRequestErrorCases(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DiskRequestErrorCases)
	SYSTEM_STATUS status;
	
	/*(case 1) PDM_FS fails for request =true*/
	PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	/*(case 2) PDM_FS fails for request =false (fisrt need to request=true and then release (request=false)*/
	PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub_OK);
	
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
	
	PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub_OK);
	
	/*request=false twice - should get an error on the second time*/
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);

        /*second request will also give status ok since the case  when DiskRefCounter is zero or less  is handled inside the API*/
	status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);	
}
/*---------------------------------------------------------------------------*/
static void Test_DiskStateErrorCases(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DiskStateErrorCases)
	SYSTEM_STATUS status;
	bool is_disk_active;
	
	/*disk in active state*/
	PDM_FS_STUB_register_PDM_FS_GetCurrentState(PDM_FS_GetCurrentState_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(&is_disk_active);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	PDM_FS_STUB_register_PDM_FS_GetCurrentState(PDM_FS_GetCurrentState_Stub_OK);
	
	/*handle complete*/
	PDM_FS_STUB_register_PDM_FS_AcknowledgeStateChange(PDM_FS_AcknowledgeStateChange_Stub_Error);
	
	status = ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(E_ATMLIB_MPL_DISK_MAN_STATE_IDLE_PENDING);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	PDM_FS_STUB_register_PDM_FS_AcknowledgeStateChange(PDM_FS_AcknowledgeStateChange_Stub_Error);
}

/*---------------------------------------------------------------------------*/
static void Test_TermMPL(void)
{
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_DISK_MAN_Term();
	CU_ASSERT(status == ATMLIB_MPL_DISK_MAN_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_Reset_PDM_FS_Stubs(void)
{
	/*reset stubs back to non-error functions*/
	PDM_FS_STUB_ResetStub();
}
/*---------------------------------------------------------------------------*/
static void cb_state_listener(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
	/*do nothing*/
}
