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
#include <time.h>

/* Project include files */
#include "atm_common.h"
#include "atm_api.h"
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_utils.h"
#include "atm_performance_utils.h"
#include "systemtime.h"
#include "atm_test_input_pcat.h"
#include "pcat_cat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define PERFORMACE_TEST_0		"[41.0]  Initialize the ATM (set run level to PVR)"
#define PERFORMACE_TEST_97		"[41.97] Init Post ATM components"
#define PERFORMACE_TEST_98		"[41.98] Term Post ATM components"
#define PERFORMACE_TEST_99		"[41.99] Shutdown the ATM (set run level to Shutdown)"

#define PERFORMACE_TEST_1		"[41.1] Init perfromance tests"
#define PERFORMACE_TEST_2		"[41.2] DB filled with 10 campaigns (3 instances)"
#define PERFORMACE_TEST_3		"[41.3] DB filled with 50 campaigns (3 instances)"
#define PERFORMACE_TEST_4		"[41.4] DB filled with 100 campaigns (3 instances)"
#define PERFORMACE_TEST_5		"[41.5] DB filled with 200 campaigns (3 instances)"
#define PERFORMACE_TEST_6		"[41.6] DB filled with 500 campaigns (3 instances)"
#define PERFORMACE_TEST_7		"[41.7] Term perfromance tests"

#define PERFORMANCE_TEST_MAX_RULE_SIZE (2048U)
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATM_COMMON_HANDLE ContextHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE CursorHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE handle;
static ATM_COMMON_AD_ENTRY_DATA ad;

static uint8_t rules[PERFORMANCE_TEST_MAX_RULE_SIZE];
static SYSTEMTIME_TIMEDATE start;
static SYSTEMTIME_TIMEDATE end;
static uint32_t start_milli;
static uint32_t end_milli;
static int current_payload;
static int current_db;

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);
static void SendBasicADT(void);
static void Add10Camps3Instances(void);
static void Add50Camps3Instances(void);
static void Add100Camps3Instances(void);
static void Add200Camps3Instances(void);
static void Add500Camps3Instances(void);
static void Evaluate10Rules(void);
static void Evaluate50Rules(void);
static void Evaluate100Rules(void);
static void Evaluate150Rules(void);
static void PerformanceCallback(ATM_COMMON_HANDLE playlist_handle,
		   ATM_COMMON_AD_ENTRY_DATA * ad_array,
	       uint16_t array_size,
	       ATM_COMMON_REQUEST_STATE request_state);
