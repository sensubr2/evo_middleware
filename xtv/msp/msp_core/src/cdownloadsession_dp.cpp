/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cdownloadsession.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CDownloadSession.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        Vijay           Initial version
*
******************************************************************************/

#include "cmsphelper.hpp"
#include "cdownloadsession.hpp"
#include "cmediasessionmgr.hpp"
#include "cmediasessioneventmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

/* #define ENABLE_EMD_TEST 1 */
#define NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT 8

CDownloadSession::CDownloadSession ()
                : CMediaSession ("DLD")
{
    m_sessionType = E_CDL_MEDIA_SESSION;
    m_lastError = XSTATUS_OK;
    m_listPosn = 0;
    m_resumeOrder = 0;
    m_retryCount = 0;
    m_progId = INVALID_PROG_ID;

	/* for testing */
    /* m_progHandle = INVALID_HANDLE_VALUE; */
    m_rcmJobHandle = INVALID_HANDLE_VALUE;
    m_contextHandle = INVALID_HANDLE_VALUE;
    m_downloadStage = E_DOWNLOAD_STAGE_IDLE;
    memset (&m_startTime, 0, sizeof (m_startTime));
    m_startTime.time = 0;
    m_startTime.milli = 0;
    m_sizeXferred = 0;
    m_currXferRate = 0;
    m_sessionResumeOrder = 0;
    m_isToBeStarted = FALSE;
    m_isToBeDeleted = FALSE;
    m_isStopping = FALSE;
    m_redirectionURL = NULL;
    m_redirectAttempts = 0;
    m_contentSizeKB = 0;
    m_isOecmDldComplete = FALSE;
    m_oecmRedirectionURL = NULL;
    m_oecmData = NULL;
    m_oecmDataSize = 0;
    InitialiseFLMCBFunctions();
    InvalidateActiveHandles ();
    /*ULive01926247: Initialize Active Download Session Summary parameters*/
    ResetActiveDldParams(); /*Safe Operation*/
}

CDownloadSession::~CDownloadSession ()
{
    Log (E_LEVEL_INFO, "Session 0x%x destroyed!!!", this);

    (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSession ((MEDIA_SESSION_HANDLE) this);

    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                   E_MSP_NOTIFY_SESSION_DESTROYED,
                                                                   0);
}

MSP_STATUS CDownloadSession::CreateRCMJob ()
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_ERR;
    JOB_PARAMS jobParams;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;

    do {

        jobParams.type = E_RCM_JOB_TYPE_CDL;

		/* Rcm createjob is not using program handle */
		/* Hence only passing program id */
        /* jobParams.specific.cdl.prog_handle = m_progHandle; */
        jobParams.specific.cdl.prog_id = m_progId;

        status = RCM_CreateJob (&jobParams,
                              (CMSPHelper::GetInstance ())->GetRCMClientHandle (),
                              &m_rcmJobHandle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "RCM_CreateJob fails!!! Stat %d", status);
            break;
        }

        srcParams.src_lifetime = E_LIFETIME_SESSION_DURATION;

        stat = (CMediaSessionEventMgr::GetInstance ())->AddMediaSessionEventSrc (
                                                  (MEDIA_SESSION_HANDLE) this,
                                                  E_EVENT_SRC_TYPE_RCM,
                                                  srcParams,
                                                  m_rcmJobHandle);

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::ReserveDisk ()
{
    MSP_STATUS stat = MSP_STATUS_DISK_ALLOC_FAILED;
    RCM_BATCH_UPDATE_HANDLE batchHandle;
    RCM_RESOURCE_USES_ASSIGNMENT_SET assignSet;
    RCM_ASSIGNMENT_REQUEST_STATUS assignStat = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;
    RCM_JOB_FAIL_REASON_INFO failInfo;
    RCM_JOB_UPDATE_INFO updateInfo;
    XSTATUS status;

    do {

        status = RCM_BeginBatchUpdate (&batchHandle);

        if (status != XSTATUS_OK)
            break;

        updateInfo.type = E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE;
        updateInfo.specific_info.assign_purpose = F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION;

        status = RCM_UpdateJob (batchHandle,
                                m_rcmJobHandle,
                                &updateInfo);

        if (status != XSTATUS_OK)
            break;

        status = RCM_EndBatchUpdate (batchHandle);

        if (status != XSTATUS_OK)
            break;

        status = RCM_AssignJobResources (m_rcmJobHandle, &assignSet, &assignStat, &failInfo);

        if ((status != XSTATUS_OK) || (assignStat != E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS))
            break;

#if(defined ENABLE_USB_XTVLITE_SUPPORT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        stat = IMPEXP_AssignDisklabel (m_rcmJobHandle, m_progId);

        if (stat != XSTATUS_OK)
            break;
#endif

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (stat != MSP_STATUS_OK) {

        Log (E_LEVEL_SEVERE, "Disk reservation failed!!! Error %d RCM Assign Status %d prog id %d",
             status, assignStat, m_progId);
    }

    return stat;
}

MSP_STATUS CDownloadSession::FreeReservedDisk ()
{
    RCM_JOB_INFO jobInfo;
    MSP_STATUS stat = MSP_STATUS_ERR;
    XSTATUS status = XSTATUS_OK;

    do {

        status = RCM_GetJobInfo (m_rcmJobHandle, &jobInfo);

        if (status != XSTATUS_OK)
            break;

        status = RCM_BeginReleasing (m_rcmJobHandle, &jobInfo.assignment);

        if (status != XSTATUS_OK)
            break;

        status = RCM_ResourcesReleased (m_rcmJobHandle, &jobInfo.assignment);

        if (status != XSTATUS_OK)
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (stat != MSP_STATUS_OK) {
        Abort (__FILE__, __LINE__, "Free reserved disk space failed!!! Error %d", status);
    }

    return stat;
}

MSP_STATUS CDownloadSession::ReserveExtraDisk ()
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        // Free reserved space
        stat = FreeReservedDisk ();

        if (stat != MSP_STATUS_OK)
            break;

        (CMSPHelper::GetInstance ())->SetDPProperty (
                                                        m_progId,
                                                        E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                                        &m_contentSizeKB);
        // reserve the disk again with the new size
        stat = ReserveDisk();

    } while(FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::Init (PVOID pInitParams)
{
    XSTATUS status;
    MSP_STATUS stat;
    DOWNLOAD_SESSION_INIT_PARAMS *pDldParams;
    XBOOL isAlreadyReserved = XFALSE;

    pDldParams = (DOWNLOAD_SESSION_INIT_PARAMS *) pInitParams;
    m_progId = pDldParams->prog_id;
    m_sessionConfigInfo = pDldParams->config_info;

    do {
        stat = (CMSPHelper::GetInstance ())->GetDPProperty( m_progId,
                                                            E_XCATALOG_PROP_BOOKING_CLIENT_ID,
                                                            &m_clientId);
        if (stat != MSP_STATUS_OK){
            Log (E_LEVEL_SEVERE, "Failed to read client id: prog_id :%d ,status %d", m_progId, stat);
            break;
        }

        /* TODO: use URCM and rework on rcm changes */

        stat = CreateRCMJob ();

        if (stat != MSP_STATUS_OK){
            Log (E_LEVEL_SEVERE, "Failed to read create RCM Job:%d ,status %d", m_progId, stat);
            break;
        }

        if (E_INIT_TYPE_REBOOT == pDldParams->init_type) {
            ULONG                       offset = 0;
            SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;
            DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
            DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
            ULONG                       pvr_prop_id[NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT]
                                                                = INITIALIZE_EMD_PLANNER_PROP;
            DBP_CONTENT_PROPERTY        filter_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
            DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT]
                                                                = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
            /*
             * Initialize the required properties to be read from DP.
             */
            content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_STATE),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_LIST_POSITION),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_IS_QUOTA_RESERVED),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_PROGRAM_SIZE_KB),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR),
                                content_request.content_req_prop.num_props);

            content_request.num_of_req_results = 1;
            /*
             * Initialize the filter properties for program id.
             */
            DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
                                            m_progId, content_request.filter_content.num_of_properties);
            content_request.filter_content.content_property = &filter_property[0];

            /*
             * Initialize the result properties. here 'offset' is dummy.
             */
            content_result.content_res_props = &ppvr_result_prop[0];
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_sessionState, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_listPosn, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_resumeOrder, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_suspendReason, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_isToBeStarted, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &isAlreadyReserved, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_sizeXferred, offset);
            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_lastError, offset);
            system_status = DBP_GetContent(&content_request, &content_result);

            if( system_status == DP_API_STATUS_OK ){
               Log (E_LEVEL_INFO, "New Download Session %x \n"
                                  "Prog Id: %d \n"
                                  "State: %d \n"
                                  "Posn: %d \n"
                                  "Resume Order: %d \n"
                                  "Susp Reason: %d \n"
                                  "To be started: %d \n"
                                  "Is Reserved: %d \n"
                                  "Size: %d KB \n"
                                  "Retry Count : %d \n",
                                  this,
                                  m_progId,
                                  m_sessionState,
                                  m_listPosn,
                                  m_resumeOrder,
                                  m_suspendReason,
                                  m_isToBeStarted,
                                  isAlreadyReserved,
                                  m_sizeXferred,
                                  m_retryCount);

            }else{
                Log (E_LEVEL_INFO, "Failed to read DP Property!!\n");
                break;
            }
#ifdef ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP
            /*
             * Currently retry attempt is not supported in DP. This will be fixed ASAP if reqd.
             */
            (CMSPHelper::GetInstance ())->GetDPProperty (m_progId,
                                                         E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT,
                                                         &m_retryCount);
#endif /* ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP */

            if (isAlreadyReserved) {
                stat = ReserveDisk ();
            }
            break;
        }
        (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     E_XCATALOG_PROP_MSP_SESSION_TYPE,
                                                     &m_sessionType);

        (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                     &m_sessionConfigInfo);

        status = IMPEXP_NewProgram (m_progId);

        if (status != XSTATUS_OK) {
            Log (E_LEVEL_SEVERE, "Import init failed. Prog Id: %d Status %d", m_progId, status);
            stat = MSP_STATUS_ERR;
            break;
        }

        if ((m_sessionConfigInfo & RESERVE_DISK_ON_START_FLAG) || isAlreadyReserved) {
            Log (E_LEVEL_SEVERE
                    ,"Disk needs to be reserved only during start of session: %d Status %d"
                    ,m_progId,
                    status);
            break;
        }

        stat = ReserveDisk ();

        if (MSP_STATUS_DISK_ALLOC_FAILED  == stat) {
            HandleDiskReservationFailure ();
        }

    } while (FALSE);

    Log (E_LEVEL_INFO,"\n New Download Session %x \n"
            "Prog Id: %d \n"
            "State: %d \n"
            "Posn: %d \n"
            "Resume Order: %d \n"
            "Susp Reason: %d \n"
            "To be started: %d \n"
            "Is Reserved: %d \n"
            "Size: %d KB \n"
            "Retry Count : %d \n",
            this,
            m_progId,
            m_sessionState,
            m_listPosn,
            m_resumeOrder,
            m_suspendReason,
            m_isToBeStarted,
            isAlreadyReserved,
            m_sizeXferred,
            m_retryCount);

    return stat;
}
void CDownloadSession::InitialiseFLMCBFunctions ()
{
    m_flmVft.nfyOpen = &(CMediaSessionEventMgr::FLMNotifyOpenFunc);
    m_flmVft.nfyClose = &(CMediaSessionEventMgr::FLMNotifyCloseFunc);
    m_flmVft.nfySetOpt = &(CMediaSessionEventMgr::FLMNotifySetOptFunc);
    m_flmVft.nfyGetInfo = &(CMediaSessionEventMgr::FLMNotifyGetInfoFunc);
    m_flmVft.nfyReadHeader = &(CMediaSessionEventMgr::FLMNotifyReadHeaderFunc);
    m_flmVft.nfyReadData = &(CMediaSessionEventMgr::FLMNotifyReadDataFunc);
    m_flmVft.nfyAbort = &(CMediaSessionEventMgr::FLMNotifyAbortFunc);
    m_flmVft.nfyWriteHeader = &(CMediaSessionEventMgr::FLMNotifyWriteHeaderFunc);
    m_flmVft.nfyWriteData = &(CMediaSessionEventMgr::FLMNotifyWriteDataFunc);
    m_flmVft.nfyError = &(CMediaSessionEventMgr::FLMNotifyErrorFunc);
}

void CDownloadSession::HandleDiskReservationFailure ()
{
    ULONG error = MSP_STATUS_DISK_ALLOC_FAILED;
    BOOL notify_summary_flag = FALSE;

    SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);

    //perform job transfer..
    if(MSP_STATUS_OK == HandleXferComplete (E_XREC_ERR_REASON_NO_DISK))
    {
        notify_summary_flag = TRUE;
    }
    // Perform cleanup..
    PerformActiveCompletionCleanup (notify_summary_flag);/*ULive01926247*/
}

