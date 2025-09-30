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

#include "system_common.h"
#include "ars_api.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_srv_substitution.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#if !defined (ARS_COMP_ID)
#define ARS_COMP_ID     ((uint32_t)(117))  /*!< @brief ARS Component ID */
#endif

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool IsAtmMplReportInit = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************       API functions           ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Init)
    SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsAtmMplReportInit, false, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

    status = ARS_API_Init();
    ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

    IsAtmMplReportInit = true;
    status = ATMLIB_MPL_REPORT_STATUS_OK;

    ATM_EXIT_POINT
    return(status);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Term)
    SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsAtmMplReportInit, true, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

    status = ARS_API_Term();
    ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
    IsAtmMplReportInit = false;
    status = ATMLIB_MPL_REPORT_STATUS_OK;

    ATM_EXIT_POINT
    return(status);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_NotifyAssetState(const ATMLIB_MPL_REPORT_ASSET_INFO* asset_info)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_NotifyAssetState)
    SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;
    ARS_ATM_REPORT_ASSET_INFO sa_report = {0};
    ATM_COMMON_VIEWING_EVENT_TYPE failure_reason = E_ATM_COMMON_VIEWING_EVENT_TYPE_NONE;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
    char            buffer[50];
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

    ATM_XERR_CHECK_RAISE(asset_info!=NULL, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_2("Viewing Report. Event=%d , Asset=%d",asset_info->viewingEventType, asset_info->assetType);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_SRV_LDAI_Get_IsSubVerificationRequested())
    {
        /*Fill Common values for both MAIN and SA Assets*/
        msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_SUBSTITUTION;
        msg.info.ems_ad_info.asset_type = asset_info->assetType;
        msg.info.ems_ad_info.viewingEventType = asset_info->viewingEventType;
        msg.info.ems_ad_info.reportSessionType = asset_info->reportSessionType;
        sprintf(buffer,"MAIN_ASSET - Event[%d]",msg.info.ems_ad_info.viewingEventType);

        /*Fill the EMS structure with the values from asset_info*/
        if(asset_info->assetType == ATM_COMMON_ASSET_TYPE_SA)
        {
            msg.info.ems_ad_info.asset_type = asset_info->assetType;
            msg.info.ems_ad_info.viewingEventType = asset_info->viewingEventType;
            msg.info.ems_ad_info.nAvailID = asset_info->nAvailID;
            msg.info.ems_ad_info.nAdInstanceID = (unsigned long)asset_info->nAdInstanceID;
            msg.info.ems_ad_info.nCampaignID = asset_info->nCampaignID;
            msg.info.ems_ad_info.nSourceLocator = asset_info->nSourceLocator;
            msg.info.ems_ad_info.nAssetStartOffset = asset_info->nAssetStartOffset;
            sprintf(buffer,"SA_ASSET - upid[%lu],Event[%d]",msg.info.ems_ad_info.nAdInstanceID,msg.info.ems_ad_info.viewingEventType);
        }

        /*Send Notification to EMS for SA and MAIN ASSETS*/
        ATM_LOG_MIL_2("Sending Substitution info Message to EMS for %s,session type[%d]",buffer,
                                                                                         msg.info.ems_ad_info.reportSessionType);
        EMS_SRV_SendMessage(&msg);
    }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

    switch(asset_info->viewingEventType)
    {

        case E_ATM_COMMON_VIEWING_EVENT_TYPE_START:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION:

            if (asset_info->assetType == ATM_COMMON_ASSET_TYPE_SA)
            {
                if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START)
                {
                    ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(asset_info->nAvailID,asset_info->nAdInstanceID,1);

                    /* Fill the ARS structure with the values from asset_info */
                    sa_report.asset_type = asset_info->assetType;
                    sa_report.viewingEventType = asset_info->viewingEventType;
                    sa_report.nAvailID = asset_info->nAvailID;
                    sa_report.nAdInstanceID = asset_info->nAdInstanceID;
                    sa_report.nCampaignID = asset_info->nCampaignID;
                    sa_report.nSourceLocator = asset_info->nSourceLocator;
                    sa_report.nAssetStartOffset = asset_info->nAssetStartOffset;

                    status = ARS_API_NotifySuccessSA(&sa_report);
                    ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
                }
                /* SA info only ,*/
                ATM_LOG_MIL_5("nAvailID=%u nCampaignID=%u nAdInstanceID=%u nAssetStartOffset=%d src loca=%d",
                    asset_info->nAvailID,
                    asset_info->nCampaignID,
                    asset_info->nAdInstanceID,
                    asset_info->nAssetStartOffset,
                    asset_info->nSourceLocator); /*  nSourceLocator is reporting the source locator of the Adsmart service */
            }
            break;

        case E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN:
        case E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED:

            if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED)
            {
                failure_reason = E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED;

                /* Fill the ARS structure with the values from asset_info */
                sa_report.viewingEventType = asset_info->viewingEventType;
                sa_report.nAvailID = asset_info->nAvailID;
                sa_report.nSourceLocator = asset_info->nSourceLocator;
                sa_report.nAssetStartOffset = asset_info->nAssetStartOffset;

                status = ARS_API_NotifyFailedSA(&sa_report, ARS_API_DYNAMIC_NO_SUBS_REASON_GENERAL_FAILURE);
                ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
            }
            else if (asset_info->viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN)
            {
                failure_reason = E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN;
                status = ARS_API_NotifyFailedSA(&sa_report, ARS_API_DYNAMIC_NO_SUBS_REASON_LIVE_CAMPAIGN);
                ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
            }
            else if (E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED == asset_info->viewingEventType)
            {
                failure_reason = E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED;
                status = ARS_API_NotifyFailedSA(&sa_report, ARS_API_DYNAMIC_NO_SUBS_REASON_INACTIVITY_PERIOD_CAPPING);
                ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

            }
            else
            {
                ATM_LOG_LOW_REPORT_0("Make MISRA happy.");
                status = ATMLIB_MPL_REPORT_STATUS_OK;
            }

            ATM_LOG_MIL_3("Subst is failing for nAdInstanceID=%u nAvailID=%u failure_reason:%d",
                asset_info->nAdInstanceID,
                asset_info->nAvailID,
                failure_reason);

            break;

        default:

            break;
    }

    ATM_EXIT_POINT

    return(status);

}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_SessionEvent(const ATMLIB_MPL_REPORT_SESSION_EVENT_INFO* sessionReport)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_SessionEvent)
    SYSTEM_STATUS status = ATMLIB_MPL_REPORT_STATUS_OK;
    bool isArsReportPending = false;

    ATM_XERR_CHECK_RAISE(sessionReport!=NULL, status, ATMLIB_MPL_REPORT_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_3("Session Report[%d]. Event=%d , Type=%d",sessionReport->sessionHandle, sessionReport->sessionEventType, sessionReport->sessionType);

    switch(sessionReport->sessionEventType)
    {

        case E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START:
        case E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP:
            isArsReportPending = true;
            break;

        default:
            ATM_LOG_WARNING_0("Wrong Session Event Type - Report Will Not Be Issued");
            break;
    }

    if (isArsReportPending == true)
    {
        status = ARS_API_NotifySessionType(sessionReport->sessionEventType, sessionReport->sessionType);
        ATM_XERR_CHECK_RAISE_P(status, ARS_API_STATUS_OK, status, ATMLIB_MPL_REPORT_STATUS_ERROR);
        isArsReportPending = false;
    }

    ATM_EXIT_POINT

    return(status);

}


