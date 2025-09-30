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

/* project include files */
#include "Basic.h"

#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_common.h"
#include "atmlib_mpl_report.h"
#include "atmlib_mpl_ca_data.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID


#define API_TEST_1			"[22.1] Test Different ATM public APIs"	


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*MPL Report*/
bool UAM_API_Init_Error = false;
bool UAM_API_Term_Error = false;
bool UAM_API_ParamDataCreate_Error = false;
bool UAM_API_SetIntegerDescriptor_Error = false;
bool UAM_API_ParamDataProcessEvent_Error = false;
bool UAM_API_ParamData_Destroy_Error = false;
uint8_t UAM_API_SetIntegerDescriptor_ErrorAfter = 0;

/*MPL CA*/
bool VGC_API_Init_Error = false;
bool VGC_API_Term_Error = false;
bool VGC_API_Cache_CreateObject_Error = false;
bool VGC_API_Cache_SetItem_Error = false;
bool VGC_API_Cache_SetClientNotify_Error = false;
bool VGC_API_Cache_DestroyObject_Error = false;

uint8_t VGC_API_Cache_CreateObject_ErrorAfter = 0;
uint8_t VGC_API_Cache_SetItem_ErrorAfter = 0;
uint8_t VGC_API_Cache_SetClientNotify_ErrorAfter = 0;
uint8_t VGC_API_Cache_DestroyObject_ErrorAfter = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);
static void CallMplReportApis(void);
static void CallMplCAApis(void);

static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);




/*****************************************************************************\
  \Constants
\*****************************************************************************/


static CU_TestInfo TestsArray_APIs[] = {
	{ "[3.0] MPL Report APIs",		CallMplReportApis},
	{ "[3.0] MPL CA APIs",			CallMplCAApis},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { API_TEST_1,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_APIs},
    CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
 API_TEST_1,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Api(void)
{
	CU_register_suites(SuitesArray); 
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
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
static void CallMplReportApis(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO asset_info;
	ATMLIB_MPL_REPORT_SESSION_EVENT_INFO sessionReport;

	status = ATMLIB_MPL_REPORT_Term();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	status = ATMLIB_MPL_REPORT_Init();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_OK);
	
	status = ATMLIB_MPL_REPORT_Init();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	
	status = ATMLIB_MPL_REPORT_Term();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_OK);
	
	UAM_API_Init_Error = true;
	status = ATMLIB_MPL_REPORT_Init();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_Init_Error = false;
	
	status = ATMLIB_MPL_REPORT_Init();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_OK);
	
	UAM_API_Term_Error = true;
	status = ATMLIB_MPL_REPORT_Term();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_Term_Error = false;
	
	status = ATMLIB_MPL_REPORT_Term();
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_OK);
	
	status = ATMLIB_MPL_REPORT_NotifyAssetState(NULL);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	asset_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_START;
	asset_info.assetType = ATM_COMMON_ASSET_TYPE_SA;
	
	UAM_API_ParamDataCreate_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_ParamDataCreate_Error = false;

	UAM_API_SetIntegerDescriptor_Error = true;
	UAM_API_SetIntegerDescriptor_ErrorAfter = 0;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	UAM_API_SetIntegerDescriptor_ErrorAfter = 1;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);

	UAM_API_SetIntegerDescriptor_ErrorAfter = 2;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);

	UAM_API_SetIntegerDescriptor_ErrorAfter = 3;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);

	UAM_API_SetIntegerDescriptor_ErrorAfter = 4;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);

	UAM_API_SetIntegerDescriptor_ErrorAfter = 5;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_SetIntegerDescriptor_Error = false;
	
	UAM_API_ParamDataProcessEvent_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamDataProcessEvent_Error = false;
	
	UAM_API_ParamData_Destroy_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamData_Destroy_Error = false;	
	
	asset_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED;
	
	UAM_API_ParamDataCreate_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_ParamDataCreate_Error = false;	
	
	UAM_API_SetIntegerDescriptor_Error = true;
	UAM_API_SetIntegerDescriptor_ErrorAfter = 0;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	UAM_API_SetIntegerDescriptor_ErrorAfter = 1;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	asset_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN;
	
	UAM_API_SetIntegerDescriptor_ErrorAfter = 0;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	UAM_API_SetIntegerDescriptor_ErrorAfter = 1;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);

	UAM_API_SetIntegerDescriptor_ErrorAfter = 2;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_SetIntegerDescriptor_Error = false;
	
	UAM_API_ParamDataProcessEvent_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamDataProcessEvent_Error = false;
	
	UAM_API_ParamData_Destroy_Error = true;
	status = ATMLIB_MPL_REPORT_NotifyAssetState(&asset_info);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamData_Destroy_Error = false;	

	status = ATMLIB_MPL_REPORT_SessionEvent(NULL);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	
	sessionReport.sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START;
	
	UAM_API_ParamDataCreate_Error = true;
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_ParamDataCreate_Error = false;	
	
	sessionReport.sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP;
	
	UAM_API_ParamDataCreate_Error = true;
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_ParamDataCreate_Error = false;	

	UAM_API_SetIntegerDescriptor_Error = true;
	UAM_API_SetIntegerDescriptor_ErrorAfter = 0;
	UAM_API_ParamData_Destroy_Error = true;
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);
	UAM_API_SetIntegerDescriptor_Error = false;	
	UAM_API_ParamData_Destroy_Error = false;
	
	UAM_API_ParamDataProcessEvent_Error = true;
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamDataProcessEvent_Error = false;
	
	UAM_API_ParamData_Destroy_Error = true;
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);
	CU_ASSERT(status == ATMLIB_MPL_REPORT_STATUS_ERROR);	
	UAM_API_ParamData_Destroy_Error = false;		
}