MSP_STATUS CDownloadSession::CreateImpExpSession ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;
    XSTATUS status;
    UBYTE pasUrl[MAX_PAS_URL_LENGTH] = "";

    do {

        status = IMPEXP_SessionStart (m_progId,
                                      &(CMediaSessionEventMgr::IMPEXPNotifyFunc),
                                      (void *) this,
                                      &m_importHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Error %d on IMPEXP_SessionStart", status);
            break;
        }
        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_DLD_PAS_URL,
                                                         pasUrl);
        if(strlen((char*)pasUrl)) /* If valied PAS URL i.e URL length greater than zero*/
        {
            IMPEXP_SessionSetPASUrl (m_importHandle, pasUrl);
        }

        srcParams.src_lifetime = E_LIFETIME_ACTIVE_DURATION;

        stat = (CMediaSessionEventMgr::GetInstance ())->AddMediaSessionEventSrc (
                                                (MEDIA_SESSION_HANDLE) this,
                                                E_EVENT_SRC_TYPE_IMPEXP,
                                                srcParams,
                                                m_importHandle);

        if (stat != MSP_STATUS_OK)
            break;

    } while (FALSE);

    return stat;
}


void CDownloadSession::AddSuffixToURI(char *url)
{
    char url_suffix[MAX_DLD_URL_SUFFIX_LEN] = {0};

    /* CQ 958871 - STB Reconciliation support for Tata Sky PDL */
    (CMediaSessionMgr::GetInstance ())->GetProperty(E_MSP_PROP_URLSUFFIX_FOR_CDN, url_suffix);

    Log (E_LEVEL_INFO, "URL suffix is : %s", url_suffix);

    if ((strlen(url) + strlen(url_suffix))  < IP_DEFS_MAX_HTTP_URL_LEN)
    {
        strcat(url, url_suffix);
    }
    else
    {
        Log (E_LEVEL_SEVERE, "URL too long to handle for session %x prog id = %d!!!", this, m_progId);
    }

    Log (E_LEVEL_INFO, "URL after suffix is appended : %s", url);

}


MSP_STATUS CDownloadSession::CreateCTMSession ()
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_ERR;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;
    char url[IP_DEFS_MAX_HTTP_URL_LEN] = {0};

    do {

        if (m_redirectionURL) {

            Log (E_LEVEL_INFO, "Redirected URL is %s", m_redirectionURL);
            strcpy (url, m_redirectionURL);
        }
        else {

            (CMSPHelper::GetInstance()->GetDPProperty (m_progId, E_XCATALOG_PROP_CONTENT_SRC_URL,
                                                            url));




#ifdef ENABLE_EMD_TEST
			/* Added for testing */
			/* Will be removed after testing */
			char xcat_url[IP_DEFS_MAX_HTTP_URL_LEN] = {0};
            (CMSPHelper::GetInstance()->GetCatalogProperty (m_progHandle,
                                                            E_XCATALOG_PROP_CONTENT_SRC_URL,
                                                            xcat_url));

			if (strcmp(xcat_url,url) !=0)
			{
			/* code */
			printf("mismatch in reading of property\n");
			printf("DP: E_XCATALOG_PROP_CONTENT_SRC_URL  %s\n",url);
			printf("xcatalog: E_XCATALOG_PROP_CONTENT_SRC_URL  %s\n",xcat_url);
			}

#endif
            Log (E_LEVEL_INFO, "NFF URL is %s", url);
        }

        /* CQ 958871 - STB Reconciliation support for Tata Sky PDL */
        AddSuffixToURI(url);

        status = CTM_SessionParamsCreate (&m_ctmSessionParamsHandle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "Error %d creating CTM Session Param bag for session %x prog id = %d!!!",
                 stat, this, m_progId);
            break;
        }

        status = CTM_SessionParamsSetImpExpHandle (m_ctmSessionParamsHandle, m_importHandle);

        if (status != XSTATUS_OK)
            break;

        status = CTM_SessionParamsSetTransferRequestUrl (m_ctmSessionParamsHandle, url);

        if (status != XSTATUS_OK)
            break;

        status = CTM_SessionCreate (m_ctmSessionParamsHandle, &m_ctmSessionHandle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "Error %d creating CTM Session for session %x prog id = %d!!!",
                 status, this, m_progId);
            break;
        }

        status = CTM_TransferParamsCreate (&m_ctmXferParamsHandle);

		if (status != XSTATUS_OK) {

			Log (E_LEVEL_SEVERE, "Error %d creating CTM Xfer Param bag for session %x prog id = %d!!!",
					status, this, m_progId);
			break;
		}

        status = CTM_LISTENER_RequestParamsCreate (&m_ctmListenerParamsHandle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "Error %d creating CTM Listener Param bag for session %x prog id = %d!!!",
                 status, this, m_progId);
            break;
        }

        stat = SetCTMListenerParams ();

        if (stat != MSP_STATUS_OK)
            break;

        status = CTM_LISTENER_AttachStateListener (m_ctmSessionHandle,
                                                   &(CMediaSessionEventMgr::CTMStateNotifyFunc),
                                                   m_ctmListenerParamsHandle,
                                                   &m_ctmStateListenerHandle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "Error %d attaching state listener for session %x prog id = %d!!!",
                 status, this, m_progId);
            break;
        }

        srcParams.src_lifetime = E_LIFETIME_ACTIVE_DURATION;

        stat = (CMediaSessionEventMgr::GetInstance ())->AddMediaSessionEventSrc (
                                                (MEDIA_SESSION_HANDLE) this,
                                                E_EVENT_SRC_TYPE_CTM,
                                                srcParams,
                                                m_ctmSessionHandle);

        if (stat != MSP_STATUS_OK)
            break;

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::SetCTMListenerParams ()
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_ERR;
    CDL_PROGRESS_PARAMS cdlProgressParams;

    do {

        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_DLD_PRG_PARAMS,
                                                         &cdlProgressParams);

        status = CTM_LISTENER_RequestParamsSetByteThreshold (m_ctmListenerParamsHandle,
                                                             cdlProgressParams.byte_granularity);
        if (status)
            break;

        status = CTM_LISTENER_RequestParamsSetMaxDuration (m_ctmListenerParamsHandle,
                                                           cdlProgressParams.max_notify_time_interval);
        if (status)
            break;

        status = CTM_LISTENER_RequestParamsSetMinDuration (m_ctmListenerParamsHandle,
                                                           cdlProgressParams.min_notify_time_interval);
        if (status)
            break;

        status = CTM_LISTENER_RequestParamsSetUserData (m_ctmListenerParamsHandle,
                                                        (XULONG) this);
        if (status)
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (stat)
        Log (E_LEVEL_SEVERE, "Error setting CTM Listener params %d", status);

    return stat;
}

MSP_STATUS CDownloadSession::SelectStageToStart ()
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_ERR;
    IMPEXP_MD_STATE mdState;
    IMPEXP_CONT_STATE contState;
    char url [IP_DEFS_MAX_HTTP_URL_LEN] = {0};
    BOOL isOecmUrlValid = FALSE;

    do {

        status = IMPEXP_MD_GetState (m_importHandle, &mdState);

        if (status != XSTATUS_OK)
            break;

        status = IMPEXP_CONT_GetState (m_importHandle, &contState);

        if (status != XSTATUS_OK)
            break;

#ifdef ENABLE_OECM_DLD_SUPP
        /* stat = (CMSPHelper::GetInstance()->GetCatalogProperty (m_progHandle, */
        /*                                                         E_XCATALOG_PROP_CONTENT_OECM_URL, */
        /*                                                         url)); */
        stat = (CMSPHelper::GetInstance()->GetDPProperty (m_progId,
                                                                E_XCATALOG_PROP_CONTENT_OECM_URL,
                                                                url));


		/* printf("sabitha: status of get dp property ,oecm url =%d\n",stat); */
		/* if (strcmp(testurl,url) !=0) */
		/* { */
		/* 	/1* code *1/ */
		/* 	printf("sabitha: mismatch in property for oecm url\n"); */
		/* 	printf("sabitha: value from dp  %s \n",testurl); */
		/* 	printf("sabitha: value from catalog %s\n",url); */

		/* 	if (0 == strcmp ((char*)testurl, "")) { */
		/* 		Log (E_LEVEL_INFO, "OECM test url is NULL  %d",strlen(testurl)); */
		/* 	} */
		/* 	else { */

		/* 		Log (E_LEVEL_INFO, "OECM test url is not NULL %d",strlen(testurl)); */
		/* 	} */
		/* } */
       if (stat != MSP_STATUS_OK)
            break;

        if (0 == strcmp ((char*)url, "")) {
            Log (E_LEVEL_INFO, "OECM URL is NULL");
        }
        else {
            isOecmUrlValid = TRUE;
        }
#endif /* ENABLE_OECM_DLD_SUPP */

        Log (E_LEVEL_INFO, "MD State: %d, Content State: %d",
                            mdState, contState);

        switch (mdState) {

        case E_IMPEXP_MD_STATE_INIT:
        case E_IMPEXP_MD_STATE_IMPORTING:
        case E_IMPEXP_MD_STATE_STOPPING:
            if (isOecmUrlValid && (!m_isOecmDldComplete)) {
                m_downloadStage = E_DOWNLOAD_STAGE_OECM_DATA;
            }
            else {
                m_downloadStage = E_DOWNLOAD_STAGE_METADATA;
            }
            break;

        case E_IMPEXP_MD_STATE_IMPORT_DONE:
        case E_IMPEXP_MD_STATE_POST_PROCESSING:
        case E_IMPEXP_MD_STATE_STOPPING_PP:
            if (isOecmUrlValid && (!m_isOecmDldComplete)) {
                m_downloadStage = E_DOWNLOAD_STAGE_OECM_DATA;
            }
            else {
                m_downloadStage = E_DOWNLOAD_STAGE_POSTPROCESSING;
            }
            break;

        case E_IMPEXP_MD_STATE_DONE:

            switch (contState) {

            case E_IMPEXP_CONT_STATE_INIT:
            case E_IMPEXP_CONT_STATE_IMPORTING:
            case E_IMPEXP_CONT_STATE_STOPPING:
            case E_IMPEXP_CONT_STATE_STOPPED:
            case E_IMPEXP_CONT_STATE_IMPORT_DONE:

                m_downloadStage = E_DOWNLOAD_STAGE_CONTENT;
                break;

            case E_IMPEXP_CONT_STATE_IMPORT_COMPLETE:

                m_downloadStage = E_DOWNLOAD_STAGE_JOB_XFER;
                break;

            default:

                m_downloadStage = E_DOWNLOAD_STAGE_CONTENT;
                break;
            }
            break;

        default:

            m_downloadStage = E_DOWNLOAD_STAGE_METADATA;
            break;
        }

        stat = MSP_STATUS_OK;

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::HandleXferComplete (XRECORD_REASON completeReason)
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (IMPEXP_HANDLE_ILLEGAL != m_importHandle) {
            // Ignore the other completion status's. Most likely not to be used @ all.
            status = IMPEXP_JobTransfer (m_importHandle, m_rcmJobHandle, completeReason, E_XDOWNLOAD_COMPLETION_NORMAL);
        }
        else {
            status = IMPEXP_JobTransferByProgId (m_progId, m_rcmJobHandle, completeReason, E_XDOWNLOAD_COMPLETION_NORMAL);
        }

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Error %d in transferring job for session 0x%x prog id %d",
                 status, this, m_progId);
            break;
        }

        (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSessionEventSrc (
                                (MEDIA_SESSION_HANDLE) this,
                                E_EVENT_SRC_TYPE_RCM,
                                m_rcmJobHandle);

        m_rcmJobHandle = INVALID_HANDLE_VALUE;
        m_downloadStage = E_DOWNLOAD_STAGE_DONE;

        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                       E_MSP_NOTIFY_SESSION_COMPLETED,
                                                                       (ULONG) completeReason);
    } while (FALSE);

    return stat;
}

