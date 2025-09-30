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
//#include "xstd.h"
#include "systemalarm.h"
#include "pdm_fs.h"

/* project include files */
#include "Basic.h"

#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_api.h"
#include "dpg_api.h"
#include "dpg_parser.h"
#include "atm_common.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_content.h"
#include "campman.h"
#include "atm_test_input_pcat.h"
#include "pcat_cat.h"
#include "atm_test_input_ca_data.h"
#include "atm_test_input_tpm.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_camp.h"
#include "tbl_instances.h"
#include "atm_test_utils.h"
#include "atmlib_mpl_report.h"
#include "vgc_ntf_stub.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define API_TEST_0			"[14.1.01] Init the atm (set run level to active)"
#define API_TEST_97			"[14.1.97] Init Post ATM components on API tests"
#define API_TEST_98			"[14.1.98] Term Post ATM components on API tests"
#define API_TEST_99			"[14.1.99] Shutdown the atm (set run level to Shutdown)"

#define DPG_TEST_1			"[14.1.1] Init ATM_API"
#define DPG_TEST_2			"[14.1.2] Test ATM_API_EvaluateRulesData with Payload1, full DB (ad in 1st cmp)"
#define DPG_TEST_3			"[14.1.3] Test ATM_API_EvaluateRulesData with Blacklisted Campaigns"
#define DPG_TEST_4			"[14.1.4] Term ATM_API"

#define MAX_AD_ARRAY_SIZE		20		/*CAMPMAN_MAX_ADS_INSTANCE_PER_INUSE_NOTIFY*/

#define DEFAULT_MAX_BLACKLIST_ENTRIES 39

typedef struct AD_CB_CAMPAIGN_INFO_RESULTS_{
      uint32_t campaign_id;
      uint32_t ad_instance_id;
} AD_CB_CAMPAIGN_INFO_RESULTS;


typedef struct AD_CB_RESULTS_{
      uint16_t                      campaign_array_size;
      AD_CB_CAMPAIGN_INFO_RESULTS   campaign_arr[MAX_AD_ARRAY_SIZE];
} AD_CB_RESULTS;

typedef struct BLACKLIST_TABLE_STUB
{	
	uint32_t campaignId[DEFAULT_MAX_BLACKLIST_ENTRIES];
	uint8_t  version;
	uint8_t  numOfCampaigns;
	bool     isBlacklistAll;
}BLACKLIST_TABLE_STUB;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATM_COMMON_HANDLE ContextHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE CursorHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalContextHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalCursorHandle = ATM_COMMON_HANDLE_INVALID;


static unsigned char Payload1[] =
{/*campaign rules*/
	0x02,					/*data format*/
	0xF0, 0x22,				/* data length */
	0x00, 					/*version*/ 
	0xFF, 0x00, 0x00, 0x01, /*availId*/
	0x1F, 					/*syntaxVersion (4 bits)+ reserved (4 bits)*/
	0x01, 					/*numSpots*/
	0x00, 0x1E, 			/*durationSeconds*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/*numSubstitutionOptions*/
	0x01, 					/*numAdsInSpot*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x11, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/*reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/ 
	0xF0, 0x00,				/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/ 
 /*encoding profile*/
	0x01,					/*data format*/ 
	0xF0, 0x06,				/*data length*/
	0x01,					/*descriptor tag*/ 
	0x04,					/*descriptor length*/ 
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

/*********************************/
/* BLACKLIST EMMs				 */
/*********************************/
static unsigned char BlacklistEMM0[] =
{/* NULL Blacklist EMM*/
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x03,					/*data length*/
	0x00, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x00, 					/*Number of Campaigns = 0*/
};

static unsigned char BlacklistEMM1[] =
{/* Blacklist EMM : CMP10000 */
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x07,					/*data length*/
	0x01, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x01, 					/*Number of Campaigns = 1*/
	0x10, 0x27, 0x00, 0x00,	/*CampaignID 10000*/
};


static unsigned char BlacklistEMM2[] =
{/* NULL Blacklist EMM*/
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x03,					/*data length*/
	0x02, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x00, 					/*Number of Campaigns = 0*/
};

static unsigned char BlacklistEMM3[] =
{/* Blacklist All Campaigns! */
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x07,					/*data length*/
	0x01, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x03, 					/*Number of Campaigns = 3*/
	0x10, 0x27, 0x00, 0x00,	/*CampaignID 10000*/
	0x00, 0x00, 0x00, 0x00,	/*CampaignID 0 = Blacklist All Campaigns*/
	0x11, 0x27, 0x00, 0x00,	/*CampaignID 10001*/
};


static AD_CB_RESULTS AdCBResults;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);

