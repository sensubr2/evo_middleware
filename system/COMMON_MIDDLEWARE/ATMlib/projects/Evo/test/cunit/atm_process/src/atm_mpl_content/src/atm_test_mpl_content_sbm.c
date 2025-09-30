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
#include "nds/xstd.h"
#include "system_common.h"
#include "atm_test_debug.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "atm_test_common.h"
#include "sbm_stub.h"
#include "atm_test_mpl_content_common.h"
#include "campman.h"
#include "carman.h"
#include "atmlib_mpl_cat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CONTENT_SBM_TEST_0	"[3.1.0] Initialize the ATM (set run level to PVR)"	
#define MPL_CONTENT_SBM_TEST_97	"[3.1.97] Init Post ATM components on Mpl Content"	
#define MPL_CONTENT_SBM_TEST_98	"[3.1.98] Term Post ATM components on Mpl Content"	
#define MPL_CONTENT_SBM_TEST_99	"[3.1.99] Shutdown the ATM (set run level to Shutdown)"

#define MPL_CONTENT_SBM_TEST_00	"[3.1.0] Check consistent DB"								
#define MPL_CONTENT_SBM_TEST_1	"[3.1.1] Init and Register"						
#define MPL_CONTENT_SBM_TEST_2	"[3.1.2] Asset Acquisition Request"					
#define MPL_CONTENT_SBM_TEST_3	"[3.1.3] Asset Cancellation Request"	
#define MPL_CONTENT_SBM_TEST_4	"[3.1.4] Asset Acquisition Request and cancel"		
#define MPL_CONTENT_SBM_TEST_5	"[3.1.5] Asset Cancellation Request and cancel"
#define MPL_CONTENT_SBM_TEST_6	"[3.1.6] Error tests - invalid params"
#define MPL_CONTENT_SBM_TEST_7	"[3.1.7] SBM errors"			
		
typedef enum SBM_STUB_ASSET_STATUS_
{
	E_SBM_ASSET_STATUS_UNDEF = 0,		/*undef*/
	E_SBM_ASSET_STATUS_DOWNLOADED,		/*event has been downloaded*/
	E_SBM_ASSET_STATUS_CANCELLED		/*event has been cancelled*/
}SBM_STUB_ASSET_STATUS;		

#define MAX_ASSET_ACQUISITION_TYPES		2U
			
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool AssetAcquisitionEnabled = false;
static bool IsContentReady = false;
static uint32_t		maxAssetsAllowed = 0;

/*session for requesting assets*/
static ATMLIB_MPL_CONTENT_SESSION_HANDLE AssetAcquisitionRequestSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;

/*session for cancelling assets*/
static ATMLIB_MPL_CONTENT_SESSION_HANDLE AssetAcquisitionCancelSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;

static SBM_STUB_ASSET_STATUS AssetStatus = E_SBM_ASSET_STATUS_UNDEF;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);

static void Test_EnableAssetAcquisition(void);
static void Test_InitMPLContent(void);
static void Test_TermMPLContent(void);
static void Test_StartSessionAssetRequest(void);
static void Test_StartSessionAssetCancel(void);
static void Test_EndSessionAssetRequest(void);
static void Test_EndSessionAssetCancel(void);
static void Test_CancelSessionAssetRequest(void);
static void Test_CancelSessionAssetCancel(void);
static void Test_AssetAcquisition(void);
static void Test_AssetAcquisitionRequestExceedMax(void);
static void Test_AssetCancellation(void);
static void Test_AssetCancellationExceedMax(void);
static void Test_CallPriorInit(void);
static void Test_ApiInvalidParams(void);
static void Test_InitSBMErrors(void);
static void Test_PvrStateSBMErrors(void);
static void Test_EnableAssetAcquisitionSBMErrors(void);
static void Test_DisableAssetAcquisitionSBMErrors(void);
static void Test_StartEndSessionSBMErrors(void);
static void Test_CorruptDb(void);
static void Test_RestoreDb(void);
static void SetDisabled(void);
static void SetEnabled(void);
static void Test_CheckDBIntegrityTrue(void);


/*listener functions*/
static void ReadyNotifyFunc(void);
static void AssetAcquisitionEnabledNotifyFunc(void);
static void AssetAcquisitionNotifyListener(uint32_t instance_id,
								           ATMLIB_CONTENT_ASSET_ACQUISITION_STATE asset_notify_stat);
