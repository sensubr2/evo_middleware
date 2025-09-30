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

#define MPL_CAT_JOIN_SELECT_TEST_1	"[2.4.1] Insert Data To Tables"						/*!< @brief ??? */
#define MPL_CAT_JOIN_SELECT_TEST_2	"[2.4.2] Select Campaign from join"				/*!< @brief ??? */
#define MPL_CAT_JOIN_SELECT_TEST_3	"[2.4.3] Delete all from ads, cai, instance"			/*!< @brief ??? */

#define MPL_CAT_JOIN_SELECT_LP_TEST_1	"[2.4.LP.1] Lowpower: Insert Data To Tables"						/*!< @brief ??? */
#define MPL_CAT_JOIN_SELECT_LP_TEST_2	"[2.4.LP.2] Lowpower: Select Campaign from join"				/*!< @brief ??? */
#define MPL_CAT_JOIN_SELECT_LP_TEST_3	"[2.4.LP.3] Lowpower: Delete all from ads, cai, instance"			/*!< @brief ??? */


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsCampaign = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewAdsTime = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewCai = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewInst = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE			ViewJoin = ATMLIB_MPL_CAT_HANDLE_INVALID;

static ATMLIB_MPL_CAT_SELECT_RESULTS	    SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_VALUE_LIST		ValueList = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

static int	NumExpectedResults = -1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_CreateViews(void);
static void Test_CreateCampaignAdsVlist(void);
static void Test_CreateCaiVlist(void);
static void Test_CreateInstanceVlist(void);
static void Test_InsertEventsToAds(void);
static void Test_InsertEventsToCai(void);
static void Test_InsertEventsToInstance(void);

static void Test_CreateSelectSpecJoin(void);
static void Test_CreateSelectSpecAll(void);

static void Test_FreeSelectSpec(void);
static void Test_FreeVlist(void);
static void Test_FreeSelectResults(void);
static void Test_FreeViews(void);

static void Test_SelectJoin(void);

static void Test_DeleteAllCampaignAds(void);
static void Test_DeleteAllCai(void);
static void Test_DeleteAllInstance(void);

static void Test_GetAllResult(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_InsertDataToTables[] = {
	{ "[1] Create Views",						Test_CreateViews },
	{ "[2] Create Campaign Ads vlist",			Test_CreateCampaignAdsVlist },
	{ "[3] Insert new events to Campaign Ads",	Test_InsertEventsToAds },
	{ "[4] Free vlist",							Test_FreeVlist },
	{ "[5] Create Cai vlist",					Test_CreateCaiVlist },
	{ "[6] Insert new events to Cai",			Test_InsertEventsToCai },
	{ "[7] Free vlist",							Test_FreeVlist },
	{ "[8] Create Instance vlist",				Test_CreateInstanceVlist },
	{ "[9] Insert new events to Instance",		Test_InsertEventsToInstance },
	{ "[10] Free vlist",						Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectJoin[] = {
	{ "[1] Create Select Spec",					Test_CreateSelectSpecJoin },
	{ "[5] Select one Campaign",				Test_SelectJoin },
	{ "[6] Free Select Spec",					Test_FreeSelectSpec },
	{ "[6] Get All Result",						Test_GetAllResult },
	{ "[9] Free the select results",			Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_DeleteAll[] = {
	{ "[1] Create Select Spec",						Test_CreateSelectSpecAll },
	{ "[2] Delete all row of Campaign ads table",	Test_DeleteAllCampaignAds },
	{ "[3] Delete all row of Cai table",			Test_DeleteAllCai },
	{ "[4] Delete all row of Instance table",		Test_DeleteAllInstance },
	{ "[5] Free Select Spec",						Test_FreeSelectSpec },
	{ "[6] Free the Views",							Test_FreeViews },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_JOIN_SELECT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertDataToTables},
  { MPL_CAT_JOIN_SELECT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectJoin},
  { MPL_CAT_JOIN_SELECT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_JOIN_SELECT_TEST_1,
 MPL_CAT_JOIN_SELECT_TEST_2,
 MPL_CAT_JOIN_SELECT_TEST_3,
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_JOIN_SELECT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertDataToTables},
  { MPL_CAT_JOIN_SELECT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectJoin},
  { MPL_CAT_JOIN_SELECT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_JOIN_SELECT_LP_TEST_1,
 MPL_CAT_JOIN_SELECT_LP_TEST_2,
 MPL_CAT_JOIN_SELECT_LP_TEST_3,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_JoinSelect(void)
{
	CU_register_suites(SuitesArray);
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_JoinSelect_Lowpower(void)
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
static void Test_CreateViews(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_CreateViews)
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

	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsOrder);											
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsTime);											
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAI);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_CAI_IDS);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewCai);												
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_INST_INSTANCE_ID);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewInst);												
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewJoin);												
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

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, 100);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, 1000);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 0);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, 50);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 0);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 0);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, false);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateCaiVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCaiVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, 100);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, 1000);				
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, 10000);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, false);			
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateInstanceVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateInstanceVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, 10000);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, 4567);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, 4);		
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, 0);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_InsertEventsToAds(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertEventsToAds)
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

		for(j=1; j <= 4; j++)
		{
			status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, 1000+j);		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

			status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 10-j);		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

			status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 300000 + (j*100));		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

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
static void Test_InsertEventsToCai(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertEventsToCai)
	SYSTEM_STATUS status;
	// XSTATUS		  dcat_status;
	// XUSHORT		  num_items;
	int			  i;
	int			  j;
	int			  k;

	ATM_TEST_LOG_REPORT_0("start");

	for (i=1; i <= 10; i++)
	{
		status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, 100+i);		
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		for(j=1; j <= 4; j++)
		{
			status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, 1000+j);		
			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			for(k=1; k <= 5; k++)
			{
				status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, 10000+k);		
				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

				status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
											   ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, 
											   ValueList);
				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			}
		}
	}

	// dcat_status = DCAT_DB_GetNumAdsInDB(E_DCAT_TABLE_TYPE_CAI, &num_items);
	// ATM_MPL_TEST_ASSERT(dcat_status == XSTATUS_OK);

	// XDEBUG_LOW_REPORT_1(0u, "num_items in table - %d", num_items);
}