//CQ 1118985 - CR 209 - HD PVR Enhancement
BOOL CDownloadSession::IsDelayedStartRequired (void)
{
    MSP_RETRY_POLICY retryPolicy;
    ULONG retryTimeInterval = 0;
    MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    BOOL isDelayedStartReqd = FALSE;
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;

    do {

        (CMediaSessionMgr::GetInstance ())->GetProperty(E_MSP_PROP_DOWNLOAD_RETRY_POLICY, &retryPolicy);

        GetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        switch (retryPolicy) {

            case E_MSP_RETRY_POLICY_SESSION_EXTERNAL:


                if ((XSTATUS_IP_ERR_CONTENT_GONE != m_lastError) &&
                    (XSTATUS_IP_ERR_OBJECT_REDIRECTED != m_lastError)) {

                    if (E_SUSPEND_REASON_STOPPED_RETRY_FAILED == reason) {

                        /* reset retry count if we have already reached max retries before starting the session */
                        m_retryCount = 0;
                        SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);

                    }

                    // Delay between each retry.
                    (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_RETRY_TIME_INTERVAL, &retryTimeInterval);

                    if ((E_SUSPEND_REASON_STOPPED_RETRY_FAILED == reason) ||
                        (E_SUSPEND_REASON_RECOVERABLE_ERROR == reason)) {


                        alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

                        if (NULL == alarmEvent) {
                            Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");
                            break;
                        }

                        alarmEvent->event = (ULONG)E_MSP_TASK_RETRY_SESSION;
                        alarmEvent->data = 0;
                        alarmEvent->session_handle = (MEDIA_SESSION_HANDLE) this;

                        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) CTime::GetCurrentTime () + (XDURATION) retryTimeInterval),
                                                                                  alarmEvent,
                                                                                  &alarmHandle);

                        /* change the suspend reason to unknown as are starting the session */
                        reason = E_SUSPEND_REASON_UNKNOWN;
                        SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

                        // Suppress start notification if session is already active.
                        if (m_sessionState != E_SESSION_STATE_ACTIVE) {

                            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                                    (MEDIA_SESSION_HANDLE) this,
                                                                                     E_MSP_NOTIFY_SESSION_STARTED,
                                                                                     0);
                        }

                        isDelayedStartReqd = TRUE;
                    }
                }
                break;

            case E_MSP_RETRY_POLICY_SESSION_INTERNAL:

                // Delay to be applied after the max retries are reached.

                if ((XSTATUS_IP_ERR_CONTENT_GONE != m_lastError) &&
                     (XSTATUS_IP_ERR_OBJECT_REDIRECTED != m_lastError) &&
                     (E_SUSPEND_REASON_STOPPED_RETRY_FAILED == reason)) {


                        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_DELAY_AFTER_MAX_RETRIES, &retryTimeInterval);

                        alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

                        if (NULL == alarmEvent) {
                            Abort (__FILE__, __LINE__,"Memory Allocation for Alarm Event Failed !!!");
                            break;
                        }

                        alarmEvent->event = (ULONG)E_MSP_TASK_RETRY_SESSION;
                        alarmEvent->data = 0;
                        alarmEvent->session_handle = (MEDIA_SESSION_HANDLE) this;

                        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) CTime::GetCurrentTime () + (XDURATION) retryTimeInterval),
                                                                                 alarmEvent,
                                                                                 &alarmHandle);

                        /* change the suspend reason to unknown as are starting the session */
                        reason = E_SUSPEND_REASON_UNKNOWN;
                        SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

                        // Suppress start notification if session is already active.
                        if (m_sessionState != E_SESSION_STATE_ACTIVE) {

                            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                                (MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_STARTED,
                                                                                0);
                        }

                        isDelayedStartReqd = TRUE;
                }
                break;

            default:
                break;
        }

    } while (FALSE);

    return isDelayedStartReqd;
}


MSP_STATUS CDownloadSession::Start ()

{
	XSTATUS status = XSTATUS_OK;
	MSP_STATUS stat = MSP_STATUS_OK;
	BOOL isToBeStarted = FALSE;
	XBOOL isAlreadyReserved = XFALSE;
	MEDIA_SESSION_EVENT mspEvent = {0};
	MEDIA_SESSION_PROCESS_EVENT_RESULT  processResult;
	MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
	MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
	char url [IP_DEFS_MAX_HTTP_URL_LEN] = {0};
	char *chr_ptr;
	ULONG error;
	MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;
	BOOL notify_summary_flag = FALSE;/*ULive01926247*/

	do {

		SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);

		Log (E_LEVEL_INFO, "Session start invoked 0x%x", this);

		if (IsDelayedStartRequired ())
			break;

		/* change the suspend reason to unknown as are starting the session */
		reason = E_SUSPEND_REASON_UNKNOWN;

		SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);


		(CMSPHelper::GetInstance ())->GetDPProperty (
				m_progId,
				E_XCATALOG_PROP_IS_QUOTA_RESERVED,
				&isAlreadyReserved);
#ifdef ENABLE_EMD_TEST
		/* Added for testing */
		/* Will be removed after testing */

		XULONG xcat_value;
		(CMSPHelper::GetInstance ())->GetCatalogProperty (
				m_progHandle,
				E_XCATALOG_PROP_IS_QUOTA_RESERVED ,
				&xcat_value);

		if (xcat_value != isAlreadyReserved)
		{
			printf("CDownloadSession::Init property read mismatch\n");
			printf("DP: E_XCATALOG_PROP_IS_QUOTA_RESERVED %d\n", isAlreadyReserved);
			printf("xcatalog: E_XCATALOG_PROP_IS_QUOTA_RESERVED %d\n", xcat_value);
			/* code */
		}

#endif
		if (!isAlreadyReserved && (m_sessionConfigInfo & RESERVE_DISK_ON_START_FLAG)) {

			stat = ReserveDisk ();

			if (stat != MSP_STATUS_OK)
				break;
		}

		stat = CreateImpExpSession ();

		if (stat != MSP_STATUS_OK)
			break;


		stat= (CMSPHelper::GetInstance()->GetDPProperty (m_progId, E_XCATALOG_PROP_CONTENT_SRC_URL,
					url));

#ifdef ENABLE_EMD_TEST
		/* Added for testing */
		/* Will be removed after testing */
		char xcat_url[IP_DEFS_MAX_HTTP_URL_LEN] = {0};
		(CMSPHelper::GetInstance()->GetCatalogProperty (m_progHandle,
														E_XCATALOG_PROP_CONTENT_SRC_URL,
														xcat_url));

		if (strcmp(xcat_url,url) !=0)
		{
			/* code */
			printf("CDownloadSession::Start mismatch in reading of property\n");
			printf("DP: E_XCATALOG_PROP_CONTENT_SRC_URL  %s\n",url);
			printf("xcatalog: E_XCATALOG_PROP_CONTENT_SRC_URL  %s\n",xcat_url);
		}

#endif
		if (stat != MSP_STATUS_OK)
			break;

		chr_ptr = url;

		while(' ' == *chr_ptr)
			chr_ptr++;

		if('\0' == *chr_ptr)
		{
			Log (E_LEVEL_INFO, "NFF URL is empty");
			error = XSTATUS_IP_ERR_INVALID_URL;  /* Setting the error to invalid URL  for empty NFF URL */
			SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);

			alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

			if (NULL == alarmEvent) {
				Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Evet Failed !!!");
				break;
			}

			alarmEvent->event = (ULONG)E_MSP_TASK_RETRY_SESSION;
			alarmEvent->data = 0;
			alarmEvent->session_handle = (MEDIA_SESSION_HANDLE) this;

			(CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) CTime::GetCurrentTime () + 0),
					alarmEvent,
					&alarmHandle);
			break;
		}

		stat = CreateCTMSession ();

		if (stat != MSP_STATUS_OK)
			break;

		// Suppress start notification if session is already active.
		if (m_sessionState != E_SESSION_STATE_ACTIVE) {

			(CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
					(MEDIA_SESSION_HANDLE) this,
					E_MSP_NOTIFY_SESSION_STARTED,
					0);
		}

		stat = SelectStageToStart ();

		if (stat != MSP_STATUS_OK)
			break;

		Log (E_LEVEL_INFO, "Starting stage %d...", m_downloadStage);

		switch (m_downloadStage) {

			case E_DOWNLOAD_STAGE_OECM_DATA:

				stat = StartOecmFileTransfer ();
				break;

			case E_DOWNLOAD_STAGE_METADATA:

				status = CTM_SessionTransferStart (m_ctmSessionHandle,
						E_CTM_CONTENT_TYPE_METADATA,
						m_ctmXferParamsHandle,
						&m_ctmXferHandle);
				break;

			case E_DOWNLOAD_STAGE_POSTPROCESSING:

				status = IMPEXP_MD_StartPostProcessing (m_importHandle,
						IMPEXP_SESSION_CALLBACK_ILLEGAL,
						(void *) this,
						XCONNECTION_INVALID);
				break;

			case E_DOWNLOAD_STAGE_CONTENT:
				/*ULive01926247: Update current time as active content download start time*/
				m_activeDldStartTime = (XTIME) CTime::GetCurrentTime();
				/* (CMSPHelper::GetInstance())->GetCatalogProperty(m_progHandle, */
				/* 		E_XCATALOG_PROP_PROGRAM_SIZE_KB, */
				/* 		&m_activeDldContentXferStartSize); */

				(CMSPHelper::GetInstance ())->GetDPProperty (
						m_progId,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&m_activeDldContentXferStartSize);
#ifdef ENABLE_EMD_TEST
				/* Added for testing */
				/* Will be removed after testing */
				XULONG xcat_value;

				(CMSPHelper::GetInstance ())->GetCatalogProperty (
						m_progHandle,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&xcat_value);

				if (xcat_value != m_activeDldContentXferStartSize)
				{
					printf("CDownloadSession::Init property read mismatch\n");
					printf("DP: E_XCATALOG_PROP_PROGRAM_SIZE_KB %d\n", m_activeDldContentXferStartSize);
					printf("xcatalog: E_XCATALOG_PROP_PROGRAM_SIZE_KB  %d\n", xcat_value);
					/* code */
				}

#endif
				status = CTM_SessionTransferStart (m_ctmSessionHandle,
						E_CTM_CONTENT_TYPE_STREAM,
						m_ctmXferParamsHandle,
						&m_ctmXferHandle);
				break;

			case E_DOWNLOAD_STAGE_JOB_XFER:

				stat = HandleXferComplete (E_XREC_ERR_REASON_OK);

				memset (&processResult, 0, sizeof (processResult));
				processResult.transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;

				mspEvent.sess_handle = (MEDIA_SESSION_HANDLE) this;
				mspEvent.event = E_MSP_EVENT_UPDATE_STATUS;
				mspEvent.payload = &processResult;
				mspEvent.payload_size = sizeof (processResult);

				if(MSP_STATUS_OK == stat)
				{
					notify_summary_flag = TRUE;
				}
				// Just perform cleanup.
				PerformActiveCompletionCleanup (notify_summary_flag);/*ULive01926247*/

				(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
				break;

			default:
				Abort (__FILE__, __LINE__, "Unexpected stage %d selected !!!", m_downloadStage);
				break;
		}

		if (status != XSTATUS_OK) {

			stat = MSP_STATUS_ERR;
			break;
		}

	} while (FALSE);

	return stat;
}

MSP_STATUS CDownloadSession::Stop ()
{
    XSTATUS status;
    BOOL isStopping = TRUE;
    MSP_STATUS stat = MSP_STATUS_ASYNC;
    FLM_STATUS flm_status;

    do {

        Log (E_LEVEL_INFO, "Session stop invoked 0x%x", this);

        // Cancel registered alarms on trying to suspend a session
        (CMediaSessionAlarmMgr::GetInstance ())->CancelAlarm ((MEDIA_SESSION_HANDLE) this,
                                                              TRUE);
        m_retryCount = 0;

        SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);

        if (m_sessionState != E_SESSION_STATE_ACTIVE) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        switch (m_downloadStage) {

        case E_DOWNLOAD_STAGE_OECM_DATA:

            if (m_flmHandle == FLM_UNVALID_HANDLE) {

                Log (E_LEVEL_INFO, "Wait for FLM Open notification prior to stopping...");
                break;
            }

            flm_status = FLM_Abort (m_flmHandle);

            if (OK != flm_status) {

                stat = MSP_STATUS_ERR;
            }
            break;

        case E_DOWNLOAD_STAGE_IDLE:

            // When waiting for retry download session is in idle stage
            // but still active.
            stat = MSP_STATUS_OK;

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                           E_MSP_NOTIFY_SESSION_STOPPED,
                                                                           m_suspendReason);
            break;

        case E_DOWNLOAD_STAGE_METADATA:
        case E_DOWNLOAD_STAGE_CONTENT:

            if (m_ctmXferInProgress) {

                // Invoke stop after session xfer has started
                // Otherwise, CTM & MS don't seem to handle the issue
                // too well.

                status = CTM_TransferStop (m_ctmXferHandle);
            }
            else {

                Log (E_LEVEL_INFO, "Wait for started notification prior to stopping...");
            }
            break;

        case E_DOWNLOAD_STAGE_POSTPROCESSING:

            status = IMPEXP_MD_StopPostProcessing (m_importHandle,
                                                   NULL,
                                                   NULL);
            break;

        default:
            Abort (__FILE__, __LINE__, "Unhandled stage %d", m_downloadStage);
            break;
        }

        if (stat == MSP_STATUS_ASYNC)
            SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

        if (status != XSTATUS_OK)
            break;

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::StartOecmFileTransfer ()
{
    FLM_STATUS status = E_FLM_OK;
    MSP_STATUS stat = MSP_STATUS_OK;

    m_flmCbObject.vft = m_flmVft;

    m_flmCbObject.handle = FLM_UNVALID_HANDLE;

    m_flmCbObject.privateData = this;

    status = FLM_Open (&m_flmCbObject);

    if (E_FLM_OK != status) {
        Log (E_LEVEL_SEVERE, "Error %d creating FLM session for session %x !!!", status, this);
        stat = MSP_STATUS_ERR;
    }

    return stat;
}