static void InitATMApi(void);		
static void TermATMApi(void);   
static void AddEntryInPCAT(void);  
static void SetCaData(void);
static void CallCreateContext(void);
static void CallCreateEvaluationCursor(void);
static void CallDestroyEvaluationCursor(void);
static void CallDestroyContext(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Test names for debug printing */
static const char *TestsNames[] = {
		PERFORMACE_TEST_1,
		PERFORMACE_TEST_2,
		PERFORMACE_TEST_3,
		PERFORMACE_TEST_4,
		PERFORMACE_TEST_5,
		PERFORMACE_TEST_6,
		PERFORMACE_TEST_7,
		NULL
};

static CU_TestInfo TestsArray_Init_Performance_Test[] = {
		{"[1] Open results file", OpenResultsFile},
		{"[2] Init ATM API", InitATMApi},
		{"[3] Call ATM_API_CreateContext",					CallCreateContext},
		{"[4] Call ATM_API_CreateEvaluationCursor",			CallCreateEvaluationCursor},	
		{"[5] Set Ca data",	SetCaData},
		{"[6] Set up a profile using a basic ADT (needed to send manifest)", SendBasicADT},
		{"[7] Add PCAT entry", AddEntryInPCAT},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_10_Campaigns[] = {
		{"[1] Add 10 Campaigns (3 instances) to DB", Add10Camps3Instances},
		{"[2] Evaluate 10 Rules", Evaluate10Rules},
		{"[3] Evaluate 50 Rules", Evaluate50Rules},
		{"[4] Evaluate 100 Rules", Evaluate100Rules},
		{"[5] Evaluate 150 Rules", Evaluate150Rules},
		{"[6] Clean Campaign DB", ATM_TEST_UTILS_CleanCampaignDB},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_50_Campaigns[] = {
		{"[1] Add 50 Campaigns (3 instances) to DB", Add50Camps3Instances},
		{"[2] Evaluate 10 Rules", Evaluate10Rules},
		{"[3] Evaluate 50 Rules", Evaluate50Rules},
		{"[4] Evaluate 100 Rules", Evaluate100Rules},
		{"[5] Evaluate 150 Rules", Evaluate150Rules},
		{"[6] Clean Campaign DB", ATM_TEST_UTILS_CleanCampaignDB},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_100_Campaigns[] = {
		{"[1] Add 100 Campaigns (3 instances) to DB", Add100Camps3Instances},
		{"[2] Evaluate 10 Rules", Evaluate10Rules},
		{"[3] Evaluate 50 Rules", Evaluate50Rules},
		{"[4] Evaluate 100 Rules", Evaluate100Rules},
		{"[5] Evaluate 150 Rules", Evaluate150Rules},
		{"[6] Clean Campaign DB", ATM_TEST_UTILS_CleanCampaignDB},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_200_Campaigns[] = {
		{"[1] Add 200 Campaigns (3 instances) to DB", Add200Camps3Instances},
		{"[2] Evaluate 10 Rules", Evaluate10Rules},
		{"[3] Evaluate 50 Rules", Evaluate50Rules},
		{"[4] Evaluate 100 Rules", Evaluate100Rules},
		{"[5] Evaluate 150 Rules", Evaluate150Rules},
		{"[6] Clean Campaign DB", ATM_TEST_UTILS_CleanCampaignDB},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_500_Campaigns[] = {
		{"[1] Add 500 Campaigns (3 instances) to DB", Add500Camps3Instances},
		{"[2] Evaluate 10 Rules", Evaluate10Rules},
		{"[3] Evaluate 50 Rules", Evaluate50Rules},
		{"[4] Evaluate 100 Rules", Evaluate100Rules},
		{"[5] Evaluate 150 Rules", Evaluate150Rules},
		{"[6] Clean Campaign DB", ATM_TEST_UTILS_CleanCampaignDB},
		CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_Term_Performance_Test[] = {
		{"[0] Call ATM_API_DestroyEvaluationCursor",		CallDestroyEvaluationCursor},
		{"[1] Call ATM_API_DestroyContext",				CallDestroyContext},
		{"[2] Term ATM API", TermATMApi},
		{"[3] Close results file", CloseResultsFile},
		CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
		{PERFORMACE_TEST_1, Init_PrintTestName, ATM_TEST_NULL, TestsArray_Init_Performance_Test},
		{PERFORMACE_TEST_2, Init_PrintTestName, ATM_TEST_NULL, TestsArray_10_Campaigns},
		{PERFORMACE_TEST_3, Init_PrintTestName, ATM_TEST_NULL, TestsArray_50_Campaigns},
		{PERFORMACE_TEST_4, Init_PrintTestName, ATM_TEST_NULL, TestsArray_100_Campaigns},
		{PERFORMACE_TEST_5, Init_PrintTestName, ATM_TEST_NULL, TestsArray_200_Campaigns},
		{PERFORMACE_TEST_6, Init_PrintTestName, ATM_TEST_NULL, TestsArray_500_Campaigns},
		{PERFORMACE_TEST_7, Init_PrintTestName, ATM_TEST_NULL, TestsArray_Term_Performance_Test},
		CU_SUITE_INFO_NULL
};

/*****************************************************************************\
  \Function bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Performance(void)
{
	/* initialize the ATM */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(PERFORMACE_TEST_0, 4, //ATM_TEST_RUN_LEVEL_FIRST,
			ATM_TEST_RUN_LEVEL_INIT,
			ATM_TEST_RUN_LEVEL_PREPARE,
			ATM_TEST_RUN_LEVEL_ACTIVE,
			ATM_TEST_RUN_LEVEL_PVR);
			
	/*set post ATM components (in this case: stubbed SBM) to required runlevel*/
	ATM_TEST_OtherCompsSuite(PERFORMACE_TEST_97,1,4);		

	/* run performance tests */
	CU_register_suites(SuitesArray);
	
	ATM_TEST_OtherCompsSuite(PERFORMACE_TEST_98,1,5);

	/* terminate the ATM */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(PERFORMACE_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
}

/*****************************************************************************/
/***********************		Callback functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/**
 * @brief A callback function to measure how long rule evaluation took.
 */
static void PerformanceCallback(ATM_COMMON_HANDLE			playlist_handle,
							    ATM_COMMON_AD_ENTRY_DATA	*ad_array,
							    uint16_t					array_size,
							    ATM_COMMON_REQUEST_STATE	request_state)
/*---------------------------------------------------------------------------*/
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PerformanceCallback)
	uint32_t diff;
	SYSTEMTIME_GetTimeMillis(&end,&end_milli);
	SYSTEMTIME_GetDifference(start,end,&diff);
	diff *= 1000; /*convert to milliseconds */
	if(start_milli >= end_milli)
	{
		diff -= start_milli-end_milli;
	}
	else
	{
		diff += end_milli-start_milli;
	}
	SaveTestResults(current_db,current_payload,diff);
	ATM_TEST_LOG_REPORT_1("PerformanceCallback: evaluation time: %d milliseconds",diff);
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
static void Add10Camps3Instances(void)
{
	FillCampaignDB(DB_SETUP_10_cmp_3_inst);
	current_db = 10;
}

/*---------------------------------------------------------------------------*/
static void Add50Camps3Instances(void)
{
	FillCampaignDB(DB_SETUP_50_cmp_3_inst);
	current_db = 50;
}

/*---------------------------------------------------------------------------*/
static void Add100Camps3Instances(void)
{
	FillCampaignDB(DB_SETUP_100_cmp_3_inst);
	current_db = 100;
}

/*---------------------------------------------------------------------------*/
static void Add200Camps3Instances(void)
{
	FillCampaignDB(DB_SETUP_200_cmp_3_inst);
	current_db = 200;
}
/*---------------------------------------------------------------------------*/
static void Add500Camps3Instances(void)
{
	FillCampaignDB(DB_SETUP_500_cmp_3_inst);
	current_db = 500;
}

/*---------------------------------------------------------------------------*/
static void Evaluate10Rules(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Evaluate10Rules)
	uint32_t rules_size;
	SYSTEM_STATUS status;
	CreateRulesPayload(rules,&rules_size,10);
	current_payload = 10;
	ATM_TEST_LOG_REPORT_1("Evaluate10Rules: size of rules payload: %d",rules_size);
	SYSTEMTIME_GetTimeMillis(&start,&start_milli);
	status = ATM_API_EvaluateRulesData(ContextHandle,CursorHandle,rules,rules_size,&ad,1,PerformanceCallback,&handle,NULL);
	ATM_TEST_Time_Delay(1, 0);
	CU_ASSERT(status =ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Evaluate50Rules(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Evaluate50Rules)
	uint32_t rules_size;
	SYSTEM_STATUS status;
	CreateRulesPayload(rules,&rules_size,50);
	current_payload = 50;
	ATM_TEST_LOG_REPORT_1("Evaluate50Rules: size of rules payload: %d",rules_size);
	SYSTEMTIME_GetTimeMillis(&start,&start_milli);
	status = ATM_API_EvaluateRulesData(ContextHandle,CursorHandle,rules,rules_size,&ad,1,PerformanceCallback,&handle,NULL);
	ATM_TEST_Time_Delay(1, 0);
	CU_ASSERT(status =ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Evaluate100Rules(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Evaluate100Rules)
	uint32_t rules_size;
	SYSTEM_STATUS status;
	CreateRulesPayload(rules,&rules_size,100);
	current_payload = 100;
	ATM_TEST_LOG_REPORT_1("Evaluate100Rules: size of rules payload: %d",rules_size);
	SYSTEMTIME_GetTimeMillis(&start,&start_milli);
	status = ATM_API_EvaluateRulesData(ContextHandle,CursorHandle,rules,rules_size,&ad,1,PerformanceCallback,&handle,NULL);
	ATM_TEST_Time_Delay(1, 0);
	CU_ASSERT(status =ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Evaluate150Rules(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Evaluate150Rules)
	uint32_t rules_size;
	SYSTEM_STATUS status;
	CreateRulesPayload(rules,&rules_size,150);
	current_payload = 150;
	ATM_TEST_LOG_REPORT_1("Evaluate150Rules: size of rules payload: %d",rules_size);
	SYSTEMTIME_GetTimeMillis(&start,&start_milli);
	status = ATM_API_EvaluateRulesData(ContextHandle,CursorHandle,rules,rules_size,&ad,1,PerformanceCallback,&handle,NULL);
	ATM_TEST_Time_Delay(1, 0);
	CU_ASSERT(status =ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void SendBasicADT(void)
{
	ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_1);
	ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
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
static void InitATMApi(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InitATMApi)

	SYSTEM_STATUS status;
	status = ATM_API_Init();
	CU_ASSERT(status =ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_Init();
}
/*---------------------------------------------------------------------------*/
static void TermATMApi(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TermATMApi)

	SYSTEM_STATUS status;
	status = ATM_API_Term();
	CU_ASSERT(status =ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_DeleteAllEntries();
	ATM_TEST_INPUT_PCAT_Term();
	ATM_TEST_Time_Delay(5, 0);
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
}
/*---------------------------------------------------------------------------*/
static void CallCreateContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateContext)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
	status = ATM_API_CreateContext(&ContextHandle, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallCreateEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&CursorHandle, ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(CursorHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyContext)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}
/*---------------------------------------------------------------------------*/

