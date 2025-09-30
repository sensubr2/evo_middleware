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
#include "dbengine_api.h"
#include "atm_test_common.h"
#include "atm_test_mpl_cat_common.h"
#include "atmlib_mpl_cat.h"
//#include "atm_mpl_properties.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CAT_INSERT_TEST_1	"[2.1.1] Insert one Campaign event"		
#define MPL_CAT_INSERT_TEST_2	"[2.1.2] Insert one Campaign Ads event"	
#define	MPL_CAT_INSERT_TEST_3	"[2.1.3] Insert one Instance event"		
#define	MPL_CAT_INSERT_TEST_4	"[2.1.4] Insert one Cai event"			
#define	MPL_CAT_INSERT_TEST_5	"[2.1.5] Insert one Crd event"			

#define MPL_CAT_INSERT_LP_TEST_1	"[2.1.LP.1] Insert one Campaign event"
#define MPL_CAT_INSERT_LP_TEST_2	"[2.1.LP.2] Insert one Campaign Ads event"
#define	MPL_CAT_INSERT_LP_TEST_3	"[2.1.LP.3] Insert one Instance event"
#define	MPL_CAT_INSERT_LP_TEST_4	"[2.1.LP.4] Insert one Cai event"
#define	MPL_CAT_INSERT_LP_TEST_5	"[2.1.LP.5] Insert one Crd event"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATMLIB_MPL_CAT_VIEW_VALUE_LIST	ValueList;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

void Test_CreateCampaignVlist(void);
void Test_CreateCampaignAdsVlist(void);
void Test_CreateInstancesVlist(void);
void Test_CreateCaiVlist(void);
void Test_CreateCrdVlist(void);


void Test_InsertCampaign(void);
void Test_InsertCampaignAds(void);
void Test_InsertInstance(void);
void Test_InsertCai(void);
void Test_InsertCrd(void);


void Test_FreeVlist(void);

void Test_CheckInsert(int * num_changes);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_InsertOneCampaign[] = {
	{ "[1] Create vlist",					Test_CreateCampaignVlist },
	{ "[2] Insert new Campaign",			Test_InsertCampaign },
	{ "[3] Free the vlist",					Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InsertOneCampaignAds[] = {
	{ "[1] Create vlist",					Test_CreateCampaignAdsVlist },
	{ "[2] Insert new Campaign Ads",		Test_InsertCampaignAds },
	{ "[3] Free the vlist",					Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InsertOneInstance[] = {
	{ "[1] Create vlist",					Test_CreateInstancesVlist },
	{ "[2] Insert new Instance",			Test_InsertInstance },
	{ "[3] Free the vlist",					Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InsertOneCai[] = {
	{ "[1] Create vlist",					Test_CreateCaiVlist },
	{ "[2] Insert new Cai",					Test_InsertCai },
	{ "[3] Free the vlist",					Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InsertOneCrd[] = {
	{ "[1] Create vlist",					Test_CreateCrdVlist },
	{ "[2] Insert new Crd",					Test_InsertCrd },
	{ "[3] Free the vlist",					Test_FreeVlist },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_INSERT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCampaign},
  { MPL_CAT_INSERT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCampaignAds},
  { MPL_CAT_INSERT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneInstance},
  { MPL_CAT_INSERT_TEST_4, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCai},
  { MPL_CAT_INSERT_TEST_5, Init_PrintTestName,   ATM_MPL_TEST_NULL, TestsArray_InsertOneCrd},    
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_INSERT_TEST_1,
 MPL_CAT_INSERT_TEST_2,
 MPL_CAT_INSERT_TEST_3,
 MPL_CAT_INSERT_TEST_4,
 MPL_CAT_INSERT_TEST_5, 
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_INSERT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCampaign},
  { MPL_CAT_INSERT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCampaignAds},
  { MPL_CAT_INSERT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneInstance},
  { MPL_CAT_INSERT_LP_TEST_4, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InsertOneCai},
  { MPL_CAT_INSERT_LP_TEST_5, Init_PrintLPTestName,   ATM_MPL_TEST_NULL, TestsArray_InsertOneCrd},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_INSERT_LP_TEST_1,
 MPL_CAT_INSERT_LP_TEST_2,
 MPL_CAT_INSERT_LP_TEST_3,
 MPL_CAT_INSERT_LP_TEST_4,
 MPL_CAT_INSERT_LP_TEST_5,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_Insert(void)
{
	CU_register_suites(SuitesArray);
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_Insert_Lowpower(void)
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
void Test_CreateCampaignVlist(void)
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
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 10);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE, 10);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID, 10);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING, 10);						ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP, 10);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, 10);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, true);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
void Test_CreateCampaignAdsVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCampaignAdsVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, 10);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, 100);					ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 0);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, 50);		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 0);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 10);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, true);			ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void Test_CreateInstancesVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateInstancesVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, 1000);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, 0);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, 1);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, 0);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void Test_CreateCaiVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCaiVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, 10);		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, 100);				ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, 1000);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, true);		ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void Test_CreateCrdVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CreateCrdVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 10);         ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, 100);	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, 1000);     ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP, 1);           ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP, 2);       ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);    
}

/*---------------------------------------------------------------------------*/
void Test_InsertCampaign(void)
{

	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCampaign)
	SYSTEM_STATUS status;
	int		  num_items;
	ATM_TEST_LOG_REPORT_0("start");

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
								   ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	Test_CheckInsert(&num_items);
	ATM_MPL_TEST_ASSERT(num_items == 1);

	ATM_TEST_LOG_REPORT_1("num_items in table:[%d]", num_items);
	
}

/*---------------------------------------------------------------------------*/
void Test_InsertCampaignAds(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCampaignAds)
	SYSTEM_STATUS status;
	int		  num_items;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
								   ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	Test_CheckInsert(&num_items);
	ATM_MPL_TEST_ASSERT(num_items == 1);

	ATM_TEST_LOG_REPORT_1("num_items in table - %d", num_items);



}

/*---------------------------------------------------------------------------*/
void Test_InsertInstance(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertInstance)
	SYSTEM_STATUS status;
	int		  num_items;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	Test_CheckInsert(&num_items);
	ATM_MPL_TEST_ASSERT(num_items == 1);

	ATM_TEST_LOG_REPORT_1("num_items in table - %d", num_items);
}

/*---------------------------------------------------------------------------*/
void Test_InsertCai(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCai)
	SYSTEM_STATUS status;
	int 	  num_items;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, 
								   ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	Test_CheckInsert(&num_items);
	ATM_MPL_TEST_ASSERT(num_items == 1);
}

/*---------------------------------------------------------------------------*/
void Test_InsertCrd(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_InsertCrd)
	SYSTEM_STATUS status;
	int 	  num_items;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, 
								   ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	Test_CheckInsert(&num_items);
	ATM_MPL_TEST_ASSERT(num_items == 1);
}

/*---------------------------------------------------------------------------*/
void Test_FreeVlist(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_FreeVlist)
	SYSTEM_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void Test_CheckInsert(int * num_changes)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CheckInsert)
	SYSTEM_STATUS status;
	DBENGINE_API_DbContext *db;

	/*TBD - better solution: Run "select (*) from table" and count rows */
	/*meanwhile: count number of lines updated*/
	
	status = CDB_GetDb(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, &db);
	ATM_MPL_TEST_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = DBENGINE_API_GetLineChanges(db, num_changes);
	ATM_MPL_TEST_ASSERT(status == DBENGINE_API_STATUS_OK);	
}