MSP_STATUS CDownloadSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (propSession) {

        case E_SESSION_PROP_CLIENT_ID:
            memcpy (value, &m_clientId, sizeof (m_clientId));
            break;

        case E_SESSION_PROP_CONFIG_OPTIONS:
            memcpy (value, &m_sessionConfigInfo, sizeof (m_sessionConfigInfo));
            break;

        case E_SESSION_PROP_TYPE:
            memcpy (value, &m_sessionType, sizeof (m_sessionType));
            break;

        case E_SESSION_PROP_STATE:
            memcpy (value, &m_sessionState, sizeof (m_sessionState));
            break;

        case E_SESSION_PROP_PROG_ID:
            memcpy (value, &m_progId, sizeof (m_progId));
            break;

        case E_SESSION_PROP_PROG_HANDLE:
			/* printf("sabitha :Got a query for E_SESSION_PROP_PROG_HANDLE\n"); */
            /* memcpy (value, &m_progHandle, sizeof (m_progHandle)); */
            break;

        case E_SESSION_PROP_LIST_POSN:
            memcpy (value, &m_listPosn, sizeof (m_listPosn));
            break;

        case E_SESSION_PROP_RESUME_ORDER:
            memcpy (value, &m_sessionResumeOrder, sizeof (m_sessionResumeOrder));
            break;

        case E_SESSION_PROP_TO_BE_STARTED:
            memcpy (value, &m_isToBeStarted, sizeof (m_isToBeStarted));
            break;

        case E_SESSION_PROP_TO_BE_DELETED:
            memcpy (value, &m_isToBeDeleted, sizeof (m_isToBeDeleted));
            break;

        case E_SESSION_PROP_IS_STOPPING:
            memcpy (value, &m_isStopping, sizeof (m_isStopping));
            break;

        case E_SESSION_PROP_SUSPEND_REASON:
            memcpy (value, &m_suspendReason, sizeof (m_suspendReason));
            break;

        case E_SESSION_PROP_START_TIME:
            memcpy (value, &m_startTime, sizeof (m_startTime));
            break;

        case E_SESSION_PROP_LAST_ERROR:
            memcpy (value, &m_lastError, sizeof (m_lastError));
            break;

        case E_SESSION_PROP_SIZE_XFERRED:
            memcpy (value, &m_sizeXferred, sizeof (m_sizeXferred));
            break;

        case E_SESSION_PROP_CURR_XFER_RATE:
            memcpy (value, &m_currXferRate, sizeof (m_currXferRate));
            break;

        case E_SESSION_PROP_CONTEXT_HANDLE:
            memcpy (value, &m_contextHandle, sizeof (m_contextHandle));
            break;

        case E_SESSION_PROP_RETRY_ATTEMPT:
            memcpy (value, &m_retryCount, sizeof (m_retryCount));
            break;

        default:
            Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)
{
	MSP_STATUS stat = MSP_STATUS_OK;
	MSP_RETRY_POLICY retryPolicy;

	do {

		switch (propSession) {

			case E_SESSION_PROP_STATE:

				memcpy (&m_sessionState, value, sizeof (m_sessionState));
				/* stat = (CMSPHelper::GetInstance ())->SetCatalogProperty ( */
				/*                                         m_progHandle, */
				/*                                         E_XCATALOG_PROP_MSP_SESSION_STATE, */
				/*                                         value); */
				(CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_STATE,
						value);

				if (m_sessionState != E_SESSION_STATE_ACTIVE) {

					if (m_redirectionURL) {

						free (m_redirectionURL);
						m_redirectionURL = NULL;
					}

					m_redirectAttempts = 0;

					m_isOecmDldComplete = FALSE;

					if (m_oecmRedirectionURL) {

						free (m_oecmRedirectionURL);
						m_oecmRedirectionURL = NULL;
					}

					if (m_oecmData) {

						free (m_oecmData);
						m_oecmData = NULL;
					}

					(CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_DOWNLOAD_RETRY_POLICY, &retryPolicy);

					if (retryPolicy == E_MSP_RETRY_POLICY_SESSION_INTERNAL) {
						m_retryCount = 0;

#ifdef ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP
						/* (CMSPHelper::GetInstance ())->SetCatalogProperty ( */
						/* 		m_progHandle, */
						/* 		E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT, */
						/* 		&m_retryCount); */
						(CMSPHelper::GetInstance ())->SetDPProperty (
								m_progId,
								E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT,
								&m_retryCount);
#endif /* ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP */
					}

				}
				break;

			case E_SESSION_PROP_LIST_POSN:

				memcpy (&m_listPosn, value, sizeof (m_listPosn));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_LIST_POSITION,
						value);
				break;

			case E_SESSION_PROP_SUSPEND_REASON:

				memcpy (&m_suspendReason, value, sizeof (m_suspendReason));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,
						value);
				break;

			case E_SESSION_PROP_START_TIME:

				memcpy (&m_startTime, value, sizeof (m_startTime));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_START_TIME,
						&m_startTime.time);
				break;

			case E_SESSION_PROP_RESUME_ORDER:

				memcpy (&m_sessionResumeOrder, value, sizeof (m_sessionResumeOrder));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,
						value);
				break;

			case E_SESSION_PROP_TO_BE_STARTED:

				memcpy (&m_isToBeStarted, value, sizeof (m_isToBeStarted));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,
						value);
				break;

			case E_SESSION_PROP_LAST_ERROR:

				memcpy (&m_lastError, value, sizeof (m_lastError));
				stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,
						value);

				// Clear redirection URL when last error changes.
				if (m_redirectionURL &&
						((XSTATUS_IP_ERR_OBJECT_REDIRECTED != m_lastError) &&
						 (XSTATUS_IP_ERR_CONTENT_GONE != m_lastError))) {

					free (m_redirectionURL);
					m_redirectionURL = NULL;
					m_redirectAttempts = 0;
				}

				if (m_oecmRedirectionURL &&
						((XSTATUS_IP_ERR_OBJECT_REDIRECTED != m_lastError) &&
						 (XSTATUS_IP_ERR_CONTENT_GONE != m_lastError))) {

					free (m_oecmRedirectionURL);
					m_oecmRedirectionURL = NULL;
					m_redirectAttempts = 0;
				}

				(CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
						E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
						m_lastError);
				break;

			case E_SESSION_PROP_TO_BE_DELETED:

				memcpy (&m_isToBeDeleted, value, sizeof (m_isToBeDeleted));
				break;

			case E_SESSION_PROP_CONTEXT_HANDLE:

				memcpy (&m_contextHandle, value, sizeof (m_contextHandle));
				break;

			case E_SESSION_PROP_IS_STOPPING:

				memcpy (&m_isStopping, value, sizeof (m_isStopping));
				break;

			case E_SESSION_PROP_RETRY_ATTEMPT:
				memcpy (&m_retryCount, value, sizeof (m_retryCount));
#ifdef ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP

				(CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT,
						&m_retryCount);

#endif /* ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP */
				break;

			default:
				stat = MSP_STATUS_INVALID_REQUEST;
				Log (E_LEVEL_SEVERE, "SetProperty: Unknown or Unsupported property %d", propSession);
				break;
		}

	} while (FALSE);

	return stat;
}

/* CQ959171 - PDL error 200 is seen during download of assets*/
MSP_STATUS CDownloadSession::SetOECMInfo()
{
    XCDATA xcData = {0};
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS status = XSTATUS_OK;

    if (!m_isOecmFileXfered && (NULL != m_oecmData)) {
        xcData.data = m_oecmData;
        xcData.length = (unsigned short)m_oecmDataSize;

        status = IMPEXP_SessionSetOECMInfo (m_importHandle,
                                            &xcData);

        if (XSTATUS_OK != status) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Error %d on setting OECM data with IMPEXP for Session 0x%x Prog Id %d",
                                 status, this, m_progId);
        }
        m_isOecmFileXfered = TRUE;
    }
    return stat;
}

MSP_STATUS CDownloadSession::HandleCTMProgressEvents (MEDIA_SESSION_EVENT *pEvent,
                                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
#ifndef  MW_CORE
    XULONG deltaKB;
#endif
    XULONG deltaMSeconds;
    MSP_SESSION_PROGRESS_PAYLOAD sessProgress;
    C64 bytesPerKB(0, KILO_BYTE);
    C64 deltaBytes;
    C64 totalByteCount, currByteCount, prevByteCount;
    MEDIA_SESSION_CTM_PAYLOAD *pCtmPayload;
#ifdef MW_CORE /*ULive01926247*/
    long long deltaBytes64 = 0;
#else
    XULONG deltaSeconds;
    C64 deltaKB64;
#endif

    switch (pEvent->event) {

        case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT:

            pCtmPayload = (MEDIA_SESSION_CTM_PAYLOAD *) pEvent->payload;

            totalByteCount = (C64)pCtmPayload->total_byte_count;
            currByteCount = (C64)pCtmPayload->curr_byte_count;
            prevByteCount = (C64)pCtmPayload->prev_byte_count;

            deltaBytes = currByteCount - prevByteCount;
#ifdef MW_CORE /*ULive01926247*/
            //Calculating for better resolution results (bytes per milli sec)
            deltaBytes64 = (long long)(deltaBytes.GetLow()) | (((long long) deltaBytes.GetHigh()) << 32);
#else
            deltaKB64 = deltaBytes / bytesPerKB;
#endif
            // Reset retry count
            if ((m_retryCount > 0) && (deltaBytes > (C64)0)) {

                Log (E_LEVEL_INFO, "Retry successful. Reset retry count!!!");
                m_retryCount = 0;
                SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);
            }

#ifdef MW_CORE /*ULive01926247*/
            deltaMSeconds =  pCtmPayload->curr_time_stamp - pCtmPayload->prev_time_stamp;
#else
            deltaKB = (ULONG) deltaKB64;
            deltaMSeconds =  pCtmPayload->curr_time_stamp - pCtmPayload->prev_time_stamp;
            deltaSeconds = deltaMSeconds / MILLI_PER_SEC;
#endif

            // Init curr xfer rate.
            m_currXferRate = 0;

#ifdef MW_CORE /*ULive01926247*/
            if(deltaMSeconds)
                m_currXferRate = (deltaBytes64 / ((long long)deltaMSeconds));
#else
            if (deltaSeconds)
                m_currXferRate = deltaKB / deltaSeconds;
#endif
            totalByteCount /= bytesPerKB;
            m_sizeXferred = (ULONG) totalByteCount;

            sessProgress.xfer_rate_kbps = m_currXferRate;
            sessProgress.xfer_size_kb = m_sizeXferred;

            Log (E_LEVEL_INFO, "Progress %d KB @ %d KBps", m_sizeXferred, m_currXferRate);

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((
                                                                   MEDIA_SESSION_HANDLE) this,
                                                                   E_MSP_NOTIFY_SESSION_PROGRESS,
                                                                   (ULONG) &sessProgress);
            /* CR1490410 */
            NotifyDownloadProgressEvent ();
            break;

        case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_STOPPED:
            // We would listen to state listener for stopped.
            break;

        default:
            break;
    }

    return stat;
}