static void CallAtmApiInit(void);
static void CallAtmApiTerm(void);
static void CallCreateGlobalContext(void);
static void CallCreateLocalContext(void);
static void CallCreateGlobalEvaluationCursor(void);
static void CallCreateLocalEvaluationCursor(void);
static void CallDestroyGlobalEvaluationCursor(void);
static void CallDestroyGlobalContext(void);
static void CallDestroyLocalEvaluationCursor(void);
static void CallDestroyLocalContext(void);

static void DisableBlacklist(void);
static void EnableBlacklist(void);


static void SendManifest1(void);
static void AddEntryInPCAT(void);
static void AddEntriesInPCAT(int number_of_entries);
static void Add500EntryInPCAT(void);

static void CleanCampaignDB(void);
static void RemoveEntriesFromPCAT(void);

static void CallDPGEvalRulesDataPayload1FullDB(void);

static void SetExpectedCBValues1(void);

static void EvalRulesDataCallback(ATM_COMMON_HANDLE playlist_handle,
								  ATM_COMMON_AD_ENTRY_DATA * ad_array,
								  uint16_t array_size,
								  ATM_COMMON_REQUEST_STATE request_state);

static void ReportEventsTest(ATM_COMMON_VIEWING_EVENT_TYPE event_type,	/* Start/Stop/"Speed Change" */
							 ATM_COMMON_ASSET_TYPE	asset_type, /* Main/SA */
							 ATM_COMMON_REPORT_SESSION_TYPE	session_type /* Live/Playback */);

static void ReportSessionEventsTest(ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType, /* Start/Stop Session */
									ATM_COMMON_REPORT_SESSION_TYPE			sessionType,	  /* Live/Playback */
									ATM_COMMON_SESSION_HANDLE				sessionHandle     /* Session Handle passed from ASM */);

/*Util functions*/					  
static void PrintAds(ATM_COMMON_AD_ENTRY_DATA * ad_array, uint16_t array_size);
static void PrintAdData(ATM_COMMON_AD_ENTRY_DATA *ad_data);
static void SetCaData(void);
static void SetupTPMAndCAData(void);

static void ReportEvents(void);

