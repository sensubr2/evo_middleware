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

#define MPL_CAT_ADS_SELECT_TEST_1	"[2.3.1] Select from ads one ad"
#define MPL_CAT_ADS_SELECT_TEST_2	"[2.3.2] Select from ads by ad order"
#define MPL_CAT_ADS_SELECT_TEST_3	"[2.3.3] Select from ads by ad order and obsolete"
#define MPL_CAT_ADS_SELECT_TEST_4	"[2.3.4] Select from ads by ad start date order"
#define MPL_CAT_ADS_SELECT_TEST_5	"[2.3.5] Select from ads all"
#define MPL_CAT_ADS_SELECT_TEST_6	"[2.3.6] Delete all from ads"

#define MPL_CAT_ADS_SELECT_LP_TEST_1	"[2.3.LP.1] Lowpower: Select from ads one ad"
#define MPL_CAT_ADS_SELECT_LP_TEST_2	"[2.3.LP.2] Lowpower: Select from ads by ad order"
#define MPL_CAT_ADS_SELECT_LP_TEST_3	"[2.3.LP.3] Lowpower: Select from ads by ad order and obsolete"
#define MPL_CAT_ADS_SELECT_LP_TEST_4	"[2.3.LP.4] Lowpower: Select from ads by ad start date order"
#define MPL_CAT_ADS_SELECT_LP_TEST_5	"[2.3.LP.5] Lowpower: Select from ads all"
#define MPL_CAT_ADS_SELECT_LP_TEST_6	"[2.3.LP.6] Lowpower: Delete all from ads"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsCampaign = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsTime = ATMLIB_MPL_CAT_HANDLE_INVALID;

static ATMLIB_MPL_CAT_SELECT_RESULTS	    SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_VALUE_LIST		ValueList = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

static int	NumExpectedResults = -1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_CreateAdsViewByAdsCampaign(void);
static void Test_CreateAdsViewByRotationOrder(void);
static void Test_CreateAdsViewByRotationTime(void);

static void Test_CreateCampaignAdsVlist(void);
static void Test_InsertAds(void);

static void Test_CreateSelectSpecAdsAds(void);
static void Test_CreateSelectSpecAdsCampaign(void);
static void Test_CreateSelectSpecAdsCampaignAndObsolete(void);
static void Test_CreateSelectSpecAll(void);

static void Test_SelectOneAd(void);
static void Test_SelectAdsByOrder(void);
static void Test_SelectAdsByTime(void);
static void Test_SelectAll(void);
static void Test_SelectAllNoResults(void);

static void Test_DeleteAll(void);

static void Test_FreeSelectSpec(void);
static void Test_FreeVlist(void);
static void Test_FreeViews(void);
static void Test_FreeSelectResults(void);