MSP_STATUS CDownloadSession::HandleCTMEvents (MEDIA_SESSION_EVENT *pEvent,
                                              MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    XSTATUS status;
    BOOL isStopping = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG expectedContentSizeKB = 0;
    XI64 nffSize = {{0}};
    C64 bytesPerKB(0, KILO_BYTE);
    C64 nffSizeInKB;
    BOOL notify_summary_flag = FALSE;/*ULive01926247*/

    do {

        // Handle progress notifications separately

        if (E_CTM_NOTIFY_TYPE_PROGRESS == pEvent->data) {

            stat = HandleCTMProgressEvents (pEvent, pResult);
            break;
        }

        // Handle state notifications here...

        switch (pEvent->event) {

        case E_CTM_TRANSFER_EV_STARTED:

            Log (E_LEVEL_INFO, "Stage %d got EV_STARTED", m_downloadStage);

            m_ctmXferInProgress = TRUE;

            if (m_isStopping) {

                Log (E_LEVEL_INFO, "Invoke Pending Stop...");

                status = CTM_TransferStop (m_ctmXferHandle);

                if (status != XSTATUS_OK) {

                    stat = MSP_STATUS_ERR;
                    Log (E_LEVEL_SEVERE, "Error %d Stopping CTM Xfer for session 0x%x prog id %d",
                         status, this, m_progId);
                    break;
                }
                break;
            }

            // Attach progress listener only in case of content stage

            if ((m_downloadStage != E_DOWNLOAD_STAGE_CONTENT) && (pEvent->payload != NULL)) {

                memcpy (&nffSize, (pEvent->payload), pEvent->payload_size);

                //convert nffsize from bytes to KB
                nffSizeInKB = ((C64)nffSize)/bytesPerKB;

                m_contentSizeKB = nffSizeInKB.GetLow();

                Log (E_LEVEL_INFO, "NFF content size(KB) from CTM %d", m_contentSizeKB);

                break;
            }

            status = CTM_LISTENER_AttachProgressListener (m_ctmXferHandle,
                                                          &(CMediaSessionEventMgr::CTMProgressNotifyFunc),
                                                          m_ctmListenerParamsHandle,
                                                          &m_ctmProgressListenerHandle);

            if (status != XSTATUS_OK) {

                stat = MSP_STATUS_ERR;
                Log (E_LEVEL_SEVERE, "Error %d attaching progress listener Session 0x%x Prog Id %d",
                     status, this, m_progId);
            }
            break;

        case E_CTM_TRANSFER_EV_STOPPED:

            Log (E_LEVEL_INFO, "Stage %d got EV_STOPPED", m_downloadStage);

            if(E_DOWNLOAD_STAGE_CONTENT == m_downloadStage)
            {/*ULive01926247: Update current time as Active Content download end time*/
                m_activeDldEndTime = (XTIME) CTime::GetCurrentTime();

                /* (CMSPHelper::GetInstance())->GetCatalogProperty(m_progHandle, */
                /*                                                E_XCATALOG_PROP_PROGRAM_SIZE_KB, */
                /*                                                &m_activeDldContentXferEndSize); */
				(CMSPHelper::GetInstance ())->GetDPProperty (
						m_progId,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&m_activeDldContentXferEndSize);
#ifdef ENABLE_EMD_TEST
				/* Added for testing */
				/* Will be removed after testing */
				XULONG xcat_value;

				(CMSPHelper::GetInstance ())->GetCatalogProperty (
						m_progHandle,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&xcat_value);

				if (xcat_value != m_activeDldContentXferEndSize)
				{
					printf("CDownloadSession::Init property read mismatch\n");
					printf("DP: E_XCATALOG_PROP_PROGRAM_SIZE_KB %d\n", m_activeDldContentXferEndSize);
					printf("xcatalog: E_XCATALOG_PROP_PROGRAM_SIZE_KB  %d\n", xcat_value);
					/* code */
				}

#endif
            }

            m_ctmXferInProgress = FALSE;

            SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

            pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                  (MEDIA_SESSION_HANDLE) this,
                                                                  E_MSP_NOTIFY_SESSION_STOPPED,
                                                                  m_suspendReason);
            PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
            break;

        case E_CTM_TRANSFER_EV_COMPLETE:

            Log (E_LEVEL_INFO, "Stage %d got EV_COMPLETE", m_downloadStage);

            if(E_DOWNLOAD_STAGE_CONTENT == m_downloadStage)
            {/*ULive01926247: Update current time as Active Content download end time*/
                m_activeDldEndTime = (XTIME) CTime::GetCurrentTime();
                /* (CMSPHelper::GetInstance())->GetCatalogProperty(m_progHandle, */
                /*                                                E_XCATALOG_PROP_PROGRAM_SIZE_KB, */
                /*                                                &m_activeDldContentXferEndSize); */
				(CMSPHelper::GetInstance ())->GetDPProperty (
						m_progId,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&m_activeDldContentXferEndSize);
#ifdef ENABLE_EMD_TEST
				/* Added for testing */
				/* Will be removed after testing */
				XULONG xcat_value;

				(CMSPHelper::GetInstance ())->GetCatalogProperty (
						m_progHandle,
						E_XCATALOG_PROP_PROGRAM_SIZE_KB,
						&xcat_value);

				if (xcat_value != m_activeDldContentXferEndSize)
				{
					printf("CDownloadSession::Init property read mismatch\n");
					printf("DP: E_XCATALOG_PROP_PROGRAM_SIZE_KB %d\n", m_activeDldContentXferEndSize);
					printf("xcatalog: E_XCATALOG_PROP_PROGRAM_SIZE_KB  %d\n", xcat_value);
					/* code */
				}

#endif
            }

            m_ctmXferInProgress = FALSE;

            m_redirectAttempts = 0;

				(CMSPHelper::GetInstance ())->GetDPProperty (
						m_progId,
						E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
						&expectedContentSizeKB);

#ifdef ENABLE_EMD_TEST
				/* Added for testing */
				/* Will be removed after testing */
				XULONG xcat_value;

				// Get reserved disk space done at booking time from catalog
				(CMSPHelper::GetInstance ())->GetCatalogProperty (m_progHandle,
						E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
						&xcat_value);

				if (xcat_value != expectedContentSizeKB)
				{
					printf("CDownloadSession::handle ctm events property read mismatch\n");
					printf("DP: E_XCATALOG_PROP_PROGRAM_SIZE_KB %d\n", expectedContentSizeKB);
					printf("xcatalog: E_XCATALOG_PROP_PROGRAM_SIZE_KB  %d\n", xcat_value);
					/* code */
				}

#endif


            /* If reserved disk space is not equal to actual content size
               (got from TOC), then free the disk space which was reserved
                at booking time and reallocate the required disk space */
            /* CQ 956506 */
            if (expectedContentSizeKB != m_contentSizeKB) {

                Log (E_LEVEL_INFO, "Reserved Size(KB) from Catalog %d , NFF Content Size(KB) from CTM %d",
                        expectedContentSizeKB, m_contentSizeKB);

                stat = ReserveExtraDisk ();

                if (stat != MSP_STATUS_OK) {

                    m_downloadStage = E_DOWNLOAD_STAGE_JOB_XFER;
                    pResult->transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;
                    if(MSP_STATUS_OK == HandleXferComplete (E_XREC_ERR_REASON_NO_DISK))
                    {
                        notify_summary_flag = TRUE;
                    }
                    PerformActiveCompletionCleanup (notify_summary_flag);/*ULive01926247*/
                    break;
                }
            }

            if (m_isStopping) {

                SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       (MEDIA_SESSION_HANDLE) this,
                                                                        E_MSP_NOTIFY_SESSION_STOPPED,
                                                                        m_suspendReason);
                PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
                break;
            }

            switch (m_downloadStage) {

            case E_DOWNLOAD_STAGE_METADATA:

                /* CQ959171 - PDL error 200 is seen during download of assets*/
                /*If oecm file is downloaded then set the data
                    with impexp if not already set*/
                stat = SetOECMInfo ();

                if (stat)
                    break;

                // Start post processing
                status = IMPEXP_MD_StartPostProcessing (m_importHandle,
                                                        IMPEXP_SESSION_CALLBACK_ILLEGAL,
                                                        (void *) this,
                                                        XCONNECTION_INVALID);

                if (status != XSTATUS_OK) {

                    stat = MSP_STATUS_ERR;
                    Log (E_LEVEL_SEVERE, "Error %d starting post processing for session 0x%x prog id %d",
                         status, this, m_progId);
                    break;
                }

                m_downloadStage = E_DOWNLOAD_STAGE_POSTPROCESSING;
                break;

            case E_DOWNLOAD_STAGE_CONTENT:

                /* CQ1490410 */
                NotifyDownloadCompletionEvent();

                m_downloadStage = E_DOWNLOAD_STAGE_JOB_XFER;
                if(MSP_STATUS_OK == HandleXferComplete (E_XREC_ERR_REASON_OK))
                {
                    notify_summary_flag = TRUE;
                }
                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;
                PerformActiveCompletionCleanup (notify_summary_flag);/*ULive01926247*/
                break;

            default:
                Log (E_LEVEL_SEVERE, "Unexpected complete event!!!");
                break;
            }

            break;

        case E_CTM_TRANSFER_EV_ERROR:

            Log (E_LEVEL_INFO, "Stage %d got EV_ERROR %d", m_downloadStage, pEvent->xtra_data);

            switch (pEvent->xtra_data) {

            case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
            case XSTATUS_IP_ERR_CONTENT_GONE:

                // Get the redirection URL and store the same.
                if (m_redirectionURL) {

                    free (m_redirectionURL);
                    m_redirectionURL = NULL;
                }

                if (0 == strcmp ((char *)pEvent->payload, ""))
                    break;

                m_redirectionURL = (char *) malloc (IP_DEFS_MAX_HTTP_URL_LEN);
                strcpy (m_redirectionURL, (char *) pEvent->payload);
                break;

            default:
                // Do nothing...
                break;
            }
            HandleError (pEvent->xtra_data, pResult);
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::HandleIMPEXPEvents (MEDIA_SESSION_EVENT *pEvent,
                                                 MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_NOTIFY_PAYLOAD notifyPayload;
    BOOL isStopping = FALSE;

    do {

        memset (&notifyPayload, 0, sizeof (notifyPayload));
        notifyPayload.identifier = (MEDIA_SESSION_HANDLE) this;

        Log (E_LEVEL_INFO, "Rxed IMPEXP event: %d status: %d", pEvent->event, pEvent->data);

        switch (pEvent->event) {

        case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE:
            // clear the buffer on Post-Processing completion..
            // In case of error, buffer will be freed on session stop.
            if (m_oecmData) {
                free (m_oecmData);
                m_oecmData = NULL;
            }

        case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_ERROR:

            m_redirectAttempts = 0;

            if (m_isStopping) {

                SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                               E_MSP_NOTIFY_SESSION_STOPPED,
                                                                               m_suspendReason);
                PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
                break;
            }

            if (pEvent->data != XSTATUS_OK) {

                Log (E_LEVEL_SEVERE, "Error %d occured during postprocessing!!!", pEvent->data);
                HandleError (pEvent->data, pResult);
                break;
            }

            m_downloadStage = E_DOWNLOAD_STAGE_CONTENT;

            /*ULive01926247: Update current time as active content download start time*/
            m_activeDldStartTime = (XTIME) CTime::GetCurrentTime();

            (CMSPHelper::GetInstance ())->GetDPProperty (
                                                        m_progId,
                                                        E_XCATALOG_PROP_PROGRAM_SIZE_KB,
                                                        &m_activeDldContentXferStartSize);
#ifdef ENABLE_EMD_TEST
			/* Added for testing */
			/* Will be removed after testing */
		XULONG xcat_value;

			(CMSPHelper::GetInstance ())->GetCatalogProperty (
					m_progHandle,
					E_XCATALOG_PROP_PROGRAM_SIZE_KB,
					&xcat_value);

	if (xcat_value != m_activeDldContentXferStartSize)
	{
		printf("CDownloadSession::Init property read mismatch\n");
		printf("DP: E_XCATALOG_PROP_PROGRAM_SIZE_KB %d\n", m_activeDldContentXferStartSize);
		printf("xcatalog: E_XCATALOG_PROP_PROGRAM_SIZE_KB  %d\n", xcat_value);
		/* code */
	}

#endif
            /* (CMSPHelper::GetInstance())->GetCatalogProperty(m_progHandle, */
            /*                                                E_XCATALOG_PROP_PROGRAM_SIZE_KB, */
            /*                                                &m_activeDldContentXferStartSize); */

            status = CTM_SessionTransferStart (m_ctmSessionHandle,
                                               E_CTM_CONTENT_TYPE_STREAM,
                                               m_ctmXferParamsHandle,
                                               &m_ctmXferHandle);

            if (status != XSTATUS_OK) {

                stat = MSP_STATUS_ERR;
                Log (E_LEVEL_SEVERE, "Error %d occured on content download start. Session 0x%x Prog Id %d",
                     status, this, m_progId);
            }
            break;

        case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED:

            SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
            pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                 (MEDIA_SESSION_HANDLE) this,
                                                                  E_MSP_NOTIFY_SESSION_STOPPED,
                                                                  m_suspendReason);

            // We would get stopped only when stop was invoked.
            // Session is already suspended / queued in this case.
            // Just perform cleanup.
            PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
            break;

        default:
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::HandleInternalEvents (MEDIA_SESSION_EVENT *pEvent,
                                                   MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_RETRY_POLICY retryPolicy;
    MEDIA_SESSION_ALARM_EVENT alarmEvent = {0};

    do {

        switch (pEvent->event) {

        case E_MSP_EVENT_UPDATE_STATUS:

            // Copy process result from payload...
            memcpy (pResult, pEvent->payload, sizeof (MEDIA_SESSION_PROCESS_EVENT_RESULT));
            break;

        case E_MSP_EVENT_TIMER_MSG:

            memcpy (&alarmEvent, pEvent->payload, pEvent->payload_size);

            // Simply invoke session start...
            if (alarmEvent.event !=  (ULONG) E_MSP_TASK_RETRY_SESSION) {

                Abort (__FILE__, __LINE__, "Unhandled timer msg task %d", pEvent->data);
                break;
            }

            /* Invalid url is handled before switch inorder to skip Start(). */
            if(XSTATUS_IP_ERR_INVALID_URL == m_lastError)
            {
                HandleError (XSTATUS_IP_ERR_INVALID_URL, pResult);
                break;
            }

            switch (m_lastError) {

            case XSTATUS_IP_ERR_CONTENT_GONE:
            case XSTATUS_IP_ERR_OBJECT_REDIRECTED:

                m_redirectAttempts++;

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_REDIRECT_ATTEMPT,
                                                                                m_redirectAttempts);
                m_activeDldRedirectCnt++;/*ULive01926247*/
                break;

            default:
                (CMediaSessionMgr::GetInstance ())->GetProperty(E_MSP_PROP_DOWNLOAD_RETRY_POLICY,
                                                                &retryPolicy);

                if (E_MSP_RETRY_POLICY_SESSION_INTERNAL == retryPolicy) {

                    m_retryCount++;
                    SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);
                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                    E_MSP_NOTIFY_SESSION_RETRY_ATTEMPT,
                                                                                    m_retryCount);
                    m_activeDldRetryCnt++; /*ULive01926247*/

                }
                break;
            }

            Start ();
            break;

        default:

            Abort (__FILE__, __LINE__, "Unexpected internal event %d !!!", pEvent->event);
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::PopulateFLMOptList ()
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        m_flmOptList.count = 0;

        memset (&m_flmOptList.optValues[0], 0, MAX_FLM_OPT_SIZE);

        m_flmOptList.optValues[m_flmOptList.count].value = (char *) malloc (IP_DEFS_MAX_HTTP_URL_LEN);

        if (NULL == m_flmOptList.optValues[m_flmOptList.count].value) {
            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_INFO, "Memory request for storing OECM URL failed !!!");
            break;
        }

        memset ((char *)m_flmOptList.optValues[m_flmOptList.count].value, 0 , IP_DEFS_MAX_HTTP_URL_LEN);

        m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_URL;

        if (m_oecmRedirectionURL) {

            Log (E_LEVEL_INFO, "OECM Redirected URL is %s", m_oecmRedirectionURL);

            strcpy ((char*)m_flmOptList.optValues[m_flmOptList.count].value, m_oecmRedirectionURL);
        }
        else {

#ifdef ENABLE_OECM_DLD_SUPP
			/* stat = (CMSPHelper::GetInstance())->GetCatalogProperty (m_progHandle, */
			/* 		E_XCATALOG_PROP_CONTENT_OECM_URL , */
			/* 		(char*)m_flmOptList.optValues[m_flmOptList.count].value); */

			stat = (CMSPHelper::GetInstance()->GetDPProperty (m_progId,
						E_XCATALOG_PROP_CONTENT_OECM_URL,
						(char*)m_flmOptList.optValues[m_flmOptList.count].value));

			if (MSP_STATUS_OK != stat)
				break;
#endif /* ENABLE_OECM_DLD_SUPP */
            Log (E_LEVEL_INFO, "OECM URL is %s", m_flmOptList.optValues[m_flmOptList.count].value);
        }

        AddSuffixToURI((char *)m_flmOptList.optValues[m_flmOptList.count].value);
        m_flmOptList.count++;

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::HandleFLMEvents (MEDIA_SESSION_EVENT *pEvent,
                                               MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOLEAN isStopping = FALSE;
    FLM_STATUS flm_status = E_FLM_OK;
    ULONG extended_err = 0;
    XSTATUS status = XSTATUS_OK;
    IMPEXP_MD_STATE mdState;
    int i = 0;

    m_flmOptList.optValues = m_flmOptValue;

    m_flmInfoList.infoValues = m_flmInfoValue;


    do {

        switch (pEvent->event) {

            case E_MSP_EVENT_FLM_OPEN_DONE:

                if (E_FLM_OK != pEvent->data) {

                    stat = MSP_STATUS_ERR;
                    break;
                }

                m_flmHandle = pEvent->src_handle;

                if (m_isStopping) {

                    Log (E_LEVEL_INFO, "Invoke Pending Stop...");

                    flm_status = FLM_Close (m_flmHandle);

                    if (OK != flm_status) {

                        stat = MSP_STATUS_ERR;
                    }
                    break;
                }

                if (m_oecmData) {
                    stat = MSP_STATUS_ERR;
                    Log (E_LEVEL_INFO, "Memory allocated for OECM file download not freed !!!");
                    break;
                }

                m_oecmData = (unsigned char *) malloc (MAX_OECM_DATA_SIZE);

                if (NULL == m_oecmData) {
                    stat = MSP_STATUS_ERR;
                    Log (E_LEVEL_INFO, "Memory request for OECM file download failed !!!");
                    break;
                }

                stat = PopulateFLMOptList ();

                if (MSP_STATUS_OK != stat)
                    break;

                flm_status = FLM_SetOpt (m_flmHandle, &m_flmOptList);

                if (OK != flm_status) {

                    stat = MSP_STATUS_ERR;
                }

                break;

            case E_MSP_EVENT_FLM_SETOPT_DONE:

                if (E_FLM_OK != pEvent->data) {

                    stat = MSP_STATUS_ERR;
                    break;
                }

                if (m_isStopping)
                    break;

                memset ((char *)m_oecmData, 0 , MAX_OECM_DATA_SIZE);

                flm_status = FLM_ReadData (m_flmHandle, (char *)m_oecmData, MAX_OECM_DATA_SIZE);

                if (OK != flm_status) {

                    stat = MSP_STATUS_ERR;
                }

                break;

            case E_MSP_EVENT_FLM_READINFO_DONE:

                if (E_FLM_OK != pEvent->data) {

                    stat = MSP_STATUS_ERR;
                    break;
                }

                if (m_isStopping)
                    break;

                if (0 == strcmp ((char *)m_oecmRedirectionURL, "")) {

                    Log (E_LEVEL_INFO, "OECM redirection URL is NULL");
                    free (m_oecmRedirectionURL);
                    m_oecmRedirectionURL = NULL;
                }

                flm_status = FLM_Close (m_flmHandle);

                if (OK != flm_status) {

                    stat = MSP_STATUS_ERR;
                }
                break;

            case E_MSP_EVENT_FLM_READ_DATA_DONE:

                if (m_isStopping)
                    break;

                switch (pEvent->data) {

                    case E_FLM_EOF:

                        m_isOecmDldComplete = TRUE;

                        m_oecmDataSize = pEvent->xtra_data;

                        // CQ992609- Once OECM file is downloaded, reset the retry count so
                        // that for actual content we will retry for max incase
                        // of network errors.
                        Log (E_LEVEL_INFO, "OECM file download is complete, reset the retry count");

                        m_retryCount = 0;

                        SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);

                        // Free OECM Redirection URL as it is no longer needed
                        if (m_oecmRedirectionURL) {

                            free (m_oecmRedirectionURL);
                            m_oecmRedirectionURL = NULL;
                            m_redirectAttempts = 0;
                        }

                        flm_status = FLM_Close (m_flmHandle);

                        if (OK != flm_status) {

                            stat = MSP_STATUS_ERR;
                        }
                        break;

                    case E_FLM_OK:
                        // OECM data should not be > 64K, fail the download
                        extended_err = XSTATUS_IP_IMPORT_BAD_FILE;

                        SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&extended_err);

                        flm_status = FLM_Abort (m_flmHandle);

                        if (OK != flm_status) {

                            stat = MSP_STATUS_ERR;
                        }
                        break;

                    case E_FLM_HTTP_ERROR:
                        //CQ861024 : Memory to be freed in case of retry
                        // or redirection attempt.
                        if (m_oecmData) {
                            free (m_oecmData);
                            m_oecmData = NULL;
                        }

                        flm_status = FLM_GetExtendedErrorCode (m_flmHandle, (XSTATUS *)&extended_err);

                        if (XSTATUS_IP_ERR_CONTENT_NOT_FOUND == extended_err)
                            extended_err = XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND;

                        SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&extended_err);

                        if ((XSTATUS_IP_ERR_OBJECT_REDIRECTED == extended_err) ||
                            (XSTATUS_IP_ERR_CONTENT_GONE == extended_err)) {

                            // Get the redirection URL and store the same.
                            if (m_oecmRedirectionURL) {

                                free (m_oecmRedirectionURL);
                                m_oecmRedirectionURL = NULL;
                            }

                            memset (&m_flmInfoList.infoValues[0], 0, MAX_FLM_OPT_SIZE);

                            m_oecmRedirectionURL = (char *) malloc (IP_DEFS_MAX_HTTP_URL_LEN);

                            if (NULL == m_oecmRedirectionURL) {
                                stat = MSP_STATUS_ERR;
                                Log (E_LEVEL_INFO, "Memory request for storing OECM redirection url failed !!!");
                                break;
                            }

                            memset (m_oecmRedirectionURL, 0, IP_DEFS_MAX_HTTP_URL_LEN);

                            m_flmInfoList.infoValues[0].info = E_FLM_INFO_REDIRECTED_URL;

                            m_flmInfoList.infoValues[0].value = m_oecmRedirectionURL;

                            memset(m_flmInfoList.infoValues[0].value, 0, IP_DEFS_MAX_HTTP_URL_LEN);

                            m_flmInfoList.count = 1;

                            flm_status = FLM_GetInfo (m_flmHandle, &m_flmInfoList);

                            if (OK != flm_status) {

                                stat = MSP_STATUS_ERR;
                            }
                            break;
                        }

                        flm_status = FLM_Close (m_flmHandle);

                        if (OK != flm_status) {

                            stat = MSP_STATUS_ERR;
                        }

                        break;

                    case E_FLM_INTERNAL_ERROR:
                    default:
                        stat = MSP_STATUS_ERR;
                        break;

                }
                break;

            case E_MSP_EVENT_FLM_CANCEL_READ_DONE:

                if (E_FLM_OK != pEvent->data) {

                    stat = MSP_STATUS_ERR;
                    break;
                }

                flm_status = FLM_Close (m_flmHandle);

                if (OK != flm_status) {

                    stat = MSP_STATUS_ERR;
                }
                break;

            case E_MSP_EVENT_FLM_CLOSE_DONE:

                if (E_FLM_OK != pEvent->data) {

                    stat = MSP_STATUS_ERR;
                    break;
                }

                // Release memory allocated for setting flm options
                for (i = 0; i < m_flmOptList.count; i++)
                {
                    if (m_flmOptList.optValues[i].value != NULL) {
                        free (m_flmOptList.optValues[i].value);
                    }
                }

                if (m_isStopping) {

                    Log (E_LEVEL_INFO, "Stage %d got EV_STOPPED", m_downloadStage);

                    SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

                    pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                            E_MSP_NOTIFY_SESSION_STOPPED,
                                                                            m_suspendReason);
                    PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
                    break;
                }

                if (m_isOecmDldComplete) {

                    Log (E_LEVEL_INFO, "Stage %d got EV_COMPLETE", m_downloadStage);

                    if (NULL == m_oecmData) {

                        stat = MSP_STATUS_ERR;
                        break;
                    }

                    stat = SetOECMInfo ();

                    if (stat)
                        break;

                    status = IMPEXP_MD_GetState (m_importHandle, &mdState);

                    if (status != XSTATUS_OK) {

                        stat = MSP_STATUS_ERR;
                        break;
                    }

                    if ((E_IMPEXP_MD_STATE_IMPORT_DONE == mdState) ||
                         (E_IMPEXP_MD_STATE_POST_PROCESSING == mdState) ||
                          (E_IMPEXP_MD_STATE_STOPPING_PP == mdState)) {

                        m_downloadStage = E_DOWNLOAD_STAGE_POSTPROCESSING;

                        // Start post processing
                        status = IMPEXP_MD_StartPostProcessing (m_importHandle,
                                                                IMPEXP_SESSION_CALLBACK_ILLEGAL,
                                                                (void *) this,
                                                                XCONNECTION_INVALID);

                        if (status != XSTATUS_OK) {

                            stat = MSP_STATUS_ERR;
                            Log (E_LEVEL_SEVERE, "Error %d starting post processing for session 0x%x prog id %d",
                                 status, this, m_progId);
                            break;
                        }
                    }
                    else {

                        m_downloadStage = E_DOWNLOAD_STAGE_METADATA;

                        // start metadata download
                        status = CTM_SessionTransferStart (m_ctmSessionHandle,
                                                           E_CTM_CONTENT_TYPE_METADATA,
                                                           m_ctmXferParamsHandle,
                                                           &m_ctmXferHandle);
                        if (status != XSTATUS_OK) {

                            stat = MSP_STATUS_ERR;
                            Log (E_LEVEL_SEVERE, "Error %d occured on content download start. Session 0x%x Prog Id %d",
                                                 status, this, m_progId);
                        }
                    }

                    break;
                }

                if (m_lastError != XSTATUS_OK) {

                    HandleError (m_lastError, pResult);
                    break;
                }
                break;

            default:
                break;
            } /*end of switch*/

    } while (FALSE);

    if (stat) {

        Log (E_LEVEL_SEVERE, "Error %d occured on OECM download start for Session 0x%x Prog Id %d",
                                         stat, this, m_progId);
        HandleInternalError(MSP_STATUS_ERR_INTERNAL,pResult);
    }

    return stat;
}

