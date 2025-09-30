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
#include "atmlib_api.h"
#include "atmlib_mpl_profile_message.h"
#include "rnc_msg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_PM_TEST_0	"[6.0]  set run level to pvr"
#define MPL_PM_TEST_99	"[6.99] set run level to shutdown"

#define MPL_PM_TEST_1	"[6.1] PM MPL Error scenarios"		
#define MPL_PM_TEST_2	"[6.2] PM MPL Error in PREFS scenarios"	

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);

static void TestInitalizePmMpl(void);
static void TestPmMplPrefsErros(void);
static void TestPmMplErrors(void);
static void TestTermPmMpl(void);
static void TestNotInitializedPmMpl(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_Error[] = {
	{ "[1] PM MPL uninitialized", TestNotInitializedPmMpl},
	{ "[2] Terminate MPL",				TestTermPmMpl},
	{ "[3] Test wrong arguments scenarios",	TestPmMplErrors},
	{ "[4] Terminate MPL",				TestTermPmMpl},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	{ MPL_PM_TEST_1, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_Error},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
	MPL_PM_TEST_1,
	NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_MplProfileMessage(void)
{
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_PM_TEST_0, 2, ATM_TEST_RUN_LEVEL_INIT,
														  ATM_TEST_RUN_LEVEL_PREPARE);
	
	CU_register_suites(SuitesArray); 
		
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_PM_TEST_99, 2, ATM_TEST_RUN_LEVEL_ACTIVE,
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
static void TestInitalizePmMpl(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestInitalizePmMpl)
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_PM_Init(ATMLIB_GetMemPool());
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void TestPmMplErrors(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestPmMplErrors)
	SYSTEM_STATUS status;
	uint8_t	* pam_data  = NULL;
	uint32_t pam_length = 0;
	uint32_t msg_handle = RNC_MSG_H_ILLEGAL;
	ATMLIB_MPL_PM_HANDLE pm_handle = 5U;
			
	status = ATMLIB_MPL_PM_Init(NULL);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);
	
	status = ATMLIB_MPL_PM_Init(ATMLIB_GetMemPool());
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);

	status = ATMLIB_MPL_PM_RegisterCallback(NULL);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_PM_UnRegisterCallback(0x01);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);

	/* pm_handle larger than Maximum of 3 */
	status = ATMLIB_MPL_PM_GetProfileMessage(pm_handle, &pam_data, &pam_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_ERROR);

	/* pm_handle does not exist*/
	pm_handle = 2U;
	status = ATMLIB_MPL_PM_GetProfileMessage(pm_handle, &pam_data, &pam_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_ERROR);

	status = ATMLIB_MPL_PM_ReleaseProfileHandle(pm_handle);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_ERROR);

	status = ATMLIB_MPL_PM_ReleaseMessageHandle(msg_handle);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void TestNotInitializedPmMpl(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestNotInitializedPmMpl)
	SYSTEM_STATUS status;
	uint8_t	* pam_data  = NULL;
	uint32_t pam_length = 0;
	uint32_t msg_handle = 0U;
	ATMLIB_MPL_PM_HANDLE pm_handle = 0U;

	status = ATMLIB_MPL_PM_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_PM_RegisterCallback(0x01);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PM_UnRegisterCallback(0x01);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PM_GetProfileMessage(pm_handle, &pam_data, &pam_length);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PM_ReleaseProfileHandle(pm_handle);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PM_ReleaseMessageHandle(msg_handle);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	status = ATMLIB_MPL_PM_Init(ATMLIB_GetMemPool());
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);

	status = ATMLIB_MPL_PM_Init(ATMLIB_GetMemPool());
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_NOT_INIT);
}

/*---------------------------------------------------------------------------*/
static void TestTermPmMpl(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestTermPmMpl)
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_PM_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);
}

