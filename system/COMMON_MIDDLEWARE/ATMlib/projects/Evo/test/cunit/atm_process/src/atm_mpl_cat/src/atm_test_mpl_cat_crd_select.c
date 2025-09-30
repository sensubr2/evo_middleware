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
#include "atm_test_common.h"
#include "atm_test_mpl_cat_common.h"
#include "atmlib_mpl_cat.h"
//#include "atm_mpl_properties.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CAT_ADS_SELECT_TEST_1	"[2.5.1] Select from crd one campaign"						
#define MPL_CAT_ADS_SELECT_TEST_2	"[2.5.2] Select from crd by campaign order"					
#define MPL_CAT_ADS_SELECT_TEST_3	"[2.5.3] Select from crd all"							
#define MPL_CAT_ADS_SELECT_TEST_4	"[2.5.4] Delete all from ads"							

#define MPL_CAT_ADS_SELECT_LP_TEST_1	"[2.5.LP.1] Lowpower: Select from crd one campaign"
#define MPL_CAT_ADS_SELECT_LP_TEST_2	"[2.5.LP.2] Lowpower: Select from crd by campaign order"
#define MPL_CAT_ADS_SELECT_LP_TEST_3	"[2.5.LP.3] Lowpower: Select from crd all"
#define MPL_CAT_ADS_SELECT_LP_TEST_4	"[2.5.LP.4] Lowpower: Delete all from ads"


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewCrd = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsTime = ATMLIB_MPL_CAT_HANDLE_INVALID;

static ATMLIB_MPL_CAT_SELECT_RESULTS	    SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_VALUE_LIST		ValueList = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

static int	NumExpectedResults = -1;

/* Expected results */
static uint32_t ExpectedCampaignId = 0;
static uint32_t ExpectedExpirationDate = 0;
static uint32_t ExpectedDeletionTime = 0;
static uint32_t ExpectedDailyCap = 0;
static uint32_t ExpectedHouseHoldCap = 0;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_CreateCrdView(void);
static void Test_CreateAdsViewByRotationOrder(void);
static void Test_CreateAdsViewByRotationTime(void);

static void Test_CreateCampaignCrdVlist(void);
static void Test_InsertCampaign(void);

static void Test_CreateSelectSpecCrdCampaign(void);
static void Test_CreateSelectSpecAdsCampaign(void);
static void Test_CreateSelectSpecAdsCampaignAndObsolete(void);
static void Test_SelectOneNoResults(void);

static void Test_CreateSelectSpecAll(void);

static void Test_SelectOneCampaign(void);
static void Test_CreateUpdateSpecCrdCampaign(void);

static void Test_SelectAdsByOrder(void);
static void Test_SelectAdsByTime(void);
static void Test_SelectAll(void);
static void Test_SelectAllNoResults(void);

static void Test_DeleteCampaigns(void);

static void Test_FreeSelectSpec(void);
static void Test_FreeVlist(void);
static void Test_FreeViews(void);
static void Test_FreeSelectResults(void);

