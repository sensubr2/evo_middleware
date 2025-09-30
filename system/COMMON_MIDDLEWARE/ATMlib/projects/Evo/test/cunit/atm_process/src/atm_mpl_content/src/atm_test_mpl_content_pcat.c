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
#include "atm_test_mpl_content_common.h"
#include "atm_test_input_pcat.h"
#include "pcat_cat.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CONTENT_PCAT_TEST_1	"[3.2.1] Init "						
#define MPL_CONTENT_PCAT_TEST_2	"[3.2.2] Sync stored content"					
#define MPL_CONTENT_PCAT_TEST_3	"[3.2.3] Get ad info"	
#define MPL_CONTENT_PCAT_TEST_4	"[3.2.4] Test deletion of assets"		
#define MPL_CONTENT_PCAT_TEST_5	"[3.2.6] Term"		


#define NUM_AVAIL_ASSETS_SYNC	 55U
#define NUM_UNAVAIL_ASSETS_T1	 18U 
#define NUM_UNAVAIL_ASSETS_T2	 12U 
#define NUM_NON_KEEP_ASSETS_SYNC 14U
#define TOTAL_NUM_ASSETS_SYNC	((NUM_AVAIL_ASSETS_SYNC+NUM_UNAVAIL_ASSETS_T1+NUM_UNAVAIL_ASSETS_T2+NUM_NON_KEEP_ASSETS_SYNC))

#define START_UNAVAILABLE_ASSETS_1	(NUM_AVAIL_ASSETS_SYNC)
#define START_UNAVAILABLE_ASSETS_2	((NUM_AVAIL_ASSETS_SYNC)+(NUM_UNAVAIL_ASSETS_T1))
#define START_NON_KEEP_ASSETS		((NUM_AVAIL_ASSETS_SYNC)+(NUM_UNAVAIL_ASSETS_T1)+(NUM_UNAVAIL_ASSETS_T2))
			
#define AD_INSTANCE_ID_KEEP	1U
#define AD_INSTANCE_ID_UNKEEP	2U
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);

void Test_Init(void);
void Test_InsertEntriesInPCATForSync(void);
void Test_SyncGetStoredContent(void);
void Test_RemoveAllEntriesFromPCAT(void);
void Test_InsertEntriesInPCATForGetInfo(void);
void Test_GetAdInfoByInstanceID(void);
void Test_InsertEntriesInPCATForDeleteAsset(void);
void Test_DeleteAsset(void);
void Test_TermMPLContent(void);

