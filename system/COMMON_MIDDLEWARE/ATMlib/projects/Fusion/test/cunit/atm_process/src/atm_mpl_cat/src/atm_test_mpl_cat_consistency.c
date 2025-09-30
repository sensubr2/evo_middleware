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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CAT_DB_CONSISTENCY_TEST_1	"[2.6.1] Check consistent DB"		
#define MPL_CAT_DB_CONSISTENCY_TEST_2	"[2.6.2] Check inconsistent DB - excess CAI"	
#define	MPL_CAT_DB_CONSISTENCY_TEST_3	"[2.6.3] Check inconsistent DB - excess instances"		
#define	MPL_CAT_DB_CONSISTENCY_TEST_4	"[2.6.4] Check inconsistent DB - excess campaign"
#define	MPL_CAT_DB_CONSISTENCY_TEST_5	"[2.6.5] Check inconsistent DB - excess ads"
#define	MPL_CAT_DB_CONSISTENCY_TEST_6	"[2.6.6] Free resources"

#define MPL_CAT_DB_CONSISTENCY_LP_TEST_1	"[2.6.LP.1] Lowpower: Check consistent DB"
#define MPL_CAT_DB_CONSISTENCY_LP_TEST_2	"[2.6.LP.2] Lowpower: Check inconsistent DB - excess CAI"
#define	MPL_CAT_DB_CONSISTENCY_LP_TEST_3	"[2.6.LP.3] Lowpower: Check inconsistent DB - excess instances"
#define	MPL_CAT_DB_CONSISTENCY_LP_TEST_4	"[2.6.LP.4] Lowpower: Check inconsistent DB - excess campaign"
#define	MPL_CAT_DB_CONSISTENCY_LP_TEST_5	"[2.6.LP.5] Lowpower: Check inconsistent DB - excess ads"
#define	MPL_CAT_DB_CONSISTENCY_LP_TEST_6	"[2.6.LP.6] Lowpower: Free resources"

/*only crucial fields are defined in these structs, not all table properties. TBD - change these structs & add fields*/
typedef struct CAI_ENTRY_
{
	uint32_t campaign_id;
	uint32_t ad_id;
	uint32_t ad_instance_id;
}CAI_ENTRY;

typedef struct CMP_ENTRY_
{
	uint32_t campaign_id;
	uint8_t campaign_type;
}CMP_ENTRY;	

typedef struct INSTANCE_ENTRY_
{
	uint32_t ad_instance_id;
	uint32_t encoding_profile;
	uint32_t ref_counter;		/*don't really need this for db consistency check - just need it for db layout*/
}INSTANCE_ENTRY;	

typedef struct AD_ENTRY_
{
	uint32_t campaign_id;
	uint32_t ad_id;
}AD_ENTRY;

#define NUM_ENTRIES_IN_CAI_TABLE		7U
#define NUM_ENTRIES_IN_CAMP_TABLE		7U
#define NUM_ENTRIES_IN_INSTANCES_TABLE	5U
#define NUM_ENTRIES_IN_ADS_TABLE		6U

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static const CAI_ENTRY CAITable[NUM_ENTRIES_IN_CAI_TABLE] = {
	{101, 201, 301},
	{102, 202, 302},
	{103, 203, 301},
	{104, 204, 302},
	{105, 205, 303},
	{105, 205, 304},
	{106, 202, 305}
};

static const CMP_ENTRY CampTable[NUM_ENTRIES_IN_CAMP_TABLE] = {
	{101, 1}, 
	{102, 1}, 
	{103, 1}, 
	{104, 1}, 
	{105, 1}, 
	{106, 1}, 
	{110, 2}	/*2 = LIVE campaign*/
};

static const INSTANCE_ENTRY InstancesTable[NUM_ENTRIES_IN_INSTANCES_TABLE] = {
	{301, 1, 2}, 
	{302, 1, 2}, 
	{303, 1, 1}, 
	{304, 2, 1}, /*2 = different encoding profile, (dummy value)*/
	{305, 1, 1}
};

static const AD_ENTRY AdsTable[NUM_ENTRIES_IN_CAI_TABLE] = {
	{101, 201}, 
	{102, 202}, 
	{103, 203}, 
	{104, 204}, 
	{105, 205}, 
	{106, 202}
};

static ATMLIB_MPL_CAT_VIEW_VALUE_LIST		ValueList;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_CleanDB(void);
static void Test_PopulateConsistentDB(void);

