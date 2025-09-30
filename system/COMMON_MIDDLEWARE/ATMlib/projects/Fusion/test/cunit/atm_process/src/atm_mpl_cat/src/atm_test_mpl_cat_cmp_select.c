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

#define MPL_CAT_CAMP_SELECT_TEST_1	"[2.2.1] Select one Campaign event"		
#define MPL_CAT_CAMP_SELECT_TEST_2	"[2.2.2] Select all Campaign events"		
#define MPL_CAT_CAMP_SELECT_TEST_3	"[2.2.3] Update all Campaign events"		
#define MPL_CAT_CAMP_SELECT_TEST_4	"[2.2.4] Delete all Campaign events"	

#define MPL_CAT_CAMP_SELECT_LP_TEST_1	"[2.2.LP.1] Lowpower: Select one Campaign event"
#define MPL_CAT_CAMP_SELECT_LP_TEST_2	"[2.2.LP.2] Lowpower: Select all Campaign events"
#define MPL_CAT_CAMP_SELECT_LP_TEST_3	"[2.2.LP.3] Lowpower: Update all Campaign events"
#define MPL_CAT_CAMP_SELECT_LP_TEST_4	"[2.2.LP.4] Lowpower: Delete all Campaign events"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATMLIB_MPL_CAT_VIEW_HANDLE			CampaignView = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_SELECT_RESULTS	    SelectResults = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_VALUE_LIST		ValueList = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_CreateCampaignView(void);

static void Test_CreateCampaignVlist(void);
static void Test_CreateUpdateCampaignVlist(void);
static void Test_InsertCampaigns(void);

static void Test_CreateSelectSpec(void);
static void Test_CreateSelectSpecAll(void);

static void Test_SelectOneCampaign(void);
static void Test_SelectAll(void);
static void Test_SelectAllNoResults(void);

static void Test_UpdateAll(void);
static void Test_DeleteAll(void); 

static void Test_PrintAllResults(void);