/*---------------------------------------------------------------------------*/
static void CallMplCAApis(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint32_t region_bits = 0;
	
	VGC_API_Init_Error = true;
	status = ATMLIB_MPL_CA_DATA_Init();
	CU_ASSERT(status == ATM_STATUS_ERROR);
	VGC_API_Init_Error = false;
	
	VGC_API_Term_Error = true;
	status = ATMLIB_MPL_CA_DATA_Term();
	CU_ASSERT(status == ATM_STATUS_ERROR);
	VGC_API_Term_Error = false;	
	
	VGC_API_Cache_CreateObject_Error = true;
	VGC_API_Cache_CreateObject_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_Register();
	CU_ASSERT(status == ATM_STATUS_ERROR);
	
	VGC_API_Cache_CreateObject_ErrorAfter = 1;
	status = ATMLIB_MPL_CA_DATA_Register();
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	
	VGC_API_Cache_CreateObject_ErrorAfter = 2;
	status = ATMLIB_MPL_CA_DATA_Register();
	CU_ASSERT(status == ATM_STATUS_ERROR);		
	VGC_API_Cache_CreateObject_Error = false;
	
	VGC_API_Cache_SetClientNotify_Error = true;
	VGC_API_Cache_SetClientNotify_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_Register();
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	VGC_API_Cache_SetClientNotify_Error = false;
	
	VGC_API_Cache_SetItem_Error = true;
	VGC_API_Cache_SetItem_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_Register();
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	VGC_API_Cache_SetItem_Error = false;	
	
	status = ATMLIB_MPL_CA_DATA_RegisterCallback(NULL);
	CU_ASSERT(status == ATM_STATUS_ERROR);	

	VGC_API_Cache_SetClientNotify_Error = true;
	VGC_API_Cache_SetClientNotify_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_RegisterCallback(CallbackGetCaDataChangedNotify);
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	
	VGC_API_Cache_SetClientNotify_ErrorAfter = 1;
	status = ATMLIB_MPL_CA_DATA_RegisterCallback(CallbackGetCaDataChangedNotify);
	CU_ASSERT(status == ATM_STATUS_ERROR);		
	VGC_API_Cache_SetClientNotify_Error = false;	
	
	VGC_API_Cache_SetClientNotify_Error = true;
	VGC_API_Cache_SetClientNotify_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_Unregister();
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	
	VGC_API_Cache_SetClientNotify_ErrorAfter = 1;
	status = ATMLIB_MPL_CA_DATA_Unregister();
	CU_ASSERT(status == ATM_STATUS_ERROR);			
	VGC_API_Cache_SetClientNotify_Error = false;	

	VGC_API_Cache_DestroyObject_Error = true;
	VGC_API_Cache_DestroyObject_ErrorAfter = 0;
	status = ATMLIB_MPL_CA_DATA_Unregister();
	CU_ASSERT(status == ATM_STATUS_ERROR);	
	
	VGC_API_Cache_DestroyObject_ErrorAfter = 1;
	status = ATMLIB_MPL_CA_DATA_Unregister();
	CU_ASSERT(status == ATM_STATUS_ERROR);		
	
	VGC_API_Cache_DestroyObject_ErrorAfter = 2;
	status = ATMLIB_MPL_CA_DATA_Unregister();
	CU_ASSERT(status == ATM_STATUS_ERROR);		
	VGC_API_Cache_DestroyObject_Error = false;	


}

/*---------------------------------------------------------------------------*/
static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
{
	return;
}