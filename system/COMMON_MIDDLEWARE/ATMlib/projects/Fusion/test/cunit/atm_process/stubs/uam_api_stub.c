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

/* project include files */
#include "Basic.h"
#include <CUnit.h>
#include "atm_test_debug.h"
#include "uam_api.h"
#include "atmlib_mpl_report.h"
#include "atm_test_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Declare DPE Component id for debug logs */
ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ATMLIB_MPL_REPORT_ASSET_INFO report_asset_info;
static ATMLIB_MPL_REPORT_ASSET_INFO ad_info_ad_failed;
static ATMLIB_MPL_REPORT_SESSION_EVENT_INFO sessionReportInfo;
static uint32_t no_subst_reason = 0;
static uint8_t setIntegerDescriptorErrorCounter = 0;

extern bool UAM_API_Init_Error;
extern bool UAM_API_Term_Error;
extern bool UAM_API_ParamDataCreate_Error;
extern bool UAM_API_SetIntegerDescriptor_Error;
extern bool UAM_API_ParamDataProcessEvent_Error;
extern bool UAM_API_ParamData_Destroy_Error;

extern uint8_t UAM_API_SetIntegerDescriptor_ErrorAfter;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/
/** @brief 	Initialize the UAM_API interface

@retval #UAM_API_STATUS_OK the initialization was done successfully, or
@retval #UAM_API_STATUS_FAILURE if the initialization failed.	
*/
SYSTEM_STATUS UAM_API_Init(void)
{
	if (UAM_API_Init_Error == true)
		return UAM_API_STATUS_FAILURE;
	return UAM_API_STATUS_OK;
}

/*===========================================================================*/
/** @brief 	Terminate the the UAM_API interface
@retval #UAM_API_STATUS_OK
*/
SYSTEM_STATUS UAM_API_Term(void)
{
	if (UAM_API_Term_Error == true)
		return UAM_API_STATUS_FAILURE;
	return UAM_API_STATUS_OK;
}
/*===========================================================================*/
/**  @brief Create Generic parameters data.
*
*  @param[in]	eventType	The type of the Application event
*  @param[out]  pHandle		returned paramData handle
*
*  @retval #UAM_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE eventType,
									  UAM_API_PARAM_DATA_HANDLE *pHandle)
{
	if (UAM_API_ParamDataCreate_Error == true)
		return UAM_API_STATUS_FAILURE;
	
	if (UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_START == eventType)
	{
		*pHandle = E_ATM_COMMON_VIEWING_EVENT_TYPE_START;
	}
	else if (UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_STOP == eventType)
	{
		*pHandle = E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP;
	}
	else if (UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_SPEED_CHANGE == eventType)
	{
		*pHandle = E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE;
	}
	else
	{
		*pHandle = eventType;
	}


	
	return UAM_API_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Set integer descriptor in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] descName	                The Parameters name
*  @param[in] descData	                The Parameters data

*
*  @retval #UAM_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_SetIntegerDescriptor(UAM_API_PARAM_DATA_HANDLE handle,
										   UAM_API_DESCRIPTOR_NAME descName,
										   uint32_t descData)
{
	if (( UAM_API_SetIntegerDescriptor_Error == true) && (setIntegerDescriptorErrorCounter == UAM_API_SetIntegerDescriptor_ErrorAfter))
	{
		setIntegerDescriptorErrorCounter = 0;
		return UAM_API_STATUS_FAILURE;
	}
	else if ( UAM_API_SetIntegerDescriptor_Error == true) 
	{
		setIntegerDescriptorErrorCounter++;
	}
	
	if (handle == UAM_API_EVENT_TYPE_NDS_DYNAMIC_NO_SUBS)
	{
		switch(descName)
		{
			case UAM_API_DESC_AVAIL_ID:
				ad_info_ad_failed.nAvailID = descData;
				break;

			case UAM_API_DESC_NDS_DYNAMIC_NO_SUBS_REASON:
				no_subst_reason = descData;
				break;

			case UAM_API_DESC_CAMP_ID:
				ad_info_ad_failed.nCampaignID = descData;
				break;


			default:
				break;
		}
	}
	else if ( (handle == UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_CREATE) ||
			  (handle == UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_DESTROY) )
	{
		switch(descName)
		{
			case UAM_API_DESC_NDS_DYNAMIC_SESSION_TYPE:
				sessionReportInfo.sessionType = descData;
				break;	
			default:
				break;
		}
	}
	else
	{
		switch(descName)
		{
			/* Asset Type: Main/SA */
			case UAM_API_DESC_NDS_DYNAMIC_ENTRY_TYPE:
				report_asset_info.assetType = descData;
				break;
			/* Session Type: Live/Playback */
			case UAM_API_DESC_NDS_DYNAMIC_SESSION_TYPE:
				report_asset_info.reportSessionType = descData;
				break;
			case UAM_API_DESC_AVAIL_ID:
				report_asset_info.nAvailID = descData;
				break;
			case UAM_API_DESC_CAMP_ID:
				report_asset_info.nCampaignID = descData;
				break;
			case UAM_API_DESC_UPID:
				report_asset_info.nAdInstanceID = descData;
				break;
			case UAM_API_DESC_SA_START_OFFSET:
				report_asset_info.nAssetStartOffset = descData;
				break;	
			default:
				break;
		}
	} 


	return UAM_API_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Set short descriptor in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] descName	                The Parameters name