static void Test_FreeSelectSpec(void);
static void Test_FreeVlist(void);
static void Test_FreeViews(void);
static void Test_FreeSelectResults(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_SelectOneCampaign[] = {
	{ "[1] Create Campaign View",			Test_CreateCampaignView },
	{ "[2] Create vlist",					Test_CreateCampaignVlist },
	{ "[3] Insert new Campaigns",			Test_InsertCampaigns },
	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Create Select Spec",				Test_CreateSelectSpec },
	{ "[6] Select one Campaign",			Test_SelectOneCampaign },
	{ "[7] Free Select Spec",				Test_FreeSelectSpec },
	{ "[8] Print all results",				Test_PrintAllResults },
	{ "[9] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SelectAll[] = {
	{ "[1] Create Select Spec",				Test_CreateSelectSpecAll },
	{ "[2] Select all Campaign",			Test_SelectAll },
	{ "[3] Free Select Spec",				Test_FreeSelectSpec },
	{ "[4] Print all results",				Test_PrintAllResults },
	{ "[5] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_UpdateAll[] = {
	{ "[1] Create Select Spec",				Test_CreateSelectSpecAll },
	{ "[2] Create update vlist",			Test_CreateUpdateCampaignVlist },
	{ "[3] Update all Campaign",			Test_UpdateAll },
	{ "[4] Free the vlist",					Test_FreeVlist },
	{ "[5] Select all Campaign",			Test_SelectAll },
	{ "[6] Free Select Spec",				Test_FreeSelectSpec },
	{ "[7] Print all results",				Test_PrintAllResults },
	{ "[8] Free the select_results",		Test_FreeSelectResults },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteAll[] = {
	{ "[1] Create Select Spec",					 Test_CreateSelectSpecAll },
	{ "[2] Delete all Campaign",				 Test_DeleteAll },
	{ "[3] Select all Campaigns - none Results", Test_SelectAllNoResults },
	{ "[4] Free Select Spec",					 Test_FreeSelectSpec },
	{ "[5] Free the select_results",			 Test_FreeSelectResults },
	{ "[6] Free the Views",						 Test_FreeViews },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_CAMP_SELECT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneCampaign},
  { MPL_CAT_CAMP_SELECT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAll},
  { MPL_CAT_CAMP_SELECT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_UpdateAll},
  { MPL_CAT_CAMP_SELECT_TEST_4, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_CAMP_SELECT_TEST_1,
 MPL_CAT_CAMP_SELECT_TEST_2,
 MPL_CAT_CAMP_SELECT_TEST_3,
 MPL_CAT_CAMP_SELECT_TEST_4,
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_CAMP_SELECT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectOneCampaign},
  { MPL_CAT_CAMP_SELECT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_SelectAll},
  { MPL_CAT_CAMP_SELECT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_UpdateAll},
  { MPL_CAT_CAMP_SELECT_LP_TEST_4, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteAll},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_CAMP_SELECT_LP_TEST_1,
 MPL_CAT_CAMP_SELECT_LP_TEST_2,
 MPL_CAT_CAMP_SELECT_LP_TEST_3,
 MPL_CAT_CAMP_SELECT_LP_TEST_4,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_CampSelect(void)
{
	CU_register_suites(SuitesArray);
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_CampSelect_Lowpower(void)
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
static void Test_CreateCampaignView(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCampaignView)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");


	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);									
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_NewView(view_spec, &CampaignView);										
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);											
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateCampaignVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCampaignVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 10);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION, 1);							ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE, 0);							ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_ROTATION_METHOD, 0);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME, 10);						ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME, 10);						ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS, 10);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 2);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE, 10);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID, 10);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING, 10);						ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP, 10);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, 10);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, true);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateUpdateCampaignVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateUpdateCampaignVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION, 2);								ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 1);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetOperand(ValueList,
											E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 
											E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);	
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, false);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_InsertCampaigns(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCampaign)
	SYSTEM_STATUS status;
	//XSTATUS		  dcat_status;
	//XUSHORT		  num_items;
	int			  i;

	ATM_TEST_LOG_REPORT_0("start");

	for (i=0; i< 10; i++)
	{
		status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 100+i);		
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
									   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
									   ValueList);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	}
	//dcat_status = DCAT_DB_GetNumAdsInDB(E_DCAT_TABLE_TYPE_CAMPAIGN, &num_items);
	//ATM_MPL_TEST_ASSERT(dcat_status == XSTATUS_OK);

	//XDEBUG_LOW_REPORT_1(0u, "num_items in table - %d", num_items);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpec(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpec)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(SelectSpec, 
										   E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 
										   E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 
										   105);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CreateSelectSpecAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateSelectSpecAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &SelectSpec);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_SelectOneCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectOneCampaign)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, CampaignView, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_SelectAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, CampaignView, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_SelectAllNoResults(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SelectAllNoResults)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, CampaignView, SelectSpec, &SelectResults);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
}

/*---------------------------------------------------------------------------*/
static void Test_UpdateAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_UpdateAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, 
									  ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
									  SelectSpec, 
									  ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_DeleteAll(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteAll)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE,
								  ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN,
						          SelectSpec);
	ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
}

/*---------------------------------------------------------------------------*/
static void Test_PrintAllResults(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PrintAllResults)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	uint32_t		entry_id;
	uint32_t		campaign_id;
	uint32_t		start_date;
	uint16_t		num_used_impressions;
	bool			is_obsolete;
	int				i = 0;

	ATM_TEST_LOG_REPORT_0("start");
	while(status == ATMLIB_MPL_CAT_STATUS_OK)
	{
		i++;
		/*currently - getting this property is not supported*/
		/*status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CMP_ENTRY_ID, &entry_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);*/

		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &campaign_id);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
			
		status = ATMLIB_MPL_CAT_SResultsGetLong(SelectResults, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME, &start_date);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetShort(SelectResults, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, &num_used_impressions);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetBool(SelectResults, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, &is_obsolete);
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

		ATM_TEST_LOG_REPORT_5("[%d] campaign_id = %d, start_date = %d, num_used_impressions = %d, is_obsolete = %d", 
								entry_id, campaign_id, start_date, num_used_impressions, is_obsolete);

		status = ATMLIB_MPL_CAT_SResultsNextRow(SelectResults);
		ATM_MPL_TEST_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK)||(status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_TEST_LOG_REPORT_1("end, num items = %d", i);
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
static void Test_FreeViews(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeViews)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	if (CampaignView != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(CampaignView);	
		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
		
		CampaignView = ATMLIB_MPL_CAT_HANDLE_INVALID;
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