static void SendNullBlacklistEmm0(void);
static void SendBlacklistEmm1(void);
static void SendNullBlacklistEmm2(void);
static void SendBlacklistAllEmm3(void);
static void Send500CampaignManifest(void);
static void TestFillReportBuffer(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_Init[] = {
	{ "[1] Call ATM_API_Init",								CallAtmApiInit},
	{ "[2] Call ATM_API_CreateContext (Global)",			CallCreateGlobalContext},
	{ "[3] Call ATM_API_CreateEvaluationCursor (Global)",	CallCreateGlobalEvaluationCursor},
	{ "[4] Call ATM_API_CreateContext (Local)",				CallCreateLocalContext},
	{ "[5] Call ATM_API_CreateEvaluationCursor (Local)",	CallCreateLocalEvaluationCursor},
	{ "[8] Set CA data - card ready and paired, enabled",	SetCaData},
	{ "[9] Set TPM and CA data to receive manifests",	 	SetupTPMAndCAData},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_TestReportBigManifest[] = {
		{ "[4] Send Manifest - 500 Campaign",		Send500CampaignManifest},
        { "[3] Add entries to PCAT",                Add500EntryInPCAT},                                    
        { "[5] Send Manifest - One Campaign",       SendManifest1},            
		{ "[5] Burst of reports requests",		   	TestFillReportBuffer},
        { "[7] Clean Campaign DB",                  CleanCampaignDB},
        { "[8] Remove all entries from PCAT",       RemoveEntriesFromPCAT},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_FullDB_FirstCmp[] = {
	{ "[1] Add campaigns and instances to DB",			SendManifest1},
	{ "[2] Set expected results of call back",			SetExpectedCBValues1},  /* Expected Result Cmp10000 , blacklist disabled */
	{ "[3] Add entries to PCAT",						AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[5] Report All Event Types  to AMS",				ReportEvents},
	{ "[6] Send Null Blacklist EMM (empty list) Ver0",	SendNullBlacklistEmm0},  /* Send Null Blacklist, has no affect*/
	{ "[7] Clean Campaign DB",							CleanCampaignDB},
	{ "[8] Remove all entries from PCAT",				RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

/*send different EMMs, no affect on selected campaign, because BL is disabled*/
static CU_TestInfo TestsArray_Payload1_CheckBlacklist[] = {
	{ "[1] Add campaigns and instances to DB",							SendManifest1},
	{ "[2] Set expected results of call back cmp10000",					SetExpectedCBValues1},   /* Blacklist Table Empty - expecting CMP10000, no affect. blacklist disabled */
	{ "[3] Add entries to PCAT",										AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[5] Send Blacklist EMM CMP 10000 Ver1 ",							SendBlacklistEmm1},      /* Send Blacklist EMM CMP 10000, no affect. BL disabled */
	{ "[6] Set expected results of call back cmp10001",					SetExpectedCBValues1},   /*Still Expecting CMP 10000 */
	{ "[7] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[8] Send Blacklist EMM CMP 10000 Ver1 Again",					SendBlacklistEmm1},      /* Send Blacklist EMM CMP 10000 Again*/
	{ "[9] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[10] Send Blacklist-All EMM Ver3",								SendBlacklistAllEmm3},  /* Send Blacklist-All EMM! */
	{ "[11] Set expected results of call back cmp10000",				SetExpectedCBValues1},	 /*Still Expecting CMP 10000, no affect. BL disabled */
	{ "[12] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[13] Send Null Blacklist EMM (empty list) Ver2",					SendNullBlacklistEmm2},  /* Send Null Blacklist EMM */
	{ "[14] Set expected results of call back cmp10000",				SetExpectedCBValues1},	 /* Still expecting CMP10000 */
	{ "[15] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[16] Clean Campaign DB",											CleanCampaignDB},
	{ "[17] Remove all entries from PCAT",								RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Term[] = {
	{ "[0] Call ATM_API_DestroyEvaluationCursor (Global)",		CallDestroyGlobalEvaluationCursor},
	{ "[1] Call ATM_API_DestroyContext (Global)",				CallDestroyGlobalContext},
	{ "[2] Call ATM_API_DestroyEvaluationCursor (Local)",		CallDestroyLocalEvaluationCursor},
	{ "[3] Call ATM_API_DestroyContext (Local)",				CallDestroyLocalContext},
	{ "[6] Call ATM_API_Term",									CallAtmApiTerm},/*in case we call ATM_API_EvaluateRulesData*/
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { DPG_TEST_1,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Init},
  { DPG_TEST_2,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_FullDB_FirstCmp},
  { DPG_TEST_3,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_CheckBlacklist},
  { DPG_TEST_4,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Term},
   CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 DPG_TEST_1,
 DPG_TEST_2,
 DPG_TEST_3,
 DPG_TEST_4,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Dpg_Launch1(void)
{

	CU_pSuite pSuite = NULL;
	pSuite = CU_add_suite("Set blacklist disable", ATM_TEST_NULL, ATM_TEST_NULL);
	CU_add_test(pSuite, "Disable blacklist in cfg", DisableBlacklist);

	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(API_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
													  ATM_TEST_RUN_LEVEL_PREPARE,
													  ATM_TEST_RUN_LEVEL_ACTIVE,
													  ATM_TEST_RUN_LEVEL_PVR);

	//not sure we need this
	/*set post ATM components (in this case: stubbed SBM) to required runlevel*/
	ATM_TEST_OtherCompsSuite(API_TEST_97,1,4);
	
	CU_register_suites(SuitesArray); 
	
	ATM_TEST_OtherCompsSuite(API_TEST_98,1,5);

	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(API_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);

	/*cleanup*/
	pSuite = NULL;
	pSuite = CU_add_suite("Set blacklist disable", ATM_TEST_NULL, ATM_TEST_NULL);
	CU_add_test(pSuite, "Enable blacklist in cfg", EnableBlacklist);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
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
static void CallAtmApiInit(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = ATM_API_Init();
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_Init();
}

/*---------------------------------------------------------------------------*/
static void CallAtmApiTerm(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = ATM_API_Term();
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_Term();
	ATM_TEST_Time_Delay(5, 0);
}

/*---------------------------------------------------------------------------*/
static void CallCreateGlobalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateGlobalContext)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
	status = ATM_API_CreateContext(&ContextHandle, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalContext)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
	status = ATM_API_CreateContext(&LocalContextHandle, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateGlobalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateGlobalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&CursorHandle, ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&LocalCursorHandle, LocalContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/

static void CallDestroyGlobalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyGlobalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(CursorHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyLocalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(LocalCursorHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyGlobalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyGlobalContext)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyLocalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalContext)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(LocalContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void DisableBlacklist(void)
{
	ATM_TEST_UTILS_SetConfigLaunch2(false);
}
/*---------------------------------------------------------------------------*/
static void EnableBlacklist(void)
{
	ATM_TEST_UTILS_SetConfigLaunch2(true);
}
/*---------------------------------------------------------------------------*/
static void SetCaData(void)
{
	ATM_TEST_INPUT_CA_DATA_SetCardReady(true);
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetupTPMAndCAData(void)
{
	ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_1);
	ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
	ATM_TEST_Time_Delay(5, 0);
}

/*---------------------------------------------------------------------------*/
static void Send500CampaignManifest(void)
{
    ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_13,false);
    ATM_TEST_Time_Delay(90, 0);   
}
/*---------------------------------------------------------------------------*/
static void SendManifest1(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifest1)
	ATM_TEST_LOG_REPORT_0("start");
	/*campaign #1, #2 and #3 each have three ads which have 1 instance each with a matching encoding profile (ad_instance #3),
	 * only instance #3 in cmp #1 will be chosen */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_8,false);
}
/*---------------------------------------------------------------------------*/
static void SetExpectedCBValues1(void)
{
	AdCBResults.campaign_array_size = 1;
	AdCBResults.campaign_arr[0].campaign_id = 10000;
	AdCBResults.campaign_arr[0].ad_instance_id = 600;
}

/*---------------------------------------------------------------------------*/
static void AddEntryInPCAT(void)
{
	PCAT_ENTRY pcat_entry;

	pcat_entry.ad_instance_id = 600;
	pcat_entry.duration = 30000; 						  
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* check wrap arround of PTSs in this test*/ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
	pcat_entry.keep_status = true;		
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
	
	pcat_entry.ad_instance_id = 601;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

	pcat_entry.ad_instance_id = 602;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);	
}

/*---------------------------------------------------------------------------*/
static void Add500EntryInPCAT(void)
{
    AddEntriesInPCAT(500);
}

/*---------------------------------------------------------------------------*/
static void AddEntriesInPCAT(int number_of_entries)
{
	PCAT_ENTRY pcat_entry;
    int i;

    for (i=0;i<number_of_entries;i++)
    {
    	pcat_entry.ad_instance_id = 101+i;
    	pcat_entry.duration = 30000+1; 						  
    	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F); 				          
    	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
    	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
    	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
    	pcat_entry.keep_status = true;		
    	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);    	
    }
}


/*---------------------------------------------------------------------------*/
static void CleanCampaignDB(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	TBL_ADS_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_CAI_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_CAMP_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_INSTANCES_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void RemoveEntriesFromPCAT(void)
{
	ATM_TEST_INPUT_PCAT_DeleteAllEntries();
}
/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1FullDB(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}
/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallback(ATM_COMMON_HANDLE playlist_handle,
											   ATM_COMMON_AD_ENTRY_DATA * ad_array,
											   uint16_t array_size,
										       ATM_COMMON_REQUEST_STATE request_state)
{
	int i_ind = 0;

	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallback)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]", playlist_handle);
	
	if (array_size != AdCBResults.campaign_array_size)
	{
		i_ind++;
	}

	CU_ASSERT(array_size == AdCBResults.campaign_array_size);
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_SUCCESS);


	if(array_size > 0)
	{
		for (i_ind=0; i_ind < array_size; i_ind++)
		{
			if (ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION)
			{
				/* SA Campaign */
				CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
				CU_ASSERT(ad_array[i_ind].ad_instance_id == AdCBResults.campaign_arr[i_ind].ad_instance_id);
				ATM_TEST_LOG_REPORT_3("Substitution campaign_id:[%d], ad_id:[%d], ad_instance_id:[%d]", ad_array[i_ind].campaign_id,
																					   ad_array[i_ind].ad_id,
																					   ad_array[i_ind].ad_instance_id);
			}
			else
			{
				/* Live Campaign */
				CU_ASSERT(ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_LIVE);
				CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
				ATM_TEST_LOG_REPORT_1("Live campaign_id:[%d]", ad_array[i_ind].campaign_id);
			}
		}
		PrintAds(ad_array, array_size);
	}

}

/*---------------------------------------------------------------------------*/			
static void PrintAds(ATM_COMMON_AD_ENTRY_DATA * ad_array, uint16_t array_size)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PrintAds)
	int i;
	
	ATM_TEST_LOG_REPORT_1("array size:[%d]", array_size);
	if (ad_array != NULL)
	{
		for (i=0; i<array_size; i++)
		{
			PrintAdData(&(ad_array[i]));
		}
	}
}

/*---------------------------------------------------------------------------*/
static void PrintAdData(ATM_COMMON_AD_ENTRY_DATA *ad_data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PrintAdData)
	
	ATM_TEST_LOG_REPORT_0("*** Ad Data ***");
	ATM_TEST_LOG_REPORT_1("ad_id:[%d]", ad_data->ad_id);
	ATM_TEST_LOG_REPORT_1("ad_instance_id:[%d]", ad_data->ad_instance_id);
	ATM_TEST_LOG_REPORT_1("duration:[%d]", ad_data->duration);
	ATM_TEST_LOG_REPORT_1("syslocator_handle:[%d]", ad_data->syslocator_handle);
	ATM_TEST_LOG_REPORT_1("ad_type:[%d]", ad_data->ad_type);
	ATM_TEST_LOG_REPORT_2("out_pts:[0x%x, 0x%x]", 
							xint64_t_high(&(ad_data->out_pts)), 
							xint64_t_low(&(ad_data->out_pts)));
	ATM_TEST_LOG_REPORT_2("in_pts:[0x%x, 0x%x]", 
							xint64_t_high(&(ad_data->in_pts)), 
							xint64_t_low(&(ad_data->in_pts)));
}
/*---------------------------------------------------------------------------*/
static void ReportEvents(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportEvents)

	/* Reporting Start Live Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START, ATM_COMMON_REPORT_SESSION_TYPE_LIVE, 0);
	/* Start Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Speed Change Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Exception Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP, ATM_COMMON_REPORT_SESSION_TYPE_LIVE, 0);
	/* Start Playback Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK, 0);
	/* Start Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Speed Change Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Exception Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK, 0);
	/* Start Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Speed Change Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Exception Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Start Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Speed Change Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Exceptions Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Live Campaign - Live */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Live Campaign - Playback */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);


	ATM_TEST_LOG_REPORT_0("Finished testing all types of events reports");						

}