/*---------------------------------------------------------------------------*/
static void Test_InsertEventsToInstance(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertEventsToInstance)
	SYSTEM_STATUS status;
	// XSTATUS		  dcat_status;
	// XUSHORT		  num_items;
	int			  i;

	ATM_TEST_LOG_REPORT_0("start");

	for (i=1; i <= 5; i++)
	{
		status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, 10000+i);		
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
									   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
									   ValueList);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	}
	// dcat_status = DCAT_DB_GetNumAdsInDB(E_DCAT_TABLE_TYPE_INSTANCE, &num_items);
	// ATM_MPL_TEST_ASSERT(dcat_status == XSTATUS_OK);

	// XDEBUG_LOW_REPORT_1(0u, "num_items in table - %d", num_items);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecJoin(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecJoin)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_1("start, search for campaign id %d", 106);
	NumExpectedResults = -1;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, 
										   E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, 
										   E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 
										   106);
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
static void Test_SelectJoin(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectJoin)
	SYSTEM_STATUS	status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE,
								   ViewJoin, 
								   SelectSpec, 
								   &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteAllCampaignAds(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteAllCampaignAds)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
								   SelectSpec);
	ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteAllCai(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteAllCai)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
							       ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, 
								   SelectSpec);
	ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteAllInstance(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteAllInstance)
	SYSTEM_STATUS status;

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, SelectSpec);
	ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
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
	if (ViewCai != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewCai);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewCai = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
	if (ViewInst != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewInst);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewInst = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
	if (ViewJoin != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(ViewJoin);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		ViewJoin = ATMLIB_MPL_CAT_HANDLE_INVALID;
	}
}

/*---------------------------------------------------------------------------*/
static void Test_GetAllResult(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_GetAllResult)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	uint32_t		ads_campaign_id;
	uint32_t		ads_ad_id;
	uint32_t		ads_start_date;
	uint32_t		cai_campaign_id;
	uint32_t		cai_ad_id;
	uint32_t		cai_instance_id;
	uint32_t		inst_instance_id;
	uint32_t		inst_ref_count;
	uint8_t			ads_order;
	int				i = 0;

	ATM_TEST_LOG_REPORT_0("start");
	while(status == ATMLIB_MPL_CAT_STATUS_OK)
	{
		i++;
		/* ADS_CAMPAIGN */
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, &ads_campaign_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, &ads_ad_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, &ads_start_date);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetChar(SelectResults, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, &ads_order);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		/* CAI */
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, &cai_campaign_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, &cai_ad_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, &cai_instance_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		/* INST */
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, &inst_instance_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, &inst_ref_count);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


		ATM_TEST_LOG_REPORT_9("ads_campaign[%d, %d, %d, %d], cai[%d, %d, %d], inst[%d, %d]", 
								ads_campaign_id, ads_ad_id, ads_start_date, ads_order, 
								cai_campaign_id, cai_ad_id, cai_instance_id,
								inst_instance_id, inst_ref_count);


		status = ATMLIB_MPL_CAT_SResultsNextRow(SelectResults);
		ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK)||(status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	if (NumExpectedResults != -1)
	{
		ATM_MPL_TEST_ASSERT(NumExpectedResults == i);
	}
	ATM_TEST_LOG_REPORT_1("end, num items = %d", i);
}