*  @param[in] descData	                The Parameters data

*
*  @retval #UAM_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_SetShortDescriptor(UAM_API_PARAM_DATA_HANDLE handle,
										 UAM_API_DESCRIPTOR_NAME descName,
										 uint16_t descData)

{
    if (descName == UAM_API_DESC_NDS_DYNAMIC_OPERATOR_SIGNALING){
        report_asset_info.nOperatorSignaling = descData;
    }
	return UAM_API_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Set char descriptor in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] descName	                The Parameters name
*  @param[in] descData	                The Parameters data

*
*  @retval #UAM_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_SetCharDescriptor(UAM_API_PARAM_DATA_HANDLE handle,
										 UAM_API_DESCRIPTOR_NAME descName,
										 uint8_t descData)
{
	return UAM_API_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Set string descriptor in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] descName	                The Parameters name
*  @param[in] stringLen                 Length of string (up to 255) 
*  @param[in] descData	                The Parameters data
*
*  @retval #UAM_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_SetStringDescriptor(UAM_API_PARAM_DATA_HANDLE handle,
										  UAM_API_DESCRIPTOR_NAME descName,
										  uint16_t  stringLen,
										  const uint8_t *descData)
{
	return UAM_API_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Request to process UAM API events.
*
*  @param[in] sourceHandle The paramData handle containing the parameters for processing the event
*
*  @retval #UAM_API_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS UAM_API_ParamDataProcessEvent(UAM_API_PARAM_DATA_HANDLE sourceHandle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(UAM_API_ParamDataProcessEvent)
	SYSTEM_STATUS stat = UAM_API_STATUS_OK;
    
    ATM_TEST_LOG_REPORT_0("Enter");
	
	if (UAM_API_ParamDataProcessEvent_Error == true)
		return UAM_API_STATUS_FAILURE;
		
	if (sourceHandle == UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_CREATE)
	{
		sessionReportInfo.sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START;
		stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
			ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
			(void*)&sessionReportInfo, sizeof(sessionReportInfo));
            ATM_TEST_LOG_REPORT_0("Post E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START");
	}
	else if (sourceHandle == UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_DESTROY)
	{
		sessionReportInfo.sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP;
		stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
			ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
			(void*)&sessionReportInfo, sizeof(sessionReportInfo));
            ATM_TEST_LOG_REPORT_0("Post E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP");
	}
	else if (sourceHandle != UAM_API_EVENT_TYPE_NDS_DYNAMIC_NO_SUBS)
	{
		report_asset_info.viewingEventType = sourceHandle;
		stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
			ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
			(void*)&report_asset_info, sizeof(report_asset_info));
            ATM_TEST_LOG_REPORT_1("Post sourceHandle:%u",sourceHandle);                
	}
	else
	{
	    if (no_subst_reason == UAM_API_DYNAMIC_NO_SUBS_REASON_LIVE_CAMPAIGN)
		{
			ad_info_ad_failed.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN;
			stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
				ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
				(void*)&ad_info_ad_failed, sizeof(ad_info_ad_failed));
            ATM_TEST_LOG_REPORT_0("Post UAM_API_DYNAMIC_NO_SUBS_REASON_LIVE_CAMPAIGN");            
		}
        else if (no_subst_reason == UAM_API_DYNAMIC_NO_SUBS_REASON_INACTIVITY_PERIOD_CAPPING)
        {
            ad_info_ad_failed.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED;
            stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
                                                    ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
                                                    (void*)&ad_info_ad_failed, sizeof(ad_info_ad_failed));
            ATM_TEST_LOG_REPORT_0("Post E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED");                           
       }
        ATM_TEST_LOG_REPORT_1("notified UAM report with viewing event type %d", ad_info_ad_failed.viewingEventType);
	}
	
	if (SYSTEM_STATUS_IS_OK(stat)) {
		ATM_TEST_LOG_REPORT_1("notified UAM report with handle %d", sourceHandle);
		stat = UAM_API_STATUS_OK;
	}
	else {
		ATM_TEST_LOG_ERROR_1("ASSERT: ATM_TEST_SYSTEMITC_API_PostEvent failed; sourceHandle: %d ", sourceHandle);
	}
	return stat;
}