static void Test_PopulateInconsistentDBExcessCAI(void);
static void Test_PopulateInconsistentDBExcessInstances(void);
static void Test_PopulateInconsistentDBExcessCamp(void);
static void Test_PopulateInconsistentDBExcessAds(void);

static void Test_CheckDBIntegrityTrue(void);
static void Test_CheckDBIntegrityFalse(void);

static void InsertCAI(CAI_ENTRY *cai_entry);
static void InsertCamp(CMP_ENTRY *cmp_entry);
static void InsertInstance(INSTANCE_ENTRY *instance_entry);
static void InsertAd(AD_ENTRY *ad_entry);

static SYSTEM_STATUS DeleteInvalidFile(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_ConsistentDB[] = {
	{ "[1] Clean DB (just in case)",		Test_CleanDB },
	{ "[2] Populate consistent DB",			Test_PopulateConsistentDB },
	{ "[3] Check DB integrity (true)",		Test_CheckDBIntegrityTrue },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InconsistentDBExcessCAI[] = {
	{ "[1] Clean DB",								Test_CleanDB },
	{ "[2] Populate consistent DB (excess CAI)",	Test_PopulateInconsistentDBExcessCAI },
	{ "[3] Check DB integrity (false)",				Test_CheckDBIntegrityFalse },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InconsistentDBExcessInstances[] = {
	{ "[1] Clean DB",										Test_CleanDB },
	{ "[2] Populate inconsistent DB (excess Instances)",	Test_PopulateInconsistentDBExcessInstances },
	{ "[3] Check DB integrity (false)",						Test_CheckDBIntegrityFalse },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InconsistentDBExcessCamp[] = {
	{ "[1] Clean DB",									Test_CleanDB },
	{ "[2] Populate inconsistent DB (excess camps)",	Test_PopulateInconsistentDBExcessCamp },
	{ "[3] Check DB integrity (false)",					Test_CheckDBIntegrityFalse },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InconsistentDBExcessAds[] = {
	{ "[1] Clean DB",									Test_CleanDB },
	{ "[2] Populate inconsistent DB (excess ads)",		Test_PopulateInconsistentDBExcessAds },
	{ "[3] Check DB integrity (false)",					Test_CheckDBIntegrityFalse },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_FreeResources[] = {
	{ "[1] Clean DB",									Test_CleanDB },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CAT_DB_CONSISTENCY_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_ConsistentDB},
  { MPL_CAT_DB_CONSISTENCY_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessCAI},
  { MPL_CAT_DB_CONSISTENCY_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessInstances},
  { MPL_CAT_DB_CONSISTENCY_TEST_4, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessCamp},
  { MPL_CAT_DB_CONSISTENCY_TEST_5, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessAds},
  { MPL_CAT_DB_CONSISTENCY_TEST_6, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_FreeResources},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CAT_DB_CONSISTENCY_TEST_1,
 MPL_CAT_DB_CONSISTENCY_TEST_2,
 MPL_CAT_DB_CONSISTENCY_TEST_3,
 MPL_CAT_DB_CONSISTENCY_TEST_4,
 MPL_CAT_DB_CONSISTENCY_TEST_5,
 MPL_CAT_DB_CONSISTENCY_TEST_6,
 NULL
};

static CU_SuiteInfo SuitesArrayLowpower[] = {
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_ConsistentDB},
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessCAI},
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessInstances},
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_4, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessCamp},
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_5, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_InconsistentDBExcessAds},
  { MPL_CAT_DB_CONSISTENCY_LP_TEST_6, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_FreeResources},
  CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
 MPL_CAT_DB_CONSISTENCY_LP_TEST_1,
 MPL_CAT_DB_CONSISTENCY_LP_TEST_2,
 MPL_CAT_DB_CONSISTENCY_LP_TEST_3,
 MPL_CAT_DB_CONSISTENCY_LP_TEST_4,
 MPL_CAT_DB_CONSISTENCY_LP_TEST_5,
 MPL_CAT_DB_CONSISTENCY_LP_TEST_6,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_DBConsistency(void)
{
	CU_register_suites(SuitesArray);
}

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_DBConsistency_Lowpower(void)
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
static void Test_CleanDB(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CleanDB)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &SelectSpec);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
								   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
								   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, 
								   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));

	status = ATMLIB_MPL_CAT_FreeSelectSpec(SelectSpec);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
								   
}
/*---------------------------------------------------------------------------*/
static void Test_PopulateConsistentDB(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_PopulateConsistentDB)
	int i;
			
	for(i=0 ; i<NUM_ENTRIES_IN_CAI_TABLE; i++)
	{
		InsertCAI(&CAITable[i]);
	}
	
	for(i=0 ; i<NUM_ENTRIES_IN_CAMP_TABLE; i++)
	{
		InsertCamp(&CampTable[i]);
	}
	
	for(i=0 ; i<NUM_ENTRIES_IN_INSTANCES_TABLE; i++)
	{
		InsertInstance(&InstancesTable[i]);
	}
	
	for(i=0 ; i<NUM_ENTRIES_IN_ADS_TABLE; i++)
	{
		InsertAd(&AdsTable[i]);
	}	
}
/*---------------------------------------------------------------------------*/
static void Test_PopulateInconsistentDBExcessCAI(void)
{
	CAI_ENTRY cai_entry;
	
	Test_PopulateConsistentDB();
	
	cai_entry.campaign_id 	 = 199;
	cai_entry.ad_id 	  	 = 299;
	cai_entry.ad_instance_id = 399;
	
	InsertCAI(&cai_entry);
}
/*---------------------------------------------------------------------------*/
static void Test_PopulateInconsistentDBExcessInstances(void)
{
	INSTANCE_ENTRY instance_entry;
	
	Test_PopulateConsistentDB();
	
	instance_entry.ad_instance_id	= 399;
	instance_entry.encoding_profile	= 1;
	instance_entry.ref_counter		= 1;
	
	InsertInstance(&instance_entry);	
}
/*---------------------------------------------------------------------------*/
static void Test_PopulateInconsistentDBExcessCamp(void)
{
	CMP_ENTRY cmp_entry;
	
	Test_PopulateConsistentDB();
	
	cmp_entry.campaign_id   = 199;
	cmp_entry.campaign_type = 1; /*substitution*/
	
	InsertCamp(&cmp_entry);
}
/*---------------------------------------------------------------------------*/
static void Test_PopulateInconsistentDBExcessAds(void)
{
	AD_ENTRY ad_entry;
	
	Test_PopulateConsistentDB();
	
	ad_entry.campaign_id = 199;
	ad_entry.ad_id		 = 299;
	
	InsertAd(&ad_entry);
}
/*---------------------------------------------------------------------------*/
static void Test_CheckDBIntegrityTrue(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CleanDB)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	bool is_valid;
	
	status = ATMLIB_MPL_CAT_CheckDbIntegrity(&is_valid);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	CU_ASSERT(is_valid == true);
	
}
/*---------------------------------------------------------------------------*/
static void Test_CheckDBIntegrityFalse(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CleanDB)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	bool is_valid;
	
	status = ATMLIB_MPL_CAT_CheckDbIntegrity(&is_valid);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	CU_ASSERT(is_valid == false);
	
	/*since file is invalid - delete it*/
	status = DeleteInvalidFile();
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void InsertCAI(CAI_ENTRY *cai_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InsertCAI)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, &ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, cai_entry->campaign_id);		
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, cai_entry->ad_id);				
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, cai_entry->ad_instance_id);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, false);		
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, 
								   ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void InsertCamp(CMP_ENTRY *cmp_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InsertCAI)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, cmp_entry->campaign_id);			
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION, 1);							
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE, cmp_entry->campaign_type);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_ROTATION_METHOD, 0);					
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME, 1234);						
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME, 5678);						
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS, 10);				
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 0);			
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE, 1111);			
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID, 0);				
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING, 0);						
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP, 0);					
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, 0);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, false);					
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
								   ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);	
}
/*---------------------------------------------------------------------------*/
static void InsertInstance(INSTANCE_ENTRY *instance_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InsertInstance)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, instance_entry->ad_instance_id);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, instance_entry->encoding_profile);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, instance_entry->ref_counter);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, 0U);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void InsertAd(AD_ENTRY *ad_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InsertAd)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, ad_entry->campaign_id);			
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, ad_entry->ad_id);					
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetChar(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, 0);				
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, 0);		
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetShort(ValueList,E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 0);	
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, 1234);				
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetBool(ValueList, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, false);			
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
								   ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistFree(ValueList);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);								
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DeleteInvalidFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(DeleteInvalidFile)
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CAT_CloseDbFile();	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_DeleteDbFile();	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_OpenDbFile();	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	return status;
}