MSP_STATUS CDownloadSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (pEvent->sess_handle != (MEDIA_SESSION_HANDLE) this) {

            Log (E_LEVEL_SEVERE, "Not meant for this session %x", pEvent->sess_handle);
            stat = MSP_STATUS_ERR;
            break;
        }

        switch (pEvent->src_type) {

        case E_EVENT_SRC_TYPE_INTERNAL:

            stat = HandleInternalEvents (pEvent, pResult);
            break;

        case E_EVENT_SRC_TYPE_CTM:

            if (pEvent->src_handle != m_ctmXferHandle) {

                Log (E_LEVEL_SEVERE, "Invalid CTM handle %x", pEvent->src_handle);
                stat = MSP_STATUS_ERR;
                break;
            }

            stat = HandleCTMEvents (pEvent, pResult);
            break;

        case E_EVENT_SRC_TYPE_IMPEXP:

            if (pEvent->src_handle != m_importHandle) {

                Log (E_LEVEL_SEVERE, "Invalid Impexp handle %x", pEvent->src_handle);
                stat = MSP_STATUS_ERR;
                break;
            }

            stat = HandleIMPEXPEvents (pEvent, pResult);
            break;

        case E_EVENT_SRC_TYPE_FLM:

            stat = HandleFLMEvents (pEvent, pResult);
            break;

        case E_EVENT_SRC_TYPE_RCM:
        default:
            break;

        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CDownloadSession::ReloadConfigParams ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS status;

    do {

        // For download sessions, progress report config.
        // parameters are the only ones that matter currently.

        if (CTM_INVALID_HANDLE_VALUE == m_ctmListenerParamsHandle)
            break;

        stat = SetCTMListenerParams ();

        if (stat != MSP_STATUS_OK) {

            break;
        }

        if (CTM_INVALID_HANDLE_VALUE == m_ctmProgressListenerHandle)
            break;

        status = CTM_LISTENER_Detach (m_ctmProgressListenerHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_INFO, "Error detaching progress listener Session 0x%x Prog Id %d Status %d",
                 this, m_progId, status);
            break;
        }

        status = CTM_LISTENER_AttachProgressListener (m_ctmXferHandle,
                                                      &(CMediaSessionEventMgr::CTMProgressNotifyFunc),
                                                      m_ctmListenerParamsHandle,
                                                      &m_ctmProgressListenerHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_INFO, "Error %d attaching progress listener Session 0x%x Prog Id %d",
                 status, this, m_progId);
            break;
        }

    } while (FALSE);

    return stat;
}