static void Test_GetAllResult(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_SelectOneCampaign[] = {
	{ "[1] Create Crd View",				Test_CreateCrdView },
	{ "[2] Create vlist",					Test_CreateCampaignCrdVlist },
	{ "[3] Insert new recovery campaign",	Test_InsertCampaign },
	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpecCrdCampaign },
	{ "[6] Select one recovery campaign",	Test_SelectOneCampaign },
	{ "[7] Update one recovery campaign",	Test_CreateUpdateSpecCrdCampaign },
    { "[8] Free the vlist",                 Test_FreeVlist },
    { "[8] Select one recovery campaign",   Test_SelectOneCampaign },
	{ "[10] Free Select Spec",				Test_FreeSelectSpec },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteOne[] = {
	{ "[1] Create Select Spec",					 Test_CreateSelectSpecCrdCampaign },
	{ "[2] Delete all Campaign",				 Test_DeleteCampaigns },
	{ "[3] Select all Campaigns - none Results", Test_SelectOneNoResults },
	{ "[4] Free Select Spec",					 Test_FreeSelectSpec },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteAll[] = {
	{ "[1] Create Select Spec",					 Test_CreateSelectSpecAll },
	{ "[2] Delete all recovery campaigns",		 Test_DeleteCampaigns },
	{ "[3] Select all Campaigns - none Results", Test_SelectAllNoResults },
	{ "[4] Free Select Spec",					 Test_FreeSelectSpec },
	{ "[5] Free the Views",						 Test_FreeViews },
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_ADS_SELECT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneCampaign},
  { MPL_CAT_ADS_SELECT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteOne},
  { MPL_CAT_ADS_SELECT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_ADS_SELECT_TEST_1,
 MPL_CAT_ADS_SELECT_TEST_2,
 MPL_CAT_ADS_SELECT_TEST_3,
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_ADS_SELECT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneCampaign},
  { MPL_CAT_ADS_SELECT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteOne},
  { MPL_CAT_ADS_SELECT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_ADS_SELECT_LP_TEST_1,
 MPL_CAT_ADS_SELECT_LP_TEST_2,
 MPL_CAT_ADS_SELECT_LP_TEST_3,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_CrdSelect(void)
{
	CU_register_suites(SuitesArray);
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_CrdSelect_Lowpower(void)
{
	CU_register_suites(SuitesArrayLowpower);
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
static int Init_PrintLPTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintLPTestName)
	static int i=0;

	if (TestsNamesLowpower[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNamesLowpower[i]);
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
static void Test_CreateCrdView(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCrdView)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");

	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);								
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CRD);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewCrd);								
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);										
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateCampaignCrdVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCampaignCrdVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 10);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, 100);					
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, 0);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP, 50);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP, 0);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
}

/*---------------------------------------------------------------------------*/
static void Test_InsertCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCampaign)
	SYSTEM_STATUS status;
	int			  i;

	ATM_TEST_LOG_REPORT_0("start");

	for (i=1; i <= 10; i++)
	{
		status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 100+i);		
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, 0x11223344 - i*10);                    
        ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, 0x44332211 + i*10);                
        ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP, i);       
        ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP, 10 + i);    
        ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
		status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
										   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, 
										   ValueList);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	}

    /* Later on we will select campaign 103 to check the results */
    ExpectedCampaignId = 103;
    ExpectedExpirationDate = 0x11223326;
    ExpectedDeletionTime = 0x4433222F;
    ExpectedDailyCap = 3;
    ExpectedHouseHoldCap = 13;
    
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecCrdCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecCrdCampaign)
	SYSTEM_STATUS status;

    ExpectedCampaignId = 103;

	ATM_TEST_LOG_REPORT_1("start, search for campaign id %d", ExpectedCampaignId);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ExpectedCampaignId);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	ATM_TEST_LOG_REPORT_0("end");
}

/*---------------------------------------------------------------------------*/
static void Test_CreateUpdateSpecCrdCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecCrdCampaign)
	SYSTEM_STATUS status;
	uint32_t    						campaign_id;
    

	ATM_TEST_LOG_REPORT_1("start, update for campaign id %d", 103);
    ExpectedCampaignId = 103;
    ExpectedExpirationDate = 0x44332211;
    ExpectedDeletionTime = 0x33221100;
    ExpectedDailyCap = 10;
    ExpectedHouseHoldCap = 15;
    
    
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ExpectedCampaignId);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, ExpectedCampaignId);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE,ExpectedExpirationDate);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME,ExpectedDeletionTime);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP,ExpectedDailyCap);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP,ExpectedHouseHoldCap);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, SelectSpec, ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
       

	ATM_TEST_LOG_REPORT_0("end");
}


/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecAdsCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecAdsCampaign)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_1("start, search for campaign id %d", 103);
	NumExpectedResults = 5;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 103);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	ATM_TEST_LOG_REPORT_0("end");
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecAdsCampaignAndObsolete(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecAdsCampaignAndObsolete)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_1("start, search for campaign id %d", 103);
	NumExpectedResults = 3;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 103);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, true);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	ATM_TEST_LOG_REPORT_0("end");
}