/*===========================================================================*/
/**  @brief Destroy parameters data
*
*  @param[in] paramDataHandle			The paramData handle
*
*  @retval #UAM_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS UAM_API_ParamData_Destroy(UAM_API_PARAM_DATA_HANDLE paramDataHandle)
{	
	/*maybe memset ad_info_ad_failed and report_asset_info here??*/
	if (UAM_API_ParamData_Destroy_Error == true)
		return UAM_API_STATUS_FAILURE;	
	return UAM_API_STATUS_OK;
}
/*===========================================================================*/
/*===========================================================================*/
/** @brief used by an external component to report an event to the UAM Engine
*
* @param[in] reporting_comp - type of reporting component
* @param[in] eventType - type of the event
* @param[in] payload_length - The event payload length (in bytes). 
* @param[in] event_payload - Pointer to the payload data

* The payload data should contain one or more of the descriptors
* specified STBD-ICD-1398 in Section 4.2. 
* The payload data is built in a descriptors-based format.
* See AMS_API_PARAM_NAME.
* +---------------------------------+...+-------------------------------------+
* | descriptor 1                    |   |descriptor N                         |
* +--------+--------+---------------+...+--------+--------+-------------------+
* | name1  | len1   | data1......   |   | nameN  | lenN   | dataN ......      |
* +--------+--------+---------------+...+--------+--------+-------------------+
* | 1 byte | 2 byte | len1 bytes    |   | 1 byte | 2 byte | lenN bytes        |
* +--------+--------+---------------+...+--------+--------+-------------------+
* |                      payload_length bytes                                 |
* +---------------------------------+...+-------------------------------------+

* @return UAM_STATUS_OK if completed successfully, or an error otherwise
*
* @see 
*/
/** @cond INTERNAL_API */


SYSTEM_STATUS UAM_API_Event(UAM_API_REPORTING_COMP		reporting_comp,
							UAM_API_EVENT_TYPE			event_type,
							unsigned short				payload_length,
							unsigned char				*event_payload)
{
	return UAM_API_STATUS_OK;
}

/*===========================================================================*/
/**  @brief set service key from systemlocator
*
*  @param[in] paramDataHandle                The paramData handle
*  @praram[in]source_locator                     Source Locator of the Adsmart service
*
*  @retval #UAM_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/

 SYSTEM_STATUS UAM_SetServiceKeyFromSystemLocator(UAM_API_PARAM_DATA_HANDLE paramDataHandle, SYSTEMLOCATOR_Handle source_locator)
{
     return UAM_API_STATUS_OK;

}
			

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