static void TestFillReportBuffer(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestFillReportBuffer)  
    int i;
	/* Relevant for SA events only */
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	
	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = 0;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	

    for (i=0;i<30;i++)
    {        
		ATM_API_ViewingReport( E_ATM_COMMON_VIEWING_EVENT_TYPE_START, 
							&ad_info,
							ATM_COMMON_ASSET_TYPE_SA,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);
    }  

	ATM_TEST_Time_Delay(10, 0);

}
/*---------------------------------------------------------------------------*/

static void ReportSessionEventsTest(ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType, /* Start/Stop Session */
									ATM_COMMON_REPORT_SESSION_TYPE			sessionType,	  /* Live/Playback */
									ATM_COMMON_SESSION_HANDLE				sessionHandle     /* Session Handle passed from ASM */)

{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportSessionEventsTest)

	ATMLIB_MPL_REPORT_SESSION_EVENT_INFO mplReportSessionInfo;
	
	ATM_API_SessionReport( sessionEventType, sessionType, sessionHandle);
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mplReportSessionInfo), &mplReportSessionInfo);

	CU_ASSERT_EQUAL_FATAL(sessionEventType, mplReportSessionInfo.sessionEventType);
	CU_ASSERT_EQUAL_FATAL(sessionType, mplReportSessionInfo.sessionType);

}
/*---------------------------------------------------------------------------*/
static void ReportEventsTest(ATM_COMMON_VIEWING_EVENT_TYPE event_type,	/* Start/Stop/"Speed Change" */
							 ATM_COMMON_ASSET_TYPE	asset_type, /* Main/SA */
							 ATM_COMMON_REPORT_SESSION_TYPE	session_type /* Live/Playback */)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportEventsTest)

	/* Relevant for SA events only */
	ATM_COMMON_AD_INFO 			ad_info;

	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	
	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = 0;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	

	
	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							event_type,
							session_type,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event/Asset/Session */
	if (event_type == E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION)
	/* Exception is reported as Stop to UAM */
	{
		CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, mpl_report_ad_info.viewingEventType);
	}
	else if (event_type == E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN)
	{
		CU_ASSERT_EQUAL_FATAL(event_type, mpl_report_ad_info.viewingEventType);
		CU_ASSERT_EQUAL_FATAL(ad_info.campaign_id, mpl_report_ad_info.nCampaignID);
	}
	else
	{
		CU_ASSERT_EQUAL_FATAL(event_type, mpl_report_ad_info.viewingEventType);
		CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
		CU_ASSERT_EQUAL_FATAL(session_type, mpl_report_ad_info.reportSessionType);
	}


}
/*---------------------------------------------------------------------------*/
static void SendNullBlacklistEmm0(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM0;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM0));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendBlacklistEmm1(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM1;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM1));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendNullBlacklistEmm2(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM2;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM2));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendBlacklistAllEmm3(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM3;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM3));
	return;
}