void CDownloadSession::InvalidateActiveHandles ()
{
    m_importHandle = IMPEXP_HANDLE_ILLEGAL;
    m_ctmSessionHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmSessionParamsHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmXferHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmXferParamsHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmListenerParamsHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmStateListenerHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmProgressListenerHandle = CTM_INVALID_HANDLE_VALUE;
    m_ctmXferInProgress = FALSE;
    m_flmHandle = FLM_UNVALID_HANDLE;
    m_isOecmFileXfered = FALSE;
}

MSP_STATUS CDownloadSession::PerformActiveCompletionCleanup (BOOL notify_summary_flag)
{
    XSTATUS status = XSTATUS_OK;
    MSP_STATUS stat = MSP_STATUS_ERR;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;

    do {
        if(TRUE == notify_summary_flag)
        {/*ULive01926247*/
            NotifyActiveDownloadSummary();
            ResetActiveDldParams();
        }

        if (m_ctmProgressListenerHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_LISTENER_Detach (m_ctmProgressListenerHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_ctmStateListenerHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_LISTENER_Detach (m_ctmStateListenerHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_ctmListenerParamsHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_LISTENER_RequestParamsDestroy (m_ctmListenerParamsHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_ctmXferParamsHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_TransferParamsDestroy (m_ctmXferParamsHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_ctmSessionHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_SessionClose (m_ctmSessionHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_ctmSessionParamsHandle != CTM_INVALID_HANDLE_VALUE)
            status = CTM_SessionParamsDestroy (m_ctmSessionParamsHandle);

        if (status != XSTATUS_OK)
            break;

        if (m_importHandle != IMPEXP_HANDLE_ILLEGAL)
            status = IMPEXP_SessionEnd (m_importHandle);

        if (status != XSTATUS_OK)
            break;

        InvalidateActiveHandles ();

        m_downloadStage = E_DOWNLOAD_STAGE_IDLE;

        srcParams.src_lifetime = E_LIFETIME_ACTIVE_DURATION;
        (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSessionEventSources (
                                                    ((MEDIA_SESSION_HANDLE) this),
                                                    srcParams);
        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (status)
        Log (E_LEVEL_SEVERE, "Unexpected error  %d in cleanup of session %x", status, this);

    return stat;
}

MSP_STATUS CDownloadSession::HandleInternalError (MSP_STATUS error, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    // To be done...
    Abort (__FILE__, __LINE__, "Internal error %d occured !!!", error);
    return MSP_STATUS_OK;
}

MSP_STATUS CDownloadSession::HandleError (ULONG error, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    SESSION_ERROR_TYE errorType;
    BOOL isStopping = FALSE;
    XRECORD_REASON errReason;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;
    ULONG maxRetryCount, retryTimeInterval;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    MSP_RETRY_POLICY retryPolicy;
    BOOL setAlarm = FALSE;
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;
    BOOL notify_summary_flag = FALSE; /*ULive01926247*/
    do {

        if (m_isStopping) {

            // Ignore errors when the download is actually stopped
            // This would provide additional headaches to session mgr & application especially.
            // No harm in actually ignoring the same. We expect to get the same error again on
            // retrying @ maximum...

            SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
            pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                    (MEDIA_SESSION_HANDLE) this,
                                                                    E_MSP_NOTIFY_SESSION_STOPPED,
                                                                    m_suspendReason);
            // Mandatory... :-)
            PerformActiveCompletionCleanup (TRUE);/*ULive01926247*/
            break;
        }

        errorType = GetErrorType ((XSTATUS)error);
        Log (E_LEVEL_INFO, "Err=%d Type=%d", error, errorType);

        if (E_SESSION_ERROR_TYPE_NONE == errorType)
            break;

        // Regardless of the stage of download, error handling is the same.

        m_ctmXferInProgress = FALSE;

        SetProperty (E_SESSION_PROP_LAST_ERROR, &error);

        pResult->transfer_event = E_SESSION_TRANSFER_EVENT_ERROR_OCCURED;
        pResult->error_type = errorType;

        switch (errorType) {

        case E_SESSION_ERROR_TYPE_NON_RETRYABLE:

            suspendReason = E_SUSPEND_REASON_NON_RETRYABLE_ERROR;
            SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       (MEDIA_SESSION_HANDLE) this,
                                                                       E_MSP_NOTIFY_SESSION_STOPPED,
                                                                       m_suspendReason);
            notify_summary_flag = TRUE;/*ULive01926247*/
            break;

        case E_SESSION_ERROR_TYPE_INTERNAL_NON_RECOVERABLE:

            stat = HandleInternalError (MSP_STATUS_ERR_INTERNAL, pResult);
            break;

        case E_SESSION_ERROR_TYPE_FATAL:
            errReason = GetErrorReason (error);
            stat = HandleXferComplete (errReason);
            if(MSP_STATUS_OK == stat)
            {/*ULive01926247*/
                notify_summary_flag = TRUE;
            }
            break;

        case E_SESSION_ERROR_TYPE_RETRYABLE:

            (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_RETRY_COUNT, &maxRetryCount);

            (CMediaSessionMgr::GetInstance ())->GetProperty(E_MSP_PROP_DOWNLOAD_RETRY_POLICY, &retryPolicy);

            if ((E_MSP_RETRY_POLICY_SESSION_EXTERNAL == retryPolicy) &&
                ((XSTATUS_IP_ERR_OBJECT_REDIRECTED != (XSTATUS)error) &&
                 (XSTATUS_IP_ERR_CONTENT_GONE != (XSTATUS)error))) {

                m_retryCount++;
                SetProperty (E_SESSION_PROP_RETRY_ATTEMPT, &m_retryCount);

                m_activeDldRetryCnt++; /*ULive01926247*/

            }

            /* CQ992609 - Max retries reached but redirected URL is set on last retry,
               so retry with Redirected URL */
            if ((m_retryCount >= maxRetryCount) && (NULL == m_redirectionURL) &&
                  (NULL == m_oecmRedirectionURL)) {

                // Suspend session now...
                suspendReason = E_SUSPEND_REASON_STOPPED_RETRY_FAILED;
                SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_STOPPED,
                                                                                m_suspendReason);
                notify_summary_flag = TRUE;/*ULive01926247*/

                break;
            }

            // Say no error to manager in case we are still retrying...
            pResult->error_type = E_SESSION_ERROR_TYPE_NONE;

            // For redirect error's, do an immediate retry...

            switch (m_lastError) {

            case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
            case XSTATUS_IP_ERR_CONTENT_GONE:

                retryTimeInterval = 0;
                setAlarm = TRUE;
                break;

            default:

                if (retryPolicy == E_MSP_RETRY_POLICY_SESSION_EXTERNAL) {
                    // Suspend session now...
                    suspendReason = E_SUSPEND_REASON_RECOVERABLE_ERROR;

                    SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

                    pResult->error_type = E_SESSION_ERROR_TYPE_RETRYABLE;

                    /* Notify client with no of attempts done to initiate dld  */
                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                    E_MSP_NOTIFY_SESSION_RETRY_ATTEMPT,
                                                                                    m_retryCount);
                    break;
                }

                (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_RETRY_TIME_INTERVAL, &retryTimeInterval);

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_WAITING_FOR_RETRY,
                                                                                retryTimeInterval);
                notify_summary_flag = FALSE; /*ULive01926247: Do not notify active summary download, since we session is not stopped/completed*/
                setAlarm = TRUE;
                break;
            }

            /* alarm has to be set only for redirection urls and
                session internal retry policy...*/
            if (setAlarm == TRUE) {

                alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

                   if (NULL == alarmEvent) {
                       Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");
                       break;
                   }

                    alarmEvent->event = (ULONG)E_MSP_TASK_RETRY_SESSION;
                    alarmEvent->data = 0;
                    alarmEvent->session_handle = (MEDIA_SESSION_HANDLE) this;

                (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) CTime::GetCurrentTime () + (XDURATION) retryTimeInterval),
                                                                                                          alarmEvent,
                                                                                                          &alarmHandle);


                if (alarmHandle == INVALID_HANDLE_VALUE)
                    Abort (__FILE__, __LINE__, "Error registering alarm !!!");

            }
            break;

        default:
            Abort (__FILE__, __LINE__, "Unhandled error type %d", errorType);
            break;
        }

        // Mandatory... :-)
        // Retries are simply a case of internal start calls...
        PerformActiveCompletionCleanup (notify_summary_flag);/*ULive01926247*/

    } while (FALSE);

    return stat;
}

XRECORD_REASON CDownloadSession::GetErrorReason (XSTATUS error)
{
    XRECORD_REASON errReason = E_XREC_ERR_REASON_OK;

    switch (error) {

    case XSTATUS_IP_IMPORT_BAD_FILE:
        errReason = E_XREC_ERR_IP_IMPORT_BAD_FILE;
        break;

    case XSTATUS_IP_ERR_CONTENT_GONE:
        errReason = E_XREC_ERR_IP_CONTENT_GONE;
        break;

    case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
        errReason = E_XREC_ERR_IP_CONTENT_NOT_FOUND;
        break;

    case XSTATUS_IP_ERR_INVALID_URL:
        errReason = E_XREC_ERR_IP_INVALID_URL;
        break;

    case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
        errReason = E_XREC_ERR_IP_OBJECT_REDIRECTED;
        break;

    case XSTATUS_IP_ERR_CA_BAD_CARD:
        errReason = E_XREC_ERR_IP_CA_BAD_CARD;
        break;

    case XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND:
        errReason = E_XREC_ERR_IP_CA_CONTENT_NOT_FOUND;
        break;

    case XSTATUS_IP_ERR_CA_CONTENT_ERROR:
        errReason = E_XREC_ERR_IP_CA_CONTENT_ERROR;
        break;

    case XSTATUS_IP_ERR_CA_INTERNAL:
        errReason = E_XREC_ERR_IP_ERR_CA_INTERNAL;
        break;

#ifdef ENABLE_NON_RETRYABLE_ERROR_TO_FATAL_SUPP
    case XSTATUS_IP_ERR_BAD_REQUEST:
        errReason = E_XREC_ERR_IP_HTTP_BAD_REQUEST;
        break;

    case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
        errReason = E_XREC_ERR_IP_ACCESS_DENIED;
        break;

    case XSTATUS_IP_ERR_PROTO_ERROR:
        errReason = E_XREC_ERR_IP_HTTP_PROTOCOL_ERR;
        break;

    case XSTATUS_IP_ERR_NO_DATA:
        errReason = E_XREC_ERR_IP_NO_DATA;
        break;
#endif /* ENABLE_NON_RETRYABLE_ERROR_TO_FATAL_SUPP */

    case XSTATUS_IP_ERR_FILE_ERROR:
        errReason = E_XREC_ERR_REASON_FILE_ERROR;
        break;

    case XSTATUS_IP_FATAL_DOWNLOAD_ERROR:
        errReason = E_XREC_ERR_REASON_UNKNOWN;
        break;

    /*  CR976904 - Error codes related to incorrect MetaData file */
    case XSTATUS_FILE_ERR_METADATA_WRONG_EVENT:
        errReason = E_XREC_ERR_FILE_METADATA_WRONG_EVENT;
        break;

    case XSTATUS_FILE_ERR_METADATA_WRONG_PACKET:
        errReason = E_XREC_ERR_FILE_METADATA_WRONG_PACKET;
        break;

    case XSTATUS_FILE_ERR_METADATA_WRONG_TIME:
        errReason = E_XREC_ERR_FILE_METADATA_WRONG_TIME;
        break;

    case XSTATUS_FILE_ERR_METADATA_OUT_OF_ORDER:
        errReason = E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER;
        break;

    case XSTATUS_FILE_ERR_METADATA_MISSING_EVENT:
        errReason = E_XREC_ERR_FILE_METADATA_MISSING_EVENT;
        break;

    case XSTATUS_FILE_ERR_METADATA_UNEXPECTED_EVENT:
        errReason = E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT;
        break;

    case XSTATUS_FILE_ERR_METADATA_INVALID_PARAM:
        errReason = E_XREC_ERR_FILE_METADATA_INVALID_PARAM;
        break;

    /* CQ1117466 */
    case XSTATUS_IP_ERR_CA_SCRAMBLING_INFO:
        errReason = E_XREC_ERR_IP_CA_SCRAMBLING_INFO;
        break;

    // Adding the XSTATUS_IP_ERR_INTERNAL to list of Known errors		
    case XSTATUS_IP_ERR_INTERNAL:
        errReason = E_XREC_ERR_IP_ERROR_UNSPECIFIED;
        break;

    default:
        break;
    }

    return errReason;
}