/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	NumExpectedResults = -1;
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_FreeVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	ValueList = ATMLIB_MPL_CAT_HANDLE_INVALID;
}

/*---------------------------------------------------------------------------*/
static void Test_FreeSelectSpec(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeSelectSpec)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_FreeSelectSpec(SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;
}

/*---------------------------------------------------------------------------*/
static void Test_FreeViews(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeViews)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	if (ViewCrd != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewCrd);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewCrd = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
	if (ViewAdsOrder != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewAdsOrder);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
	if (ViewAdsTime != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewAdsTime);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewAdsTime = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
}

/*---------------------------------------------------------------------------*/
static void Test_FreeSelectResults(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeSelectResults)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
}

/*---------------------------------------------------------------------------*/
static void Test_SelectOneCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectOneCampaign)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list;
	uint32_t						campaign_id;
	uint32_t						expiration_date,deletion_time;
    uint16_t                        daily_cap,household_cap;
	SYSTEM_STATUS					status;

	ATM_TEST_LOG_REPORT_0("start");    

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCrd, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, &campaign_id);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	ATM_MPL_TEST_ASSERT(campaign_id == ExpectedCampaignId);
		
	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, &expiration_date);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	ATM_MPL_TEST_ASSERT(expiration_date == ExpectedExpirationDate);

	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, &deletion_time);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	ATM_MPL_TEST_ASSERT(deletion_time == ExpectedDeletionTime);

	status = ATMLIB_MPL_CAT_SResultsGetShort(SelectResults, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP, &daily_cap);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	ATM_MPL_TEST_ASSERT(daily_cap == ExpectedDailyCap);

	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP, &household_cap);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
	ATM_MPL_TEST_ASSERT(household_cap == ExpectedHouseHoldCap);

	ATM_TEST_LOG_REPORT_5("campaign_id=%d, expiration_date=%d, deletion_time=%d, daily_cap=%d, household_cap=%d", campaign_id, expiration_date,deletion_time,daily_cap,household_cap);

	status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	ATM_TEST_LOG_REPORT_0("end");
}


/*---------------------------------------------------------------------------*/
static void Test_SelectAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCrd, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
static void Test_SelectOneNoResults(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectOneNoResults)
    SYSTEM_STATUS status;
    
    ATM_TEST_LOG_REPORT_0("start");
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCrd, SelectSpec, &SelectResults);
    ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
        
    status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
    ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATM_TEST_LOG_REPORT_0("end");
}



/*---------------------------------------------------------------------------*/
static void Test_SelectAllNoResults(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAllNoResults)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCrd, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	
	status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATM_TEST_LOG_REPORT_0("end");
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteCampaigns(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteCampaigns)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, 
								   SelectSpec);
	ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
}

/*---------------------------------------------------------------------------*/
static void Test_GetAllResult(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_GetAllResult)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	uint32_t		entry_id;
	uint32_t		campaign_id;
	uint32_t		ad_id;
	uint32_t		start_date;
	uint8_t			ad_order;
	bool			is_obsolete;
	int				i = 0;

	ATM_TEST_LOG_REPORT_0("start");
	while(status == ATMLIB_MPL_CAT_STATUS_OK)
	{
		i++;
		/*currently - getting this property is not supported*/
		/*status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_ENTRY_ID, &entry_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);*/

		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, &campaign_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, &ad_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetChar(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, &ad_order);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, &start_date);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetBool(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, &is_obsolete);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		ATM_TEST_LOG_REPORT_6("[%d] campaign_id = %d, ad_id = %d, ad_order = %d, start_date = %d, is_obsolete = %d", 
								entry_id, campaign_id, ad_id, ad_order, start_date, is_obsolete);

		status = ATMLIB_MPL_CAT_SResultsNextRow(SelectResults);
		ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK)||(status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	if (NumExpectedResults != -1)
	{
		ATM_MPL_TEST_ASSERT(NumExpectedResults == i);
	}
	ATM_TEST_LOG_REPORT_1("end, num items = %d", i);
}