extern void ATM_DEBUG_Term(void);
extern void ATM_DEBUG_Init(void);
/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_InitAndRegister[] = {
	{ "[1] Init MPL PCAT content",			Test_Init },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SyncGetStoredContent[] = {
	{ "[1] Insert entries in PCAT",					Test_InsertEntriesInPCATForSync },
	{ "[2] Call SyncGetStoredContent",			    Test_SyncGetStoredContent },
	{ "[3] Delete entries in PCAT",				    Test_RemoveAllEntriesFromPCAT },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_GetAdInfoByInstanceID[] = {
	{ "[1] Insert entries in PCAT",					Test_InsertEntriesInPCATForGetInfo },
	{ "[2] Call GetAdInfoByInstanceID",			    Test_GetAdInfoByInstanceID },
	{ "[3] Delete entries in PCAT",				    Test_RemoveAllEntriesFromPCAT },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteAsset[] = {
	{ "[1] Insert entries in PCAT",					Test_InsertEntriesInPCATForDeleteAsset },
	{ "[2] Call DeleteAsset",			    		Test_DeleteAsset },
	{ "[3] Delete entries in PCAT",				    Test_RemoveAllEntriesFromPCAT },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Term[] = {
	{ "[1] Term MPL PCAT content",					Test_TermMPLContent },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { MPL_CONTENT_PCAT_TEST_1, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_InitAndRegister},
  { MPL_CONTENT_PCAT_TEST_2, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_SyncGetStoredContent},
  { MPL_CONTENT_PCAT_TEST_3, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_GetAdInfoByInstanceID},
  { MPL_CONTENT_PCAT_TEST_4, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_DeleteAsset},
  { MPL_CONTENT_PCAT_TEST_5, Init_PrintTestName,	 ATM_TEST_NULL, TestsArray_Term},
  CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 MPL_CONTENT_PCAT_TEST_1,
 MPL_CONTENT_PCAT_TEST_2,
 MPL_CONTENT_PCAT_TEST_3,
 MPL_CONTENT_PCAT_TEST_4,
 MPL_CONTENT_PCAT_TEST_5,
 NULL
};

PCAT_ENTRY pcat_entry_keep;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_MPL_TEST_AddSuite_MplContent_PCAT(void)
{
	CU_register_suites(SuitesArray); 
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
void Test_Init(void)
{
	SYSTEM_STATUS status;
	
	ATM_DEBUG_Init();
	
	status = ATMLIB_MPL_CONTENT_PCAT_Init();
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	

	ATM_TEST_INPUT_PCAT_Init();
}
/*---------------------------------------------------------------------------*/
void Test_InsertEntriesInPCATForSync(void)
{
	PCAT_ENTRY pcat_entry;
	uint32_t i ;
	
	for (i=1; i<=TOTAL_NUM_ASSETS_SYNC; i++)
	{
		pcat_entry.ad_instance_id = i;
			
		/*1-60: available assets*/
		if ((i>=1) && (i<=NUM_AVAIL_ASSETS_SYNC))
		{
			pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL; 
			pcat_entry.record_status  = PCAT_CAT_RECORD_STATUS_ENDED;
			pcat_entry.keep_status	  = true;		
		}
		
		/*61-80: unavailable assets - type 1*/
		if ((i>START_UNAVAILABLE_ASSETS_1) && (i<=START_UNAVAILABLE_ASSETS_2))
		{
			pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_NO_CONTENT; 
			pcat_entry.record_status  = PCAT_CAT_RECORD_STATUS_TO_RECORD;
			pcat_entry.keep_status	  = true;		
		}
		
		/*81-100: unavailable assets - type 2*/
		if ((i>START_UNAVAILABLE_ASSETS_2) && (i<=START_NON_KEEP_ASSETS))
		{
			pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_PARTIAL;
			pcat_entry.record_status  = PCAT_CAT_RECORD_STATUS_RECORDING;
			pcat_entry.keep_status	  = true;		
		}
		
		/*101-120: non keep assets*/
		if ((i>START_NON_KEEP_ASSETS) && (i<=TOTAL_NUM_ASSETS_SYNC))
		{
			pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;
			pcat_entry.record_status  = PCAT_CAT_RECORD_STATUS_ENDED;
			pcat_entry.keep_status	  = false;		
		}
		
		ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
	}
}

/*---------------------------------------------------------------------------*/
void Test_SyncGetStoredContent(void)
{		
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_SyncGetStoredContent)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	ATMLIB_CONTENT_ASSET_INFO asset_info;
	uint32_t available_assets_counter = 0U;
	uint32_t unavailable_assets_counter = 0U;
		
	status = ATMLIB_MPL_CONTENT_SyncStart();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);

	while (status != ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST)
	{
		status = ATMLIB_MPL_CONTENT_SyncGetStoredContent(&asset_info);
		CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
		
		if (status != ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST)
		{
			switch(asset_info.asset_status)
			{
			case E_CONTENT_ASSET_STATUS_AVAILABLE:
				available_assets_counter++;
				break;
			
			case E_CONTENT_ASSET_STATUS_UNAVAILABLE:
				unavailable_assets_counter++;
				break;
			
			default:
				break;
			}
		}	
	} /*while loop*/
	
	ATM_TEST_LOG_REPORT_1("Available assets:[%d]", available_assets_counter);
	ATM_TEST_LOG_REPORT_1("Unavailable assets:[%d]", unavailable_assets_counter);
	
	CU_ASSERT_EQUAL(available_assets_counter, NUM_AVAIL_ASSETS_SYNC);
	CU_ASSERT_EQUAL(unavailable_assets_counter, NUM_UNAVAIL_ASSETS_T1+NUM_UNAVAIL_ASSETS_T2);

}
/*---------------------------------------------------------------------------*/
void Test_RemoveAllEntriesFromPCAT(void)
{
	ATM_TEST_INPUT_PCAT_DeleteAllEntries();
}
/*---------------------------------------------------------------------------*/
void Test_InsertEntriesInPCATForGetInfo(void)
{
	PCAT_ENTRY pcat_entry;
	
	/*insert good pcat entry*/
	pcat_entry_keep.ad_instance_id = AD_INSTANCE_ID_KEEP; 
	pcat_entry_keep.duration       = 3000; /*3 minutes*/
	pcat_entry_keep.in_pts		   = 100; 		
	pcat_entry_keep.out_pts 	   = 271000;
	pcat_entry_keep.keep_status    = true;	
	
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry_keep);
	
	/*insert 'deleted' pcat entry*/
	pcat_entry.ad_instance_id = AD_INSTANCE_ID_UNKEEP; 
	pcat_entry.duration       = 6000; 
	pcat_entry.in_pts		  = 200; 		
	pcat_entry.out_pts		  = 271000;
	pcat_entry.keep_status    = false;	
	
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);	
}
/*---------------------------------------------------------------------------*/
void Test_GetAdInfoByInstanceID(void)
{
	SYSTEM_STATUS status;
	AD_CONTENT_INFO	ad_info;

	/*Yonit TBD: large number for PTS!!! (for testing xi64)*/
	
	/*Get info for AD_INSTANCE_ID_KEEP*/	
	status = ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID (AD_INSTANCE_ID_KEEP, &ad_info);
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	CU_ASSERT_EQUAL(ad_info.nAdInstanceID, pcat_entry_keep.ad_instance_id);
	CU_ASSERT_EQUAL(ad_info.nDuration,     pcat_entry_keep.duration);  
	CU_ASSERT_EQUAL(ad_info.nInPts,        pcat_entry_keep.in_pts);
	CU_ASSERT_EQUAL(ad_info.nOutPts,       pcat_entry_keep.out_pts);
		
	/*Get info for AD_INSTANCE_ID_UNKEEP*/
	status = ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID (AD_INSTANCE_ID_UNKEEP, &ad_info);
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND);

}
/*---------------------------------------------------------------------------*/
void Test_InsertEntriesInPCATForDeleteAsset(void)
{
	PCAT_ENTRY pcat_entry;
	
	pcat_entry.ad_instance_id = AD_INSTANCE_ID_KEEP; 
	pcat_entry.duration       = 6000; 
	pcat_entry.in_pts		  = 200; 		
	pcat_entry.out_pts		  = 271000;
	pcat_entry.keep_status    = true;	
	
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
}
/*---------------------------------------------------------------------------*/
void Test_DeleteAsset(void)
{

	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_DeleteAsset(AD_INSTANCE_ID_KEEP);
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	
	/*'delete' again - expected not to find this entry*/
	status = ATMLIB_MPL_CONTENT_DeleteAsset(AD_INSTANCE_ID_KEEP);
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND);

}
/*---------------------------------------------------------------------------*/
void Test_TermMPLContent(void)
{
	SYSTEM_STATUS status;

	ATM_TEST_INPUT_PCAT_Term();
	
	status = ATMLIB_MPL_CONTENT_PCAT_Term();
	CU_ASSERT_EQUAL(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	
	ATM_DEBUG_Term();
}