static void Test_GetAllResult(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_SelectOneAd[] = {
	{ "[1] Create Ads View",				Test_CreateAdsViewByAdsCampaign },
	{ "[2] Create vlist",					Test_CreateCampaignAdsVlist },
	{ "[3] Insert new Ads",					Test_InsertAds },
	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpecAdsAds },
	{ "[6] Select one Ad",					Test_SelectOneAd },
	{ "[7] Free Select Spec",				Test_FreeSelectSpec },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectAdsByOrder[] = {
	{ "[1] Create Ads View",				Test_CreateAdsViewByRotationOrder },
//	{ "[2] Create vlist",					Test_CreateCampaignAdsVlist },
//	{ "[3] Insert new Ads",					Test_InsertAds },
//	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpecAdsCampaign },
	{ "[6] Select one Campaign",			Test_SelectAdsByOrder },
	{ "[7] Free Select Spec",				Test_FreeSelectSpec },
	{ "[8] Get All Result",					Test_GetAllResult },
	{ "[9] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectAdsByOrderAndObsolete[] = {
//	{ "[1] Create Ads View",				Test_CreateAdsViewByRotationOrder },
//	{ "[2] Create vlist",					Test_CreateCampaignAdsVlist },
//	{ "[3] Insert new Ads",					Test_InsertAds },
//	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpecAdsCampaignAndObsolete },
	{ "[6] Select one Campaign",			Test_SelectAdsByOrder },
	{ "[7] Free Select Spec",				Test_FreeSelectSpec },
	{ "[8] Get All Result",					Test_GetAllResult },
	{ "[9] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectAdsByTime[] = {
	{ "[1] Create Ads View",				Test_CreateAdsViewByRotationTime },
//	{ "[2] Create vlist",					Test_CreateCampaignAdsVlist },
//	{ "[3] Insert new Ads",					Test_InsertAds },
//	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpecAdsCampaign},
	{ "[6] Select one Campaign",			Test_SelectAdsByTime },
	{ "[7] Free Select Spec",				Test_FreeSelectSpec },
	{ "[8] Get All Result",					Test_GetAllResult },
	{ "[9] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectAll[] = {
	{ "[1] Create Select Spec",				Test_CreateSelectSpecAll },
	{ "[2] Select all Campaign",			Test_SelectAll },
	{ "[3] Free Select Spec",				Test_FreeSelectSpec },
	{ "[4] Print all results",				Test_GetAllResult },
	{ "[5] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteAll[] = {
	{ "[1] Create Select Spec",					 Test_CreateSelectSpecAll },
	{ "[2] Delete all Campaign",				 Test_DeleteAll },
	{ "[3] Select all Campaigns - none Results", Test_SelectAllNoResults },
	{ "[4] Free Select Spec",					 Test_FreeSelectSpec },
	{ "[5] Free the Views",						 Test_FreeViews },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_ADS_SELECT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneAd},
  { MPL_CAT_ADS_SELECT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByOrder},
  { MPL_CAT_ADS_SELECT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByOrderAndObsolete},
  { MPL_CAT_ADS_SELECT_TEST_4, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByTime},
  { MPL_CAT_ADS_SELECT_TEST_5, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAll},
  { MPL_CAT_ADS_SELECT_TEST_6, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_ADS_SELECT_TEST_1,
 MPL_CAT_ADS_SELECT_TEST_2,
 MPL_CAT_ADS_SELECT_TEST_3,
 MPL_CAT_ADS_SELECT_TEST_4,
 MPL_CAT_ADS_SELECT_TEST_5,
 MPL_CAT_ADS_SELECT_TEST_6,
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_ADS_SELECT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneAd},
  { MPL_CAT_ADS_SELECT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByOrder},
  { MPL_CAT_ADS_SELECT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByOrderAndObsolete},
  { MPL_CAT_ADS_SELECT_LP_TEST_4, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAdsByTime},
  { MPL_CAT_ADS_SELECT_LP_TEST_5, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAll},
  { MPL_CAT_ADS_SELECT_LP_TEST_6, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_ADS_SELECT_LP_TEST_1,
 MPL_CAT_ADS_SELECT_LP_TEST_2,
 MPL_CAT_ADS_SELECT_LP_TEST_3,
 MPL_CAT_ADS_SELECT_LP_TEST_4,
 MPL_CAT_ADS_SELECT_LP_TEST_5,
 MPL_CAT_ADS_SELECT_LP_TEST_6,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_AdsSelect(void)
{
	CU_register_suites(SuitesArray); 
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_AdsSelect_Lowpower(void)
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
	static i=0;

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
	static i=0;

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
static void Test_CreateAdsViewByAdsCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateAdsViewByAdsCampaign)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");

	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);								
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsCampaign);								
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);										
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateAdsViewByRotationOrder(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateAdsViewByRotationOrder)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);										
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsOrder);											
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);												
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateAdsViewByRotationTime(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateAdsViewByRotationTime)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);										
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsTime);											
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);												
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateCampaignAdsVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCampaignAdsVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, 10);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, 100);					
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 0);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, 50);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 0);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 0);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, true);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_InsertAds(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCampaign)
	SYSTEM_STATUS status;
	//XSTATUS		  dcat_status;
	//XUSHORT		  num_items;
	int			  i;
	int			  j;

	ATM_TEST_LOG_REPORT_0("start");

	for (i=1; i <= 10; i++)
	{
		status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, 100+i);		
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		for(j=1; j <= 5; j++)
		{
			status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, j);		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

			status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 10-j);		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

			status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 300000 + (j*100));		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

			if ( (j == 2) || (j == 3) )
			{
				status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, false);			
				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			}
			else
			{
				status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, true);			
				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			}
	
			status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
										   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
										   ValueList);
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		}

	}
	//dcat_status = DCAT_DB_GetNumAdsInDB(E_DCAT_TABLE_TYPE_ADS, &num_items);
	//ATM_MPL_TEST_ASSERT(dcat_status == XSTATUS_OK);

	//XDEBUG_LOW_REPORT_1(0u, "num_items in table - %d", num_items);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecAdsAds(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecAdsAds)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_2("start, search for campaign id %d, ad id =%d", 103, 3);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 103);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 3);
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
	if (ViewAdsCampaign != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewAdsCampaign);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewAdsCampaign = ATMLIB_MPL_CAT_HANDLE_INVALID;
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
static void Test_SelectOneAd(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectOneAd)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list;
	uint32_t						campaign_id;
	uint32_t						ad_id;
	SYSTEM_STATUS					status;

	ATM_TEST_LOG_REPORT_0("start");

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsCampaign, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, &campaign_id);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		
	status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, &ad_id);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	ATM_TEST_LOG_REPORT_2("campaign_id = %d, ad_id = %d", campaign_id, ad_id);

	status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	ATM_TEST_LOG_REPORT_0("end");
}

/*---------------------------------------------------------------------------*/
static void Test_SelectAdsByOrder(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAdsByOrder)
	SYSTEM_STATUS	status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsOrder, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_SelectAdsByTime(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAdsByTime)
	SYSTEM_STATUS	status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsTime, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
static void Test_SelectAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsCampaign, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_SelectAllNoResults(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAllNoResults)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsCampaign, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	
	status = ATMLIB_MPL_CAT_SResultsFree(SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATM_TEST_LOG_REPORT_0("end");
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteAll)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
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