static void MplContentReadyNotifyFunc(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_InitAndRegister[] = {
	{ "[1] Enable Asset Acquisition",				Test_EnableAssetAcquisition },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_AssetAcquisitionRequest[] = {
	{ "[1] Start session (asset request)",			Test_StartSessionAssetRequest },
	{ "[2] Asset Acquisition - 10 events",			Test_AssetAcquisition },
	{ "[3] End session (asset request)",			Test_EndSessionAssetRequest },
	{ "[4] Start session (asset request)",			Test_StartSessionAssetRequest },
	{ "[5] Asset Acquisition - exceed max(600)",	Test_AssetAcquisitionRequestExceedMax },
	{ "[6] End session (asset request)",			Test_EndSessionAssetRequest },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_TestsArray_AssetCancellationRequest[] = {
	{ "[1] Start session (asset cancel)",			Test_StartSessionAssetCancel },
	{ "[2] Asset Cancellation - 10 events",			Test_AssetCancellation },
	{ "[3] End session (asset cancel)",				Test_EndSessionAssetCancel },
	{ "[4] Start session (asset cancel)",			Test_StartSessionAssetCancel },
	{ "[5] Asset Acquisition - exceed max(600)",	Test_AssetCancellationExceedMax },
	{ "[6] End session (asset cancel)",				Test_EndSessionAssetCancel },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_AssetAcquisitionRequestAndCancel[] = {
	{ "[1] Start session for cancel (asset request)",		Test_StartSessionAssetRequest },
	{ "[2] Asset Acquisition (for cancel)- 10 events",		Test_AssetAcquisition },
	{ "[3] Cancel session (asset request)",					Test_CancelSessionAssetRequest },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_AssetCancellationAndCancel[] = {
	{ "[1] Start session for cancel (asset cancel)",		Test_StartSessionAssetCancel},
	{ "[2] Asset Cancellation (for cancel) - 10 events",	Test_AssetCancellation },
	{ "[3] Cancel_session (asset cancel)",					Test_CancelSessionAssetCancel },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InvalidParams[] = {
	{ "[1] Term MPL content",								Test_TermMPLContent },
	{ "[2] Call prior Init", 								Test_CallPriorInit },									
	{ "[3] call APIs with invalid params",					Test_ApiInvalidParams},
	{ "[4] Init MPl content (for shutdown)", 				Test_InitMPLContent },
	CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_SBMErrors[] = {
	{ "[1] Term MPL content",								Test_TermMPLContent },
	{ "[2] Call Init-SBM errors", 							Test_InitSBMErrors },
	{ "[4] Call PvrState-SBM errors", 						Test_PvrStateSBMErrors },
	{ "[5] Call EnableAssetAcquisition-SBM errors", 		Test_EnableAssetAcquisitionSBMErrors },
	{ "[6] Call DisableAssetAcquisition-SBM errors", 		Test_DisableAssetAcquisitionSBMErrors },
	{ "[8] Call Start-EndSession-SBM errors", 				Test_StartEndSessionSBMErrors },	
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CorruptedDB[] = {    
 	{ "[1] Populate consistent DB",			Test_CorruptDb },
    { "[2] Set Disabled",                   SetDisabled},
    { "[3] Set Enabled",                    SetEnabled},
	{ "[4] Check DB integrity (true)",		Test_CheckDBIntegrityTrue },
    { "[5] Set Disabled",                   SetDisabled},  
	{ "[6] Restore Db",		                Test_RestoreDb },
        
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
	{ MPL_CONTENT_SBM_TEST_00, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CorruptedDB},
    { MPL_CONTENT_SBM_TEST_1, Init_PrintTestName, ATM_TEST_NULL, TestsArray_InitAndRegister},
	{ MPL_CONTENT_SBM_TEST_2, Init_PrintTestName, ATM_TEST_NULL, TestsArray_AssetAcquisitionRequest},
	{ MPL_CONTENT_SBM_TEST_3, Init_PrintTestName, ATM_TEST_NULL, TestsArray_TestsArray_AssetCancellationRequest},
	{ MPL_CONTENT_SBM_TEST_4, Init_PrintTestName, ATM_TEST_NULL, TestsArray_AssetAcquisitionRequestAndCancel},
	{ MPL_CONTENT_SBM_TEST_5, Init_PrintTestName, ATM_TEST_NULL, TestsArray_AssetCancellationAndCancel},
	{ MPL_CONTENT_SBM_TEST_6, Init_PrintTestName, ATM_TEST_NULL, TestsArray_InvalidParams},
	{ MPL_CONTENT_SBM_TEST_7, Init_PrintTestName, ATM_TEST_NULL, TestsArray_SBMErrors},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
    MPL_CONTENT_SBM_TEST_00,
    MPL_CONTENT_SBM_TEST_1,
	MPL_CONTENT_SBM_TEST_2,
	MPL_CONTENT_SBM_TEST_3,
	MPL_CONTENT_SBM_TEST_4,
	MPL_CONTENT_SBM_TEST_5,
	MPL_CONTENT_SBM_TEST_6,
	MPL_CONTENT_SBM_TEST_7,
	NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_MplContent_SBM(void)
{
	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CONTENT_SBM_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
																  ATM_TEST_RUN_LEVEL_PREPARE,
																  ATM_TEST_RUN_LEVEL_ACTIVE, 
																  ATM_TEST_RUN_LEVEL_PVR);
	/*set post ATM components (in this case: stubbed SBM) to required runlevel*/
	ATM_TEST_OtherCompsSuite(MPL_CONTENT_SBM_TEST_97,1,4);
	
	CU_register_suites(SuitesArray); 
	
	ATM_TEST_OtherCompsSuite(MPL_CONTENT_SBM_TEST_98,1,5);
	
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CONTENT_SBM_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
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
static void SetDisabled(void)
{        
	ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
	ATM_TEST_Time_Delay(1, 0);    
}

/*---------------------------------------------------------------------------*/
static void SetEnabled(void)
{
	SYSTEM_STATUS status;
    
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_Time_Delay(1, 0);
    
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_CheckDBIntegrityTrue(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CheckDBIntegrityTrue)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	bool is_valid;

    ATM_TEST_LOG_MIL_0("Enter");
    
	status = ATMLIB_MPL_CAT_CheckDbIntegrity(&is_valid);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	CU_ASSERT(is_valid == true);
}


/*---------------------------------------------------------------------------*/
static void Test_RestoreDb(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_RestoreDb)
	int  rtn;           

    ATM_TEST_LOG_MIL_0("Enter");
    
    rtn = rename ("/campaign.save","/campaign.db");
	ATM_TEST_LOG_REPORT_1("override campaign.save returned %d", rtn);
}


/*---------------------------------------------------------------------------*/
static void Test_CorruptDb(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CorruptDb)
	int  rtn;    

    ATM_TEST_LOG_MIL_0("Enter");
    
    rtn = rename ("/campaign.db","/campaign.save");
	ATM_TEST_LOG_REPORT_1("override campaign.save returned %d", rtn);
      
    rtn = rename ("/NDS/campaign_corrupted.db","/campaign.db");
	ATM_TEST_LOG_REPORT_1("override campaign.db returned %d", rtn);    
}

/*---------------------------------------------------------------------------*/
static void Test_EnableAssetAcquisition(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_EnableAssetAcquisition)
	SYSTEM_STATUS status;
    
	ATM_TEST_LOG_REPORT_0("ATMLIB_MPL_CONTENT_EnableAssetAcquisition is called");

	status = ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(&maxAssetsAllowed);

	AssetAcquisitionEnabled = false;
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
													   AssetAcquisitionNotifyListener);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	ATM_TEST_Time_Delay(0, 100);
	ATM_TEST_CU_CHECK_P(AssetAcquisitionEnabled, true);
}

/*---------------------------------------------------------------------------*/
static void Test_InitMPLContent(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InitMPLContent)
	SYSTEM_STATUS status;
	
	ATM_TEST_LOG_REPORT_0("ATMLIB_MPL_CONTENT_Init is called");
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_TermMPLContent(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_TermMPLContent)
	SYSTEM_STATUS status;
   
	ATM_TEST_LOG_REPORT_0("ATMLIB_MPL_CONTENT_Term is called");
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);


	SBM_STUB_register_ResetStub();
}

/*---------------------------------------------------------------------------*/
static void Test_StartSessionAssetRequest(void)
{
	SYSTEM_STATUS status;
	
	AssetStatus = E_SBM_ASSET_STATUS_DOWNLOADED; 
		
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionRequestSession, ASSET_ACQUISITION_TYPE_REQUEST);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_StartSessionAssetCancel(void)
{
	SYSTEM_STATUS status;
	
	AssetStatus = E_SBM_ASSET_STATUS_CANCELLED; 
		
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionCancelSession, ASSET_ACQUISITION_TYPE_CANCEL);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_EndSessionAssetRequest(void)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionRequestSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	AssetStatus = E_SBM_ASSET_STATUS_UNDEF;
}
/*---------------------------------------------------------------------------*/
static void Test_EndSessionAssetCancel(void)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionCancelSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	AssetStatus = E_SBM_ASSET_STATUS_UNDEF;
}
/*---------------------------------------------------------------------------*/
static void Test_CancelSessionAssetRequest(void)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionRequestSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	AssetStatus = E_SBM_ASSET_STATUS_UNDEF;
}
/*---------------------------------------------------------------------------*/
static void Test_CancelSessionAssetCancel(void)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionCancelSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	AssetStatus = E_SBM_ASSET_STATUS_UNDEF;
}
/*---------------------------------------------------------------------------*/
static void Test_AssetAcquisition(void)
{
	SYSTEM_STATUS status;
	int i;
	for (i=1; i<=10; i++)
	{
		status = ATMLIB_MPL_CONTENT_AssetRequest(AssetAcquisitionRequestSession, i);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}	
}
/*---------------------------------------------------------------------------*/
static void Test_AssetAcquisitionRequestExceedMax(void)
{
	SYSTEM_STATUS status;
	int i;
	for (i=1; i<=maxAssetsAllowed; i++)
	{
		status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionRequestSession, i);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
	
	/*exceed max asset requests*/
	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionRequestSession, i);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);
	
}
/*---------------------------------------------------------------------------*/
static void Test_AssetCancellation(void)
{
	SYSTEM_STATUS status;
	int i;
	for (i=1; i<=10; i++)
	{
		status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionCancelSession, i);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
}
/*---------------------------------------------------------------------------*/
static void Test_AssetCancellationExceedMax(void)
{
	SYSTEM_STATUS status;
	int i;
	for (i=1; i<=maxAssetsAllowed; i++)
	{
		status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionCancelSession, i);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
	
	/*exceed max asset requests*/
	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionCancelSession, i);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);
}
/*---------------------------------------------------------------------------*/
static void Test_CallPriorInit(void)
{

	SYSTEM_STATUS status;
	ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle;
	uint32_t max_assets;
	bool is_full;
	
	session_handle = 1;
	status = ATMLIB_MPL_CONTENT_CancelSession(session_handle);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	
	status = ATMLIB_MPL_CONTENT_StartSession(&session_handle, ASSET_ACQUISITION_TYPE_REQUEST);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);

	status = ATMLIB_MPL_CONTENT_AssetRequest(session_handle, 123U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);

	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(session_handle, 123U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);

	status = ATMLIB_MPL_CONTENT_IsSessionFull(session_handle, &max_assets, &is_full);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	
	/*these should be at the end because they change the stateAssetAcquisition state*/
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);

	status =  ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	//Yonit: fails because it is not enabled!
	/*don't want it to fail on invalid session_handle*/
	//session_handle = 1U;
	//status = ATMLIB_MPL_CONTENT_EndSession(session_handle);
	//CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
}
/*---------------------------------------------------------------------------*/
static void Test_ApiInvalidParams(void)
{
	SYSTEM_STATUS status;
	ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle_array[MAX_ASSET_ACQUISITION_TYPES+1U];
	int i;
	uint32_t max_assets;
	bool is_full;
	
	/*pool handle is null*/
	status = ATMLIB_MPL_CONTENT_Init(NULL);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*init twice*/
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*pvr state with cb func = NULL*/
	status = ATMLIB_MPL_CONTENT_PvrState(NULL);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*pvr state twice*/
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);

	/*cb funcs = NULL*/
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(NULL,AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc, NULL);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*call twice*/
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
													   
	/*null handle*/
	status = ATMLIB_MPL_CONTENT_StartSession(NULL, ASSET_ACQUISITION_TYPE_REQUEST);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	
	/*exceed max num of sessions*/
	for (i=0; i<MAX_ASSET_ACQUISITION_TYPES; i++)
	{
		status = ATMLIB_MPL_CONTENT_StartSession(&session_handle_array[i], ASSET_ACQUISITION_TYPE_REQUEST);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
	
	status = ATMLIB_MPL_CONTENT_StartSession(&session_handle_array[MAX_ASSET_ACQUISITION_TYPES-1], ASSET_ACQUISITION_TYPE_REQUEST);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);
	
	/*free sessions*/
	for (i=0; i<MAX_ASSET_ACQUISITION_TYPES; i++)
	{
		status = ATMLIB_MPL_CONTENT_EndSession(session_handle_array[i]);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
	
	/*free non existing session - returns ok but does nothing (for gcov)*/
	status = ATMLIB_MPL_CONTENT_EndSession(MAX_ASSET_ACQUISITION_TYPES);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*cancel non existing session - returns ok but does nothing (for gcov)*/
	ATMLIB_MPL_CONTENT_CancelSession(MAX_ASSET_ACQUISITION_TYPES);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*request & cancel asset without starting session*/
	status = ATMLIB_MPL_CONTENT_AssetRequest(0U, 123U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(0U,123U); 
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	
	/*request & cancel assets + isSessionFullasset for non existing session handle*/
	status = ATMLIB_MPL_CONTENT_AssetRequest(MAX_ASSET_ACQUISITION_TYPES, 123U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(MAX_ASSET_ACQUISITION_TYPES,123U); 
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	
	status =  ATMLIB_MPL_CONTENT_IsSessionFull(0U, &max_assets, &is_full);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	
	/*term at the end!!!*/
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_InitSBMErrors(void)
{
	SYSTEM_STATUS status;
	
	SBM_STUB_register_SBM_USERBOOKING_Init(SBM_USERBOOKING_Init_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*term after init to free allocated memory, ignore status*/
	ATMLIB_MPL_CONTENT_Term();
	
	SBM_STUB_register_SBM_USERBOOKING_Init(SBM_USERBOOKING_Init_Stub_OK);
	SBM_STUB_register_SBM_JOB_Init(SBM_JOB_Init_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	/*term after init to free allocated memory, ignore status*/
	ATMLIB_MPL_CONTENT_Term();
	
	/*ok*/
	SBM_STUB_register_SBM_JOB_Init(SBM_JOB_Init_Stub_OK);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
}
/*---------------------------------------------------------------------------*/
static void Test_PvrStateSBMErrors(void)
{
	SYSTEM_STATUS status;
	
	SBM_STUB_register_SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CreateClient_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
		
	SBM_STUB_register_SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CreateClient_Stub_OK);
	SBM_STUB_register_SBM_USERBOOKING_RegisterReadyStateListener(SBM_USERBOOKING_RegisterReadyStateListener_Stub_Error);
		
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
		
	SBM_STUB_register_SBM_USERBOOKING_RegisterReadyStateListener(SBM_USERBOOKING_RegisterReadyStateListener_Stub_OK);
	SBM_STUB_register_SBM_USERBOOKING_GetCurrentReadyState(SBM_USERBOOKING_GetCurrentReadyState_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_Term();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_Init(ATMLIB_GetMemPool());
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	SBM_STUB_register_SBM_USERBOOKING_GetCurrentReadyState(SBM_USERBOOKING_GetCurrentReadyState_Stub_OK);
	
	status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);

}
/*---------------------------------------------------------------------------*/
static void Test_EnableAssetAcquisitionSBMErrors(void)
{
	SYSTEM_STATUS status;
	int i;
	/**1**/
	SBM_STUB_register_SBM_JOB_CreateClient(SBM_JOB_CreateClient_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/**2**/
	SBM_STUB_register_SBM_JOB_CreateClient(SBM_JOB_CreateClient_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_CreateParams(SBM_JOB_AssetAcquisition_CreateParams_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/**3**/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_CreateParams(SBM_JOB_AssetAcquisition_CreateParams_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetIntegerParam(SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_Error);
	
	/*call 7 times because there are 7 calls to SetIntegerParam*/
	for(i=0; i<7; i++)
	{
		status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
		
		status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
		CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	}
	
	/*4*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetIntegerParam(SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetBooleanParam(SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
		
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*5*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetBooleanParam(SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetStringParam(SBM_JOB_AssetAcquisition_SetStringParam_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
		
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*6*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_SetStringParam(SBM_JOB_AssetAcquisition_SetStringParam_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_InitSession(SBM_JOB_AssetAcquisition_InitSession_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
		
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*7*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_InitSession(SBM_JOB_AssetAcquisition_InitSession_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_DestroyParams(SBM_JOB_AssetAcquisition_DestroyParams_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
		
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	SBM_STUB_register_SBM_JOB_AssetAcquisition_DestroyParams(SBM_JOB_AssetAcquisition_DestroyParams_Stub_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_DisableAssetAcquisitionSBMErrors(void)
{
	SYSTEM_STATUS status;
	
	/*enable in order to term*/
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*1*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_TermSession(SBM_JOB_AssetAcquisition_TermSession_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);

	/*2*/
	SBM_STUB_register_SBM_JOB_AssetAcquisition_TermSession(SBM_JOB_AssetAcquisition_TermSession_Stub_OK);
	SBM_STUB_register_SBM_JOB_DestroyClient(SBM_JOB_DestroyClient_Stub_Error);
	
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	SBM_STUB_register_SBM_JOB_DestroyClient(SBM_JOB_DestroyClient_Stub_OK);
}
/*---------------------------------------------------------------------------*/
static void Test_StartEndSessionSBMErrors(void)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,							 	
													   AssetAcquisitionNotifyListener);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*start*/
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionRequestSession, ASSET_ACQUISITION_TYPE_REQUEST);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionCancelSession, ASSET_ACQUISITION_TYPE_CANCEL);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*request & cancel*/
	status = ATMLIB_MPL_CONTENT_AssetRequest(AssetAcquisitionRequestSession, 1U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_AssetRequest(AssetAcquisitionRequestSession, 2U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionCancelSession, 2U);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
		
	SBM_STUB_register_SBM_JOB_AssetAcquisition_Request(SBM_JOB_AssetAcquisition_Request_Stub_Error);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_Cancel(SBM_JOB_AssetAcquisition_Cancel_Stub_Error);
	
	/*end*/
	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionRequestSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionCancelSession);
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
	CU_ASSERT(status == ATMLIB_MPL_CONTENT_STATUS_OK);
	
	SBM_STUB_register_SBM_JOB_AssetAcquisition_Request(SBM_JOB_AssetAcquisition_Request_Stub_OK);
	SBM_STUB_register_SBM_JOB_AssetAcquisition_Cancel(SBM_JOB_AssetAcquisition_Cancel_Stub_OK);
}

/*---------------------------------------------------------------------------*/
			/*callback functions*/
/*---------------------------------------------------------------------------*/
static void ReadyNotifyFunc(void)
{	
	ATM_TEST_DEBUG_DEFINE_FUNC(ReadyNotifyFunc)
	ATM_TEST_LOG_REPORT_0("Content is in ready state");
	IsContentReady = true;
}

/*---------------------------------------------------------------------------*/
static void AssetAcquisitionEnabledNotifyFunc(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(AssetAcquisitionEnabledNotifyFunc)
	
	ATM_TEST_LOG_REPORT_0("AssetAcquisitionEnabledNotifyFunc is enabled");
	AssetAcquisitionEnabled = true;
}

/*---------------------------------------------------------------------------*/
static void AssetAcquisitionNotifyListener(uint32_t instance_id,
								           ATMLIB_CONTENT_ASSET_ACQUISITION_STATE asset_notify_stat)
{
	switch (asset_notify_stat)
	{
	case E_CONTENT_ASSET_ACQUISITION_STATE_AVAILABLE:
		CU_ASSERT(AssetStatus == E_SBM_ASSET_STATUS_DOWNLOADED);
		break;
	
	case E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL:
		CU_ASSERT(AssetStatus = E_SBM_ASSET_STATUS_CANCELLED);		
		break;
	default:
		break;
	}	
}
/*---------------------------------------------------------------------------*/
static void MplContentReadyNotifyFunc(void)
{
	/*do nothing*/
}