SESSION_ERROR_TYE CDownloadSession::GetErrorType (XSTATUS error)
{
    SESSION_ERROR_TYE errorType;

    switch (error) {

    case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
    case XSTATUS_IP_ERR_CONTENT_GONE:

        errorType = E_SESSION_ERROR_TYPE_FATAL;

        if ((m_redirectionURL && (m_redirectAttempts < MAX_DOWNLOAD_REDIRECT_ATTEMPTS)) ||
             (m_oecmRedirectionURL && (m_redirectAttempts < MAX_DOWNLOAD_REDIRECT_ATTEMPTS))) {

            // Only when URL is set, it is a retryable error.
            errorType = E_SESSION_ERROR_TYPE_RETRYABLE;
        }
        break;

    case XSTATUS_IP_IMPORT_BAD_FILE:
    case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
    case XSTATUS_IP_ERR_INVALID_URL:
    case XSTATUS_IP_ERR_CA_BAD_CARD:
    case XSTATUS_IP_ERR_CA_CONTENT_ERROR:
    case XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND:
    case XSTATUS_IP_ERR_CA_INTERNAL:
    case XSTATUS_IP_ERR_FILE_ERROR:
    case XSTATUS_IP_FATAL_DOWNLOAD_ERROR:

    /*  CR976904 - Error codes related to incorrect MetaData file */
    case XSTATUS_FILE_ERR_METADATA_WRONG_EVENT:
    case XSTATUS_FILE_ERR_METADATA_WRONG_PACKET:
    case XSTATUS_FILE_ERR_METADATA_WRONG_TIME:
    case XSTATUS_FILE_ERR_METADATA_OUT_OF_ORDER:
    case XSTATUS_FILE_ERR_METADATA_MISSING_EVENT:
    case XSTATUS_FILE_ERR_METADATA_UNEXPECTED_EVENT:
    case XSTATUS_FILE_ERR_METADATA_INVALID_PARAM:

    /* CQ1117466 */
    case XSTATUS_IP_ERR_CA_SCRAMBLING_INFO:
        errorType = E_SESSION_ERROR_TYPE_FATAL;
        break;

    case XSTATUS_IP_ERR_INTERNAL:
        // This was earlier E_SESSION_ERROR_TYPE_INTERNAL_NON_RECOVERABLE. 
        // Based on Request from Customer, changing the Ir-Recoverable Error to a Failed Error 
        errorType = E_SESSION_ERROR_TYPE_FATAL;
        break;

    case XSTATUS_IP_ERR_BAD_REQUEST:
    case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
    case XSTATUS_IP_ERR_PROTO_ERROR:
    case XSTATUS_IP_ERR_NO_DATA:
#ifdef ENABLE_NON_RETRYABLE_ERROR_TO_FATAL_SUPP
        errorType = E_SESSION_ERROR_TYPE_FATAL;
#else
        errorType = E_SESSION_ERROR_TYPE_NON_RETRYABLE;
#endif /* ENABLE_NON_RETRYABLE_ERROR_TO_FATAL_SUPP */
        break;

    case XSTATUS_IP_ERR_NAME_LOOKUP_FAILED:
    case XSTATUS_IP_ERR_CONNECTION_ERROR:
    case XSTATUS_IP_ERR_TCP_ERROR:
    case XSTATUS_IP_ERR_SERVER_ERROR:
    case XSTATUS_IP_ERR_UNSPECIFIED:
    case XSTATUS_IP_ERR_CONNECTION_REFUSED:

    // Systematic retryables are "Retryable" from session perspective.
    case XSTATUS_IP_ERR_IP_NETWORK_DOWN:
    case XSTATUS_IP_ERR_SMARTCARD_ERROR:

    // Case of timeout's etc could carry the same error status.
    // If stop was invoked by MSP, we wouldn't get to this part.
    case XSTATUS_IP_USER_ABORT:
    default:

        errorType = E_SESSION_ERROR_TYPE_RETRYABLE;
        break;
    }

    return errorType;
}

/* CR1490410 */
void CDownloadSession::CheckAndResetPlaybackNotifedStatus (BOOL isReadyForPlayback,
                                                           BOOL isReadyForPBNotified)
{
#ifdef ENABLE_REPG_SUPPORT

    XBOOL isPlaybackNotified = XFALSE;
    if(isReadyForPlayback == XFALSE && isReadyForPBNotified == XTRUE)
    {
        (CMSPHelper::GetInstance ())->SetCatalogProperty (
                                                        m_progHandle,
                                                        E_XCATALOG_PROP_READY_FOR_PLAYBACK_NOTIFIED,
                                                        &isPlaybackNotified);
    }
#endif /* ENABLE_REPG_SUPPORT */
}

void CDownloadSession::NotifyReadyForPBStatus (BOOL isReadyForPlayback,
                                               BOOL isReadyForPBNotified)
{
#ifdef ENABLE_REPG_SUPPORT

    MSP_READY_FOR_PLAYBACK_REASON playbackStatus;
    XBOOL isPlaybackNotified = XTRUE;


    if (isReadyForPBNotified == FALSE && isReadyForPlayback == TRUE) {

            playbackStatus = MSP_REASON_ENOUGH_CONTENT;
            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                    (MEDIA_SESSION_HANDLE) this,
                                                    E_MSP_NOTIFY_SESSION_READY_FOR_PLAYBACK,
                                                    (ULONG)playbackStatus);

            (CMSPHelper::GetInstance ())->SetCatalogProperty (
                                                    m_progHandle,
                                                    E_XCATALOG_PROP_READY_FOR_PLAYBACK_NOTIFIED,
                                                    &isPlaybackNotified);
    }
#endif /* ENABLE_REPG_SUPPORT */
}

void CDownloadSession::NotifyDownloadProgressEvent (void)
{
#ifdef ENABLE_REPG_SUPPORT

    BOOL isReadyForPBNotified = FALSE;
    BOOL isREPGBokedForViewing = FALSE;
    BOOL isReadyForPlayback = FALSE;
    E_XPROGRAM_DOWNLOAD_PROGRESS_NOTIFY_TYPE notifyType;


    XSETUP_GetDownloadProgressNotifyType(&notifyType);

    (CMSPHelper::GetInstance ())->GetCatalogProperty (m_progHandle,
                                                      E_XCATALOG_PROP_IS_REPG_BOOKED_FOR_VIEWING,
                                                      &isREPGBokedForViewing);


    if ((FALSE == isREPGBokedForViewing)
        && (E_XPROGRAM_DOWNLOAD_PROGRESS_NOTIFY_TYPE_READY_FOR_PLAYBACK == notifyType))
    {

        (CMSPHelper::GetInstance ())->GetCatalogProperty (m_progHandle,
                                                          E_XCATALOG_PROP_READY_FOR_PLAYBACK,
                                                          &isReadyForPlayback);

        (CMSPHelper::GetInstance ())->GetCatalogProperty (m_progHandle,
                                                          E_XCATALOG_PROP_READY_FOR_PLAYBACK_NOTIFIED,
                                                          &isReadyForPBNotified);

        CheckAndResetPlaybackNotifedStatus(isReadyForPlayback, isReadyForPBNotified);
        NotifyReadyForPBStatus(isReadyForPlayback, isReadyForPBNotified);
    }

#endif /* ENABLE_REPG_SUPPORT */

}

void CDownloadSession::NotifyDownloadCompletionEvent (void)
{
#ifdef ENABLE_REPG_SUPPORT
    MSP_READY_FOR_PLAYBACK_REASON playbackStatus;
    BOOL isREPGBokedForViewing = FALSE;
    E_XPROGRAM_DOWNLOAD_PROGRESS_NOTIFY_TYPE notifyType;

    XSETUP_GetDownloadProgressNotifyType(&notifyType);
    (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                  m_progHandle,
                                                  E_XCATALOG_PROP_IS_REPG_BOOKED_FOR_VIEWING,
                                                  &isREPGBokedForViewing);

    if ((E_XPROGRAM_DOWNLOAD_PROGRESS_NOTIFY_TYPE_DOWNLOAD_COMPLETE == notifyType)
        && (FALSE == isREPGBokedForViewing))
    {

        playbackStatus = MSP_REASON_DOWNLOAD_COMPLETE;
        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((
                                                        MEDIA_SESSION_HANDLE) this,
                                                        E_MSP_NOTIFY_SESSION_READY_FOR_PLAYBACK,
                                                        (ULONG)playbackStatus);

    }

#endif /* ENABLE_REPG_SUPPORT */
}

void CDownloadSession::ResetActiveDldParams(void)
{/*ULive01926247: Reset Active Download Session Summary parameters*/
    memset (&m_activeDldStartTime, 0, sizeof (m_activeDldStartTime));
    m_activeDldStartTime.time = 0;
    m_activeDldStartTime.milli = 0;

    memset (&m_activeDldEndTime, 0, sizeof (m_activeDldEndTime));
    m_activeDldEndTime.time = 0;
    m_activeDldEndTime.milli = 0;

    m_activeDldRedirectCnt = 0;
    m_activeDldRetryCnt = 0;
    m_activeDldContentXferStartSize = 0;
    m_activeDldContentXferEndSize = 0;
}

void CDownloadSession::NotifyActiveDownloadSummary(void)
{/*ULive01926247*/
    MSP_SESSION_ACTIVE_SUMMARY active_summary;

    /*Reference: Post Active Download summary notification after every STOP & COMPLETE notifications.
      In case of MD downloads, below values will not be updated and hence set to zero and have
      valid information during content download stage. */

    /*Copy Session Type information*/
    active_summary.session_type = E_CDL_MEDIA_SESSION;

    /*Copy Active Download Start Time Summary*/
    memcpy(&(active_summary.info.download_session.dld_start_time), &(m_activeDldStartTime), sizeof(XTIME));
    /*Copy Active Download End Time Summary*/
    memcpy(&(active_summary.info.download_session.dld_end_time), &(m_activeDldEndTime), sizeof(XTIME));

    /*Copy Active Content DownloadSize Summary*/
    if(m_activeDldContentXferEndSize >= m_activeDldContentXferStartSize)
        active_summary.info.download_session.dld_size = (m_activeDldContentXferEndSize - m_activeDldContentXferStartSize);
    else
        active_summary.info.download_session.dld_size = 0;

    /*Copy number the number of retry attempts occurred during the active download session*/
    active_summary.info.download_session.dld_retry_count = m_activeDldRetryCnt;
    /*Copy number the number of redirect attempts occurred during the active download session*/
    active_summary.info.download_session.dld_redirect_count = m_activeDldRedirectCnt;

    /*Copy downloaded content's transfer rate in kbps*/
    active_summary.info.download_session.dld_xfer_rate = GetActiveDldContentXferRate();

    Log(E_LEVEL_INFO,"Download Summary[ContentSize:%ld,TransferRate:%d,RetryCount:%ld,RedirectCount:%ld]",
        active_summary.info.download_session.dld_size, active_summary.info.download_session.dld_xfer_rate,
        m_activeDldRetryCnt, m_activeDldRedirectCnt);

    (CMediaSessionNotificationMgr::GetInstance())->NotifyClients((MEDIA_SESSION_HANDLE) this,
                                                                  E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY,
                                                                 (ULONG)(&active_summary));
}

ULONG CDownloadSession::GetActiveDldContentXferRate(void)
{/*ULive01926247*/
    ULONG activeDldXferRate = 0;
    XULONG deltaSeconds = 0, deltaMSeconds = 0;
#ifdef MW_CORE
    long long deltaXferSize64 = 0, deltaMSeconds64 = 0;
#else
    ULONG deltaXferSize = 0;
#endif

    /*Calculate downloaded cotent's delta size*/
    if(m_activeDldContentXferEndSize >= m_activeDldContentXferStartSize)
    {
#ifdef MW_CORE
        deltaXferSize64 = (long long)(((long long)KILO_BYTE) * ((long long)(m_activeDldContentXferEndSize - m_activeDldContentXferStartSize)));
#else
        deltaXferSize = m_activeDldContentXferEndSize - m_activeDldContentXferStartSize;
#endif
    }

    /*Calculate downloaded content's delta time*/
    if(m_activeDldEndTime.time >= m_activeDldStartTime.time)
        deltaSeconds = (m_activeDldEndTime.time - m_activeDldStartTime.time);

    if(m_activeDldEndTime.milli >= m_activeDldStartTime.milli) /*Comparision of time which is in milli*/
    {
        deltaMSeconds = (m_activeDldEndTime.milli - m_activeDldStartTime.milli);
    }
    else
    {
        deltaSeconds --;
        deltaMSeconds = (m_activeDldEndTime.milli + MILLI_PER_SEC) - m_activeDldStartTime.milli;
    }

#ifdef MW_CORE
    deltaMSeconds64 = (long long)( (((long long)deltaSeconds) * ((long long)MILLI_PER_SEC)) + ((long long)deltaMSeconds));

    /*Calculate downloaded content's transfer rate (bytes per milli sec)*/
    if(0 != deltaMSeconds64)
        activeDldXferRate = deltaXferSize64 / deltaMSeconds64;
#else
    deltaSeconds = (deltaSeconds + (deltaMSeconds / MILLI_PER_SEC));

    /*Calculate downloaded content's transfer rate (KBps)*/
    if(0 != deltaSeconds)
        activeDldXferRate = deltaXferSize / deltaSeconds;
#endif
    return activeDldXferRate;
}
