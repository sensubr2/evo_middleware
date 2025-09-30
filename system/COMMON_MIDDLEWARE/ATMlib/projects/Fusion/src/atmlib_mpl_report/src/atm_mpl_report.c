/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 

/* project include files */
#include "atmlib_mpl_report.h"
#include "uam_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool	IsAtmMplReportInit = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsAtmMplReportInit, false, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	status = UAM_API_Init();
	ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	IsAtmMplReportInit = true;
	status = ATMLIB_MPL_REPORT_STATUS_OK;
	
	ATM_EXIT_POINT
	return(status);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Term)
	SYSTEM_STATUS status=ATMLIB_MPL_REPORT_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsAtmMplReportInit, true, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
	
	status = UAM_API_Term();
	ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
	IsAtmMplReportInit = false;
	status = ATMLIB_MPL_REPORT_STATUS_OK;
	
	ATM_EXIT_POINT
	return(status);
	
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_NotifyAssetState(const ATMLIB_MPL_REPORT_ASSET_INFO* asset_info)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_NotifyAssetState)
	SYSTEM_STATUS status=ATMLIB_MPL_REPORT_STATUS_OK;
	SYSTEM_STATUS temp_status=ATMLIB_MPL_REPORT_STATUS_OK;
	UAM_API_PARAM_DATA_HANDLE pHandle=UAM_API_PARAM_DATA_HANDLE_ILLEGAL;
	bool is_uam_param_created=false;
	
	ATM_XERR_CHECK_RAISE(asset_info!=NULL, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_2("Viewing Report. Event=%d , Asset=%d",asset_info->viewingEventType, asset_info->assetType);

	switch(asset_info->viewingEventType) {



		case E_ATM_COMMON_VIEWING_EVENT_TYPE_START:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION:

			/* Create AMS (UAM) Event Type handle: Start/Stop/"Speed Change" */
			if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START)
			{
				status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_START, &pHandle);
			}
			else if ( (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP) ||
	  				  (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION) ) /* EXCEPTION Event is reported as STOP to UAM */
			{
				status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_STOP, &pHandle);
			}
			else
			{
				status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_SPEED_CHANGE, &pHandle);
			}
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			is_uam_param_created=true;


			if (asset_info->assetType == ATM_COMMON_ASSET_TYPE_SA)
			{
			    if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START)
			    {
			       ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(asset_info->nAvailID,asset_info->nAdInstanceID,1);
				}
				/* SA info only ,*/
				ATM_LOG_LOW_REPORT_5("nAvailID=%u nCampaignID=%u nAdInstanceID=%u nAssetStartOffset=%d src loca=%d",
					asset_info->nAvailID,
					asset_info->nCampaignID,
					asset_info->nAdInstanceID,
					asset_info->nAssetStartOffset,
					asset_info->nSourceLocator); /*  nSourceLocator is reporting the source locator of the Adsmart service */
				
				ATM_LOG_MIL_DYNAMIC_REPORT_EVENT(0, asset_info->nAdInstanceID, UAM_API_EVENT_TYPE_AD_START, asset_info->nAdStartOffset, asset_info->nSpeed);

				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_AVAIL_ID, asset_info->nAvailID);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
				
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_CAMP_ID, asset_info->nCampaignID);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
				
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_UPID, asset_info->nAdInstanceID);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
				
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_SA_START_OFFSET, (uint32_t)asset_info->nAssetStartOffset);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

                status=UAM_API_SetShortDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_OPERATOR_SIGNALING, (uint32_t)asset_info->nOperatorSignaling);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);


			}

			
			/* Asset Type: Main/SA */
			status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_ENTRY_TYPE, (uint32_t)asset_info->assetType);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

			/*  Session Type: Live/Playback */
			status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_SESSION_TYPE, (uint32_t)asset_info->reportSessionType);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

			/* reporting the service key of the Adsmart service */
			if(asset_info->assetType == ATM_COMMON_ASSET_TYPE_SA)
			{
				status=UAM_SetServiceKeyFromSystemLocator(pHandle,asset_info->nSourceLocator);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			}
			
			status=UAM_API_ParamDataProcessEvent(pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			
			status=UAM_API_ParamData_Destroy(pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			is_uam_param_created=false;
			
			break;


		case E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED:

			ATM_LOG_LOW_REPORT_1("nAvailID=%u",
				asset_info->nAvailID);
			ATM_LOG_MIL_DYNAMIC_REPORT_EVENT(0, 0, UAM_API_EVENT_TYPE_NDS_DYNAMIC_NO_SUBS, 0, 0);

			status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_NO_SUBS, &pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			is_uam_param_created=true;
			
			if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED)
			{
				ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(asset_info->nAvailID,asset_info->nAdInstanceID,0);
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_NO_SUBS_REASON, (uint32_t)UAM_API_DYNAMIC_NO_SUBS_REASON_GENERAL_FAILURE);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			}
			else if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN)
			{
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_NO_SUBS_REASON, (uint32_t)UAM_API_DYNAMIC_NO_SUBS_REASON_LIVE_CAMPAIGN); 
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_CAMP_ID, asset_info->nCampaignID);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			}
            else if (E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED == asset_info->viewingEventType)
            {
				ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(asset_info->nAvailID,asset_info->nAdInstanceID,0);
				status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_NO_SUBS_REASON, (uint32_t)UAM_API_DYNAMIC_NO_SUBS_REASON_INACTIVITY_PERIOD_CAPPING);
				ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
            }
            else
            {
                ATM_LOG_LOW_REPORT_0("Make MISRA happy.");
                status = ATMLIB_MPL_REPORT_STATUS_OK;
            }
            
				
			status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_AVAIL_ID, asset_info->nAvailID);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

            /* reporting the service key of the Adsmart Service */
			status=UAM_SetServiceKeyFromSystemLocator(pHandle,asset_info->nSourceLocator);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
										 
			status=UAM_API_ParamDataProcessEvent(pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			
			status=UAM_API_ParamData_Destroy(pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			is_uam_param_created=false;

			break;

		default:
			
			break;
	}

	ATM_EXIT_POINT
	
	if (is_uam_param_created) 
	{
		temp_status=UAM_API_ParamData_Destroy(pHandle);
		ATM_XDEBUG_CHECK_P(temp_status, UAM_API_STATUS_OK);
		
	}
	return(status);

}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_SessionEvent(const ATMLIB_MPL_REPORT_SESSION_EVENT_INFO* sessionReport)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_SessionEvent)
	SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;
	SYSTEM_STATUS temp_status=ATMLIB_MPL_REPORT_STATUS_OK;
	UAM_API_PARAM_DATA_HANDLE pHandle=UAM_API_PARAM_DATA_HANDLE_ILLEGAL;
	bool isUamReportPending = false;
	
	ATM_XERR_CHECK_RAISE(sessionReport!=NULL, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_3("Session Report[%d]. Event=%d , Type=%d",sessionReport->sessionHandle, sessionReport->sessionEventType, sessionReport->sessionType);

	switch(sessionReport->sessionEventType) {

		case E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START:
			status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_CREATE, &pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			isUamReportPending = true;
			break;

		case E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP:
			status=UAM_API_ParamDataCreate(UAM_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_DESTROY, &pHandle);
			ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
			isUamReportPending = true;
			break;

		default:
			ATM_LOG_WARNING_0("Wrong Session Event Type - Repoert Will Not Be Issued");
			break;
	}

	if (isUamReportPending == true)
	{
		/* Session Type: Live/Playback */
		status=UAM_API_SetIntegerDescriptor(pHandle,UAM_API_DESC_NDS_DYNAMIC_SESSION_TYPE, (uint32_t)sessionReport->sessionType);
		ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
		status=UAM_API_ParamDataProcessEvent(pHandle);
		ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
		status=UAM_API_ParamData_Destroy(pHandle);
		ATM_XERR_CHECK_RAISE_P(status, UAM_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
		isUamReportPending = false;
	}

	ATM_EXIT_POINT
	
	if (isUamReportPending == true) 
	{
		temp_status=UAM_API_ParamData_Destroy(pHandle);
		ATM_XDEBUG_CHECK_P(temp_status, UAM_API_STATUS_OK);
		
	}
	return(status);

}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/	

/*---------------------------------------------------------------------------*/





