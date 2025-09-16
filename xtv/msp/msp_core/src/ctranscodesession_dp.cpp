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
*  Project Name         :   Transcoding
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   ctranscodesession.cpp
*  Author               :   Divya K.V.
*  Originated           :   28/06/2013
*
*  Description          :   Implementation of class CTranscodeSession.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  June 28, 2013        1.00        Divya           Initial version
*
******************************************************************************/
#include "cmsphelper.hpp"
#include "ctranscodesession.hpp"
#include "cmediasessionmgr.hpp"
#include "cmediasessioneventmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

#define NUMBER_OF_TRANSCODE_PROPERTIES_REQUIRED_ON_INIT 7

CTranscodeSession::CTranscodeSession ()
                : CMediaSession ("TRANSCODE")
{
    m_sessionType = E_TRANSCODE_MEDIA_SESSION;
    m_lastError = XSTATUS_OK;
    m_srcProgId = INVALID_PROG_ID;
    m_transformProgId = INVALID_PROG_ID;
    m_srcProgHandle = INVALID_PROG_HANDLE;
    m_transformProgHandle = INVALID_PROG_HANDLE;
    m_playerHandle = PLAYER_INVALID_SESSION_HANDLE;
    m_contextHandle = INVALID_HANDLE_VALUE;
    m_playerErrorReason = PLAYER_ERROR_REASON_OK;
    m_transcodeStatus = E_TRANSCODE_STATUS_UNDEFINED;
    memset (&m_startTime, 0, sizeof (m_startTime));
    m_startTime.time = 0;
    m_startTime.milli = 0;
    m_isToBeStarted = FALSE;
    m_isToBeDeleted = FALSE;
    m_isStopping = FALSE;
    m_contextId = 0;
    m_profileId = 0;
    m_listPosn = 0;
    m_resumeOrder = 0;
    memset (&m_activeTranscodeStartTime, 0, sizeof (m_activeTranscodeStartTime));
    memset (&m_activeTranscodeEndTime, 0, sizeof (m_activeTranscodeEndTime));/*ULive01926247*/
}

CTranscodeSession::~CTranscodeSession ()
{
    Log (E_LEVEL_INFO, "Transcode Session 0x%x destroyed!!!", this);

    (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSession ((MEDIA_SESSION_HANDLE) this);

    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                    E_MSP_NOTIFY_SESSION_DESTROYED,
                                                                    0);
}

MSP_STATUS CTranscodeSession::CreateContextId ()
{
    STATUS stat = OK;
    MSP_STATUS msp_stat = MSP_STATUS_ERR;
    CONTEXT context;

    stat = APICreateContext(FEATURE_ID_SYNC_AND_GO, 0, &m_contextId);

    if(OK == stat) {

        context.transcoder_context.transcoding_profile_id = m_profileId;

        stat = APIUpdateContext(m_contextId, &context, CONTEXT_TYPE_TRANSCODER);

        if(OK == stat) {

            msp_stat = MSP_STATUS_OK;
        }
    }

    return msp_stat;
}

void CTranscodeSession::InvalidateActiveHandles ()
{
    //reset the handles....
    m_playerHandle = PLAYER_INVALID_SESSION_HANDLE;
    m_transcodeStatus = E_TRANSCODE_STATUS_UNDEFINED;
    m_playerErrorReason = PLAYER_ERROR_REASON_OK;
    m_contextId = 0;
}

MSP_STATUS CTranscodeSession::Init (PVOID pInitParams)
{
    MSP_STATUS stat;
    TRANSCODE_SESSION_INIT_PARAMS *pTranscodeParams;

    do {

        pTranscodeParams = (TRANSCODE_SESSION_INIT_PARAMS *)pInitParams;

        // Store the profile ID
        m_profileId = pTranscodeParams->profile_id;

        m_sessionConfigInfo = pTranscodeParams->config_info;

        // convert content identifer  to program Ids
        stat = (CMSPHelper::GetInstance ())->GetProgId (
                                                      &m_srcProgId,
                                                      pTranscodeParams->src_content_identifier);
        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_INFO, "Get content reference failed for content_identifier %s",
                               pTranscodeParams->src_content_identifier);
            break;
        }

        stat = (CMSPHelper::GetInstance ())->GetProgId (
                                                      &m_transformProgId,
                                                      pTranscodeParams->dest_content_identifier);
        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_INFO, "Get content reference failed for content_identifier %s",
                                pTranscodeParams->dest_content_identifier);
            break;
        }
#if 1
        //  Get src_program_handle based on m_srcProgId from xcatalog
        stat = (CMSPHelper::GetInstance ())->GetProgHandleFromProgId (m_srcProgId, &m_srcProgHandle);

        if (stat != MSP_STATUS_OK)
            break;


        //  Get program_handle based on m_transformProgId from xcatalog
        stat = (CMSPHelper::GetInstance ())->GetProgHandleFromProgId (m_transformProgId, &m_transformProgHandle);

        if (stat != MSP_STATUS_OK)
            break;
#endif
        stat = (CMSPHelper::GetInstance ())->GetDPProperty (
                                                m_srcProgId,
                                                E_XCATALOG_PROP_BOOKING_CLIENT_ID,
                                                &m_clientId);

        if (stat != MSP_STATUS_OK)
            break;

        if (E_INIT_TYPE_REBOOT == pTranscodeParams->init_type) {
            ULONG                       offset = 0;
            SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;
            DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
            DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
            ULONG                       pvr_prop_id[NUMBER_OF_TRANSCODE_PROPERTIES_REQUIRED_ON_INIT]
                                                                = INITIALIZE_EMD_PLANNER_PROP;
            DBP_CONTENT_PROPERTY        filter_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
            DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[NUMBER_OF_TRANSCODE_PROPERTIES_REQUIRED_ON_INIT]
                                                                = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
            /* Initialize the required properties to be read from DP */
            content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_SESSION_STATE),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_LIST_POSITION),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS),
                                content_request.content_req_prop.num_props);
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE,
                                E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR),
                                content_request.content_req_prop.num_props);

             content_request.num_of_req_results = 1;
             /* Initialize the filter properties for transcode id */
             DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
                        m_transformProgId, content_request.filter_content.num_of_properties);
             content_request.filter_content.content_property = &filter_property[0];

             /* Initialize the result properties. here 'offset' is dummy */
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
                                            &m_sessionConfigInfo, offset);
             DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                                            &m_lastError, offset);

             system_status = DP_DB_GetContent(PVRDB_DB_TYPE_TRANSCODE,
                                            &content_request, &content_result);

             //If content streaming is going on and transcoding is booked,
             // then last error will be set to Decoder unavailable.
             // If box is rebooted before the transcoding is started then last error remains same
             // So resetting the last_error to 0
            if (XSTATUS_TRANSCODE_ERR_DECODER_UNAVAILABLE == m_lastError) {

                m_lastError = XSTATUS_OK;
                SetProperty(E_SESSION_PROP_LAST_ERROR, &m_lastError);
            }

           Log (E_LEVEL_INFO,"\n New Transcode Session\n"
                           "Prog Id: 0x%x \n"
                           "State: %d \n"
                           "Posn: %d \n"
                           "Resume Order: %d \n"
                           "Susp Reason: %d \n"
                           "To be started: %d \n",
                           m_transformProgId,
                           m_sessionState,
                           m_listPosn,
                           m_resumeOrder,
                           m_suspendReason,
                           m_isToBeStarted);
            break;
        }

        (CMSPHelper::GetInstance ())->SetDPProperty (m_transformProgId,
                                                 E_XCATALOG_PROP_MSP_SESSION_TYPE,
                                                 &m_sessionType);

        (CMSPHelper::GetInstance ())->SetDPProperty (m_transformProgId,
                                                 E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                 &m_sessionConfigInfo);
    }while(FALSE);

    Log (E_LEVEL_INFO,"\n New Transcode Session\n"
                        "src Prog Id: %d \n"
                        "dest Prog Id: %d \n"
                        "State: %d \n"
                        "Posn: %d \n"
                        "Susp Reason: %d \n"
                        "To be started: %d \n",
                        m_srcProgId,
                        m_transformProgId,
                        m_sessionState,
                        m_listPosn,
                        m_suspendReason,
                        m_isToBeStarted);

    return stat;
}

MSP_STATUS CTranscodeSession::Start ()
{
    STATUS status = OK;
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isToBeStarted = FALSE;
    MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
    PLAYER_SESSION_START_PARAM transcodeParam;

    do {

        SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);

        Log (E_LEVEL_INFO, "Transcode Session start invoked 0x%x  progHandle:  0x%x", this, m_transformProgHandle);

        // change the suspend reason to unknown as are starting the session
        SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        memset (transcodeParam.content_id, 0, sizeof (transcodeParam.content_id));

        stat = (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                                                    m_srcProgId,
                                                                    transcodeParam.content_id,
                                                                    sizeof(transcodeParam.content_id));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : 0x%x ", m_srcProgId);
            break;
        }

        memset (transcodeParam.start_param.transcode.dest_content_id,
                0,
                sizeof (transcodeParam.start_param.transcode.dest_content_id));

        stat = (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                                                     m_transformProgId,
                                                                     transcodeParam.start_param.transcode.dest_content_id,
                                                                     sizeof(transcodeParam.start_param.transcode.dest_content_id));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : 0x%x ", m_transformProgId);
            break;
        }

        if (MSP_STATUS_OK != stat)
            break;

        stat = CreateContextId ();

        if(MSP_STATUS_OK != stat) {

            Log (E_LEVEL_INFO, "Context creation failed for progId : 0x%x ", m_transformProgId);
            break;
        }

        transcodeParam.play_type = PLAYER_TYPE_SIDELOADING;
        transcodeParam.context_id = m_contextId;
        transcodeParam.session_user_data = (ULONG)this;
        /* src and dest content ids already set */

        status = PLAYER_StartSession (transcodeParam, &m_playerHandle);

        if (PLAYER_STATUS_OK != status && PLAYER_STATUS_ASYNCHRONOUS != status) {

            stat = ConvertPlayerErrToMSPStatus (status);
            Log (E_LEVEL_INFO, " PLAYER_StartSession fails for transcode session 0x%x, player_status = %u ",
                    this, status);
            break;
        }

        // Suppress start notification if session is already active.
        if (m_sessionState != E_SESSION_STATE_ACTIVE) {
            /*ULive01926247: Update current time as active content transcode start time*/
            m_activeTranscodeStartTime = (XTIME) CTime::GetCurrentTime();

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                (MEDIA_SESSION_HANDLE) this,
                                                                E_MSP_NOTIFY_SESSION_STARTED,
                                                                0);
        }

    }while (FALSE);

    if (stat) {
        (void)APIDestroyContext (m_contextId);
        InvalidateActiveHandles ();
    }
    Log (E_LEVEL_INFO, "Session start status 0x%x ", stat);

    return stat;
}

MSP_STATUS CTranscodeSession::Stop ()
{
    STATUS status;
    BOOL isStopping = TRUE;
    MSP_STATUS stat = MSP_STATUS_ASYNC;
    PLAYER_STOP_REASON playerStopReason;

    do {
        Log (E_LEVEL_INFO, "Transcode Session stop invoked 0x%x  progHandle: 0x%x", this, m_transformProgHandle);

        // Cancel registered alarms on trying to suspend a session
        (CMediaSessionAlarmMgr::GetInstance ())->CancelAlarm ((MEDIA_SESSION_HANDLE) this,
                                                               TRUE);

        if (m_sessionState != E_SESSION_STATE_ACTIVE && m_sessionState != E_SESSION_STATE_SUSPENDED) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        if (PLAYER_INVALID_SESSION_HANDLE == m_playerHandle) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        if (E_TRANSCODE_STATUS_STARTED != m_transcodeStatus) {

            Log (E_LEVEL_INFO, "Wait for started notification prior to stopping...");
            break;
        }

        playerStopReason = GetPlayerStopReason();

        status = PLAYER_StopSession (m_playerHandle,
                                     PLAYER_STOP_MODE_DEFAULT,
                                     playerStopReason);

        //please  note player status PLAYER_STATUS_OK is considered as  AYSNC in case of stop
        if ((PLAYER_STATUS_OK != status) && (PLAYER_STATUS_ASYNCHRONOUS != status)) {

            stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "Error %d Stopping Transcode for session 0x%x prog id 0x%x",
                         status, this, m_transformProgId);

            break;
        }

        m_transcodeStatus =  E_TRANSCODE_STATUS_STOPPED;

    }while (FALSE);

    if (MSP_STATUS_ASYNC == stat) {

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
    }

    return stat;
}

MSP_STATUS CTranscodeSession::HandleSessionStartedEvent  (MEDIA_SESSION_EVENT *pEvent,
                                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS status;
    PLAYER_STOP_REASON playerStopReason;

    Log (E_LEVEL_INFO, "Transcode Session Started Event Received for session 0x%x", pEvent->sess_handle);

    do {

        m_transcodeStatus = E_TRANSCODE_STATUS_STARTED;

        if (m_isStopping) {

            playerStopReason = GetPlayerStopReason();

            status = PLAYER_StopSession (m_playerHandle,
                                         PLAYER_STOP_MODE_DEFAULT,
                                         playerStopReason);

            if ((PLAYER_STATUS_OK != status) && (PLAYER_STATUS_ASYNCHRONOUS != status)) {

                stat = MSP_STATUS_ERR;

                Log (E_LEVEL_SEVERE, "Error %d Stopping Transcode for session 0x%x prog id 0x%x",
                                      status, this, m_transformProgId);

                break;
            }

            m_transcodeStatus = E_TRANSCODE_STATUS_STOPPED;
        }

    }while (FALSE);

    return MSP_STATUS_OK;
}

MSP_STATUS CTranscodeSession::HandleSessionStoppedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                         MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isStopping = FALSE;
    ULONG completeReason = 0;
    XSTATUS xstatus = 0;
    XULONG reason = TRANSCODE_ERR_OK;
    BOOL isFailed = FALSE;
    BOOL toBeDeleted = TRUE;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;
    XPROGRAM_ID srcPrgId = 0;
    XPROGRAM_ID transPrgId = 0;

    do {

        Log (E_LEVEL_INFO, "Transcode Session Stopped Event Received for session 0x%x", pEvent->sess_handle);

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
        GetProperty(E_SESSION_PROP_SUSPEND_REASON, &suspendReason);
        GetProperty(E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);
        GetProperty(E_SESSION_PROP_PROG_ID, &transPrgId);


        // destroy the context
        (void)APIDestroyContext (m_contextId);

        switch (m_transcodeStatus) {
            case E_TRANSCODE_STATUS_STOPPED:
            {
                /*ULive01926247: Update current time as active content transcode end time*/
                m_activeTranscodeEndTime = (XTIME) CTime::GetCurrentTime();

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_STOPPED,
                                                                                m_suspendReason);

                (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                             E_XCATALOG_PROP_IS_FAILED,
                                                             (void *) &isFailed);

                GetProperty(E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

                if (isFailed &&
                    (E_SUSPEND_REASON_ABORTED_BY_USER == suspendReason))
                {
                    //Need to remove the catalog entry so that user can rebook it..
                    SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                    Log (E_LEVEL_INFO, "Remove the catalog entry as the Item is marked failed ");
                }

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;
                NotifyActiveTranscodeSummary();/*ULive01926247*/
                break;
            }

            case E_TRANSCODE_STATUS_COMPLETED:
            {

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;

                /*ULive01926247: Update current time as active content transcode end time*/
                m_activeTranscodeEndTime = (XTIME) CTime::GetCurrentTime();

                (CMSPHelper::GetInstance ())->SetDPProperty (transPrgId,
                                     E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,
                                     &reason);

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                (MEDIA_SESSION_HANDLE) this,
                                                E_MSP_NOTIFY_SESSION_COMPLETED,
                                                completeReason);
                NotifyActiveTranscodeSummary();/*ULive01926247*/
                break;
            }

            case E_TRANSCODE_STATUS_ERROR_OCCURED:
            {

                ConvertPlayerErrorReasonToXstatus (m_playerErrorReason, &xstatus);

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
                                                                                xstatus);

                HandleSessionError (pResult);

                break;

            }

            default:
                break;
        }

    }while (FALSE);

    SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    //reset the active handles...
    InvalidateActiveHandles ();

   return stat;

}

MSP_STATUS CTranscodeSession::HandleSessionStartSuspendedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                                MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)

{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS error = 0;
    STATUS status = ERROR;
    PLAYER_STOP_REASON playerStopReason;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_SUSPENDED;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;

    do {
            Log (E_LEVEL_INFO, "Transcode Session Start Suspended Event Received for session 0x%x err_reason : 0x%x and m_isStopping[%d]",
                pEvent->sess_handle, pEvent->data, m_isStopping);

            m_transcodeStatus = E_TRANSCODE_STATUS_STARTED;
            // stop is being requested..so ignore the suspend event
            if (m_isStopping) {

                playerStopReason = GetPlayerStopReason();

                status = PLAYER_StopSession (m_playerHandle,
                                             PLAYER_STOP_MODE_DEFAULT,
                                             playerStopReason);

                if ((PLAYER_STATUS_OK != status) && (PLAYER_STATUS_ASYNCHRONOUS != status)) {

                    stat = MSP_STATUS_ERR;

                    Log (E_LEVEL_SEVERE, "Error %d Stopping Transcode for session 0x%x prog id 0x%x",
                        status, this, m_transformProgId);
                    break;
                }
                m_transcodeStatus = E_TRANSCODE_STATUS_STOPPED;
                break;
        }

        if ((PLAYER_ERROR_REASON_DECODER_UNAVAILABLE == (PLAYER_ERROR_REASON)pEvent->data) ||
             (PLAYER_ERROR_REASON_NO_DISK_SPACE == (PLAYER_ERROR_REASON)pEvent->data)) {

            ConvertPlayerErrorReasonToXstatus ((PLAYER_ERROR_REASON)pEvent->data, &error);

            SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);
            SetProperty (E_SESSION_PROP_STATE, (PVOID)&msp_session_state);
        }

        if (PLAYER_ERROR_REASON_DECODER_UNAVAILABLE == (PLAYER_ERROR_REASON)pEvent->data)
        {
            suspendReason = E_SUSPEND_REASON_DECODER_UNAVAILABLE;
            SetProperty (E_SESSION_PROP_SUSPEND_REASON, (PVOID)&suspendReason);
        }

        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((
                                     MEDIA_SESSION_HANDLE) this,
                                     E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
                                     m_lastError);
    }while(FALSE);

    return stat;
}

MSP_STATUS CTranscodeSession::HandleSessionStartResumeEvent (MEDIA_SESSION_EVENT *pEvent,
                                                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG error = 0;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_ACTIVE;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;

    //reset  the error reason..
    SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);
    SetProperty (E_SESSION_PROP_STATE, (PVOID)&msp_session_state);
    SetProperty (E_SESSION_PROP_SUSPEND_REASON, (PVOID)&suspendReason);

    Log (E_LEVEL_INFO, "Transcode Session Start Resume Event Received for session 0x%x  ", pEvent->sess_handle);

    return stat;

}

MSP_STATUS CTranscodeSession::HandleSessionPlaySuspendedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                               MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS error = 0;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_SUSPENDED;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;

    Log (E_LEVEL_INFO, "Transcode Session Play Suspended Event Received for session 0x%x err_reason : 0x%x ",
                       pEvent->sess_handle, pEvent->data);

    if (!m_isStopping)
    {
        switch((PLAYER_ERROR_REASON)pEvent->data)
        {
            case PLAYER_ERROR_REASON_DECODER_UNAVAILABLE :
                 suspendReason = E_SUSPEND_REASON_DECODER_UNAVAILABLE;
                 break;
            case PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE:
                 suspendReason = E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE;
                 break;
            default :
                 suspendReason = E_SUSPEND_REASON_UNKNOWN;
                 break;
        }
        if ( suspendReason != E_SUSPEND_REASON_UNKNOWN )
        {
            ConvertPlayerErrorReasonToXstatus ((PLAYER_ERROR_REASON)pEvent->data, &error);

            SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);

            SetProperty (E_SESSION_PROP_STATE, (PVOID)&msp_session_state);

            SetProperty (E_SESSION_PROP_SUSPEND_REASON, (PVOID)&suspendReason);

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((
                                                 MEDIA_SESSION_HANDLE) this,
                                                 E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
                                                 m_lastError);
        }

    }

    return stat;
}

MSP_STATUS CTranscodeSession::HandleSessionPlayResumedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS error = 0;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_ACTIVE;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;

     //reset  the error reason..
    SetProperty (E_SESSION_PROP_LAST_ERROR, (PVOID)&error);
    SetProperty (E_SESSION_PROP_STATE, (PVOID)&msp_session_state);
    SetProperty (E_SESSION_PROP_SUSPEND_REASON, (PVOID)&suspendReason);

    Log (E_LEVEL_INFO, "Transcode Session Play Resume Event Received for session 0x%x  ", pEvent->sess_handle);

    return stat;

}

MSP_STATUS CTranscodeSession::HandleSessionStartErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                                            MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS playerStat = NOT_OK;
    BOOL isStopping = TRUE;
    LONG stopReason = PLAYER_STOP_REASON_FAILED;

    do {

        Log (E_LEVEL_INFO, "Transcode Session Start Error Event Received for session 0x%x player_err_reason : 0x%x ",
                pEvent->sess_handle, pEvent->data);

        //stop is being requested .. ignore the start error
        if (m_isStopping)
            break;

        m_transcodeStatus = E_TRANSCODE_STATUS_ERROR_OCCURED;

        m_playerErrorReason = (PLAYER_ERROR_REASON) pEvent->data;

        stopReason = GetStopReasonByPlayerErrReason (m_playerErrorReason);

        playerStat = PLAYER_StopSession (m_playerHandle,
                                         PLAYER_STOP_MODE_DEFAULT,
                                         stopReason);

        if ((PLAYER_STATUS_OK != playerStat) && (PLAYER_STATUS_ASYNCHRONOUS != playerStat) ) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id 0x%x",
                   playerStat, this, m_transformProgId);
            break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    } while (FALSE);

    return stat;
}

MSP_STATUS CTranscodeSession::HandleSessionPlayErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS playerStat = NOT_OK;
    BOOL isStopping = TRUE;
    LONG stopReason = PLAYER_STOP_REASON_FAILED;

    do {

        Log (E_LEVEL_INFO, "Transcode Session Play Error Event Received for session 0x%x player_err_reason : 0x%x ",
                    pEvent->sess_handle, pEvent->data);

        //stop is being requested .. ignore the play error
        if (m_isStopping)
            break;

        m_playerErrorReason = (PLAYER_ERROR_REASON) pEvent->data;

        m_transcodeStatus = E_TRANSCODE_STATUS_ERROR_OCCURED;

        stopReason = GetStopReasonByPlayerErrReason (m_playerErrorReason);

        playerStat = PLAYER_StopSession (m_playerHandle,
                                         PLAYER_STOP_MODE_DEFAULT,
                                         stopReason);

        if ((PLAYER_STATUS_OK != playerStat) && (PLAYER_STATUS_ASYNCHRONOUS != playerStat)) {

             stat = MSP_STATUS_ERR;

             Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id 0x%x",
                                  playerStat, this, m_transformProgId);
             break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    } while (FALSE);

    return stat;
}

MSP_STATUS CTranscodeSession::HandleSessionStopErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{

   //not expected to get this error..so abort the session
    Abort (__FILE__, __LINE__, "Transcode Session stop Failed....Internal error 0x%x occured !!!", pEvent->data);
    return MSP_STATUS_OK;

}

MSP_STATUS CTranscodeSession::HandleSessionPositionEvent (MEDIA_SESSION_EVENT *pEvent,
                                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS player_stat = PLAYER_STATUS_OK;
    ULONG position[2] = {0};
    BOOL isStopping = TRUE;

    Log (E_LEVEL_INFO, "Transcode Session Position Event Received for session 0x%x ", pEvent->sess_handle);

    do {

        memcpy ((void*)position, pEvent->payload, pEvent->payload_size);

        //we are interested in first array element ..
        if (PLAYER_POSITION_EOF  != position[0])  {
            break;
        }

        m_transcodeStatus = E_TRANSCODE_STATUS_COMPLETED;

        Log (E_LEVEL_INFO, " Transcoding Completed for session handle 0x%x", this);

        //stop is being requested ..
        if (m_isStopping)
            break;

        player_stat = PLAYER_StopSession (m_playerHandle,
                                          PLAYER_STOP_MODE_DEFAULT,
                                          PLAYER_STOP_REASON_COMPLETED);

        if ((PLAYER_STATUS_OK != player_stat) && (PLAYER_STATUS_ASYNCHRONOUS != player_stat) ) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id 0x%x",
            player_stat, this, m_transformProgId);
            break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    }while (FALSE);

    return stat;
}

void CTranscodeSession::HandleSessionError (MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    SESSION_ERROR_TYE errorType;
    PLAYER_ERROR_REASON playerErrReason = m_playerErrorReason;
    ULONG programSize = 0;
    TRANSCODE_ERROR_REASON errorReason = TRANSCODE_ERR_OK;

    do {

        errorType = GetErrorType (playerErrReason);

        if (E_SESSION_ERROR_TYPE_NONE == errorType)
            break;

        pResult->transfer_event = E_SESSION_TRANSFER_EVENT_ERROR_OCCURED;
        pResult->error_type = errorType;

        Log (E_LEVEL_INFO, "Player Error Reason =%d Error Type=%d", playerErrReason, errorType);
        switch (errorType) {

            case E_SESSION_ERROR_TYPE_FATAL:
                errorReason = GetErrorReason (playerErrReason);

                if (PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED  == playerErrReason ||
                    PLAYER_ERROR_REASON_FILE_READ_FAILED == playerErrReason ||
                    PLAYER_ERROR_REASON_FILE_WRITE_FAILED == playerErrReason ) {

                    (void) (CMSPHelper::GetInstance ())->GetProgramSizeInKB (m_transformProgHandle,
                                                                             &programSize);

                    // Transcoding is considered as PARTIAL if size is non-zero,
                    // URL can be generated for this so that user can view the partial
                    // content.
                    if (programSize)
                        break;
                }

                (CMSPHelper::GetInstance ())->SetDPProperty (m_transformProgId,
                                         E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,
                                         &errorReason);

            break;

            case E_SESSION_ERROR_TYPE_INTERNAL_RECOVERABLE:

                switch (playerErrReason) {

                    case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_SERVER_COMMUNICATION_FAILED;
                        break;

                    case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_SERVER_TIMEDOUT;
                        break;

                    case PLAYER_ERROR_REASON_DRM_ONLINE_REQUIRED:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_ONLINE_REQUIRED;
                        break;

                    case PLAYER_ERROR_REASON_DRM_SECURITY_DEVICE_ERROR:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_SECURITY_DEVICE_ERROR;
                        break;

                    case PLAYER_ERROR_REASON_DRM_SERVER_ERROR:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_SERVER_ERROR;
                        break;

                    case PLAYER_ERROR_REASON_NO_DISK_SPACE:
                        pResult->reason = E_MSP_DISABLE_REASON_DISK_CONFLICT;
                        break;

                    case PLAYER_ERROR_REASON_USER_REQUESTED:
                        pResult->reason = E_MSP_DISABLE_REASON_USER_REQUEST;
                        break;

                    default:
                        pResult->reason = E_MSP_DISABLE_REASON_DRM_NOT_READY;
                        break;
                }
                break;

            default:
                break;
        }
    }while (FALSE);
}

MSP_STATUS CTranscodeSession::HandlePlayerEvents (MEDIA_SESSION_EVENT *pEvent,
                                                  MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    switch (pEvent->event) {

        case PLAYER_NOTIFY_SESSION_STARTED:
            stat = HandleSessionStartedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_STOPPED:
            stat = HandleSessionStoppedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_START_SUSPENDED:
            stat = HandleSessionStartSuspendedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_START_RESUMED:
            stat = HandleSessionStartResumeEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_SUSPENDED:
            stat = HandleSessionPlaySuspendedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_RESUMED:
            stat = HandleSessionPlayResumedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_START_ERROR:
            stat = HandleSessionStartErrorEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            stat = HandleSessionPlayErrorEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_STOP_ERRROR:
            stat = HandleSessionStopErrorEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_POSITION:
            stat = HandleSessionPositionEvent (pEvent, pResult);
            break;

        default:
            break;
    }
    return stat;
}

MSP_STATUS CTranscodeSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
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
                break;

            case E_EVENT_SRC_TYPE_UNIFIED_PLAYER:

                if (pEvent->src_handle != m_playerHandle) {

                    Log (E_LEVEL_SEVERE, "Invalid Player Session handle %x", pEvent->src_handle);
                    stat = MSP_STATUS_ERR;
                    break;
                }

                stat = HandlePlayerEvents (pEvent, pResult);
                break;

            default:
                break;

        }
    }while (FALSE);

    return stat;
}

MSP_STATUS CTranscodeSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch(propSession) {

            case E_SESSION_PROP_PROG_ID:
                memcpy(value, &m_transformProgId, sizeof(m_transformProgId));
                break;

            case E_SESSION_PROP_CLIENT_ID:
                memcpy (value, &m_clientId, sizeof (m_clientId));
                break;

            case E_SESSION_PROP_TYPE:
                memcpy (value, &m_sessionType, sizeof (m_sessionType));
                break;

            case E_SESSION_PROP_LIST_POSN:
                memcpy (value, &m_listPosn, sizeof (m_listPosn));
                break;

            case E_SESSION_PROP_PROG_HANDLE:
                memcpy (value, &m_transformProgHandle, sizeof (m_transformProgHandle));
                break;

            case E_SESSION_PROP_SRC_PROG_HANDLE:
                memcpy(value, &m_srcProgHandle, sizeof(m_srcProgHandle));
                break;

            case E_SESSION_PROP_STATE:
                memcpy (value, &m_sessionState, sizeof (m_sessionState));
                break;

            case E_SESSION_PROP_RESUME_ORDER:
                memcpy (value, &m_resumeOrder, sizeof (m_resumeOrder));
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

            case E_SESSION_PROP_CONTEXT_HANDLE:
                memcpy (value, &m_contextHandle, sizeof (m_contextHandle));
                break;

            case E_SESSION_PROP_SRC_PROG_ID:
                memcpy(value, &m_srcProgId, sizeof(m_srcProgId));
                break;

            default:
                Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
                break;
        }

    }while(FALSE);

    return stat;
}

MSP_STATUS CTranscodeSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch(propSession) {

            case E_SESSION_PROP_LIST_POSN:
                memcpy (&m_listPosn, value, sizeof (m_listPosn));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                        m_transformProgId,
                                        E_XCATALOG_PROP_MSP_LIST_POSITION,
                                        value);
                break;

            case E_SESSION_PROP_STATE:

                memcpy (&m_sessionState, value, sizeof (m_sessionState));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                        m_transformProgId,
                                        E_XCATALOG_PROP_MSP_SESSION_STATE,
                                        value);
                break;

            case E_SESSION_PROP_SUSPEND_REASON:

                memcpy (&m_suspendReason, value, sizeof (m_suspendReason));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                    m_transformProgId,
                                    E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,
                                    value);
                break;

            case E_SESSION_PROP_RESUME_ORDER:

                memcpy (&m_resumeOrder, value, sizeof (m_resumeOrder));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                    m_transformProgId,
                                    E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,
                                    value);
                break;

            case E_SESSION_PROP_TO_BE_STARTED:

                memcpy (&m_isToBeStarted, value, sizeof (m_isToBeStarted));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                    m_transformProgId,
                                    E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,
                                    value);
                break;

            case E_SESSION_PROP_LAST_ERROR:

                memcpy (&m_lastError, value, sizeof (m_lastError));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                    m_transformProgId,
                                    E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,
                                    value);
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

            case E_SESSION_PROP_START_TIME:

                memcpy (&m_startTime, value, sizeof (m_startTime));
                (CMSPHelper::GetInstance ())->SetDPProperty (
                                                m_transformProgId,
                                                E_XCATALOG_PROP_START_TIME,
                                                &m_startTime.time);
                break;

            case E_SESSION_PROP_CLIENT_ID:
                memcpy (&m_clientId, value, sizeof (m_clientId));
                break;

            default:
                stat = MSP_STATUS_INVALID_REQUEST;
                Log (E_LEVEL_SEVERE, "SetProperty: Unknown or Unsupported property %d", propSession);
                break;

        }

    }while(FALSE);

    return stat;
}

TRANSCODE_ERROR_REASON CTranscodeSession::GetErrorReason (PLAYER_ERROR_REASON playerErrorReason)
{
    TRANSCODE_ERROR_REASON errorReason = TRANSCODE_ERR_OK;

    switch (playerErrorReason) {

        case PLAYER_ERROR_REASON_FILE_FAILED:
            errorReason = TRANSCODE_ERR_SOURCE_NOT_FOUND;
            break;

        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
            errorReason = TRANSCODE_ERR_CONTENT_NOT_AUTHORISED;
            break;

        case PLAYER_ERROR_REASON_MDI_CORRUPTED:
        case PLAYER_ERROR_REASON_PROGRAM_FAILED:
            errorReason = TRANSCODE_ERR_NO_PROGRAM_INFO;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR;
            break;

        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_CONTENT_NOT_ENTITLED;
            break;

        case PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_CONTENT_EXPIRED;
            break;

        case PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING:
            errorReason = TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING;
            break;

        // Error that can come after starting transcoding
        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
            errorReason = TRANSCODE_ERR_DISK_READ_FAILED;
            break;

        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:
            errorReason = TRANSCODE_ERR_DISK_WRITE_FAILED;
            break;

        case PLAYER_ERROR_REASON_CDI_DEVICE_ERROR:
            errorReason = TRANSCODE_ERR_DEVICE_FAILED;
            break;

        case PLAYER_ERROR_REASON_MW_SHUTDOWN:
            errorReason = TRANSCODE_ERR_MW_SHUTDOWN;
            break;

        case PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED:
            errorReason = TRANSCODE_ERR_CA_DESCRAMBLING_NOT_ALLOWED;
            break;

        default:

            errorReason = TRANSCODE_ERR_UNKNOWN;
            Abort (__FILE__, __LINE__, "GetErrorReason - Unhandled Player Error Reason : %d !!!", playerErrorReason);
            break;
    }

    return errorReason;
}

SESSION_ERROR_TYE CTranscodeSession::GetErrorType (PLAYER_ERROR_REASON playerErrorReason)
{
    SESSION_ERROR_TYE errorType = E_SESSION_ERROR_TYPE_NONE;

    switch (playerErrorReason) {

        case PLAYER_ERROR_REASON_NO_DISK_SPACE:
        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED:
        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT:
        case PLAYER_ERROR_REASON_DRM_SERVER_ERROR:
        case PLAYER_ERROR_REASON_DRM_SECURITY_DEVICE_ERROR:
        case PLAYER_ERROR_REASON_DRM_ONLINE_REQUIRED:
        case PLAYER_ERROR_REASON_USER_REQUESTED:
            errorType = E_SESSION_ERROR_TYPE_INTERNAL_RECOVERABLE;
            break;

        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:
        case PLAYER_ERROR_REASON_CDI_DEVICE_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING:
        case PLAYER_ERROR_REASON_FILE_FAILED:
        case PLAYER_ERROR_REASON_MDI_CORRUPTED:
        case PLAYER_ERROR_REASON_PROGRAM_FAILED:
        case PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
        case PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED:
        case PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR:
        case PLAYER_ERROR_REASON_MW_SHUTDOWN:
            errorType = E_SESSION_ERROR_TYPE_FATAL;
            break;

        default:
            errorType = E_SESSION_ERROR_TYPE_FATAL;
            Abort (__FILE__, __LINE__, "GetErrorType- Unhandled Player Error Reason  0x%x !!!", playerErrorReason);
            break;

    }
    return errorType;
}

PLAYER_STOP_REASON CTranscodeSession::GetPlayerStopReason()
{
    MEDIA_SESSION_SUSPEND_REASON suspendReason;
    PLAYER_STOP_REASON stopReason;

    GetProperty(E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

    switch(suspendReason) {

        case E_SUSPEND_REASON_ABORTED_BY_USER:
        case E_SUSPEND_REASON_STOPPED_FOR_DELETION:
            stopReason = PLAYER_STOP_REASON_COMPLETED;
            break;

        default:
            stopReason = PLAYER_STOP_REASON_STOPPED;
            break;
    }
    return stopReason;
}

PLAYER_STOP_REASON CTranscodeSession::GetStopReasonByPlayerErrReason (PLAYER_ERROR_REASON errReason)
{
    PLAYER_STOP_REASON stopReason = PLAYER_STOP_REASON_FAILED;
    ULONG programSize = 0;

    switch(errReason) {

        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:

            (void) (CMSPHelper::GetInstance ())->GetProgramSizeInKB (m_transformProgHandle,
                                                                     &programSize);

            // Transcoding is considered as PARTIAL if size is non-zero,
            // URL can be generated for this so that user can view the partial
            // content.
            if (programSize) {
                stopReason = PLAYER_STOP_REASON_COMPLETED;
            }
            break;

        case PLAYER_ERROR_REASON_USER_REQUESTED:
            stopReason = PLAYER_STOP_REASON_STOPPED;
            break;

        default:
            stopReason = PLAYER_STOP_REASON_FAILED;
            break;
    }
    return stopReason;
}

void CTranscodeSession::ConvertPlayerErrorReasonToXstatus (PLAYER_ERROR_REASON reason,
                                                           XSTATUS *xstatus)
{

    switch (reason) {

        case PLAYER_ERROR_REASON_DECODER_UNAVAILABLE:
            *xstatus = XSTATUS_TRANSCODE_ERR_DECODER_UNAVAILABLE;
            break;

        case PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE:
            *xstatus = XSTATUS_TRANSCODE_ERR_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
            break;

        case PLAYER_ERROR_REASON_FILE_FAILED:
            *xstatus = XSTATUS_TRANSCODE_ERR_SOURCE_NOT_FOUND;
            break;

        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
            *xstatus = XSTATUS_TRANSCODE_ERR_CONTENT_NOT_AUTHORISED;
            break;

        case PLAYER_ERROR_REASON_MDI_CORRUPTED:
        case PLAYER_ERROR_REASON_PROGRAM_FAILED:
            *xstatus = XSTATUS_TRANSCODE_ERR_NO_PROGRAM_INFO;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            *xstatus = XSTATUS_TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR;
            break;

        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
            *xstatus = XSTATUS_TRANSCODE_ERR_LICENSE_CONTENT_NOT_ENTITLED;
            break;

        case PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED:
            *xstatus = XSTATUS_TRANSCODE_ERR_LICENSE_CONTENT_EXPIRED;
            break;

        case PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED:
            *xstatus = XSTATUS_TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR:
            *xstatus = XSTATUS_TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING:
            *xstatus = XSTATUS_TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING;
            break;

        // Error that can come after starting transcoding
        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
            *xstatus = XSTATUS_TRANSCODE_ERR_DISK_READ_FAILED;
            break;

        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:
            *xstatus = XSTATUS_TRANSCODE_ERR_DISK_WRITE_FAILED;
            break;

        case PLAYER_ERROR_REASON_CDI_DEVICE_ERROR:
            *xstatus = XSTATUS_TRANSCODE_ERR_DEVICE_FAILED;
            break;

        case PLAYER_ERROR_REASON_MW_SHUTDOWN:
            *xstatus = XSTATUS_TRANSCODE_ERR_MW_SHUTDOWN;
            break;

        case PLAYER_ERROR_REASON_USER_REQUESTED:
            *xstatus = XSTATUS_TRANSCODE_ERR_USER_REQUESTED;
            break;

        default:
            *xstatus = XSTATUS_ERROR;
            break;
    }
}

MSP_STATUS CTranscodeSession::ConvertPlayerErrToMSPStatus (STATUS status)
{
    MSP_STATUS stat = MSP_STATUS_ERR;

    switch (status) {

        case PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE:
            stat = MSP_STATUS_DISK_ALLOC_FAILED;
            Log (E_LEVEL_INFO, " Disk Allocation Failed for session 0x%x ", this);
            break;

        case PLUGIN_TRANSCD_ERROR_ALREADY_CMPLTD:
            Log (E_LEVEL_INFO, " Transcode is completed for session 0x%x ", this);
            stat = MSP_STATUS_ERR_ALREADY_COMPLETED;
            break;

        case PLAYER_ERROR_NO_CONTENT:
            Log (E_LEVEL_INFO, " Transcode Failed due to no content for session 0x%x ", this);
            stat = MSP_STATUS_ERR_NO_CONTENT;
            break;

        case PLAYER_ERROR_UNKNOWN:
            Log (E_LEVEL_INFO, " Transcode Failed with Error Unknown for session 0x%x ", this);
            stat = MSP_STATUS_ERR_UNKNOWN;
            break;

        default:
            stat = MSP_STATUS_ERR;
            break;
    }
    return stat;
}

void CTranscodeSession::NotifyActiveTranscodeSummary()
{/*ULive01926247: Notify MSP Clients about active transcode summary */
    MSP_SESSION_ACTIVE_SUMMARY active_summary;

    /*Reference: Post Active Transcode summary notification after every STOP & COMPLETE notifications*/
    /*Copy Session Type information*/
    active_summary.session_type = E_TRANSCODE_MEDIA_SESSION;

    /*Copy Active Transcode Start Time Summary*/
    memcpy(&(active_summary.info.transcode_session.transcode_start_time), &(m_activeTranscodeStartTime), sizeof(XTIME));

    /*Copy Active Transcode End Time Summary*/
    memcpy(&(active_summary.info.transcode_session.transcode_end_time), &(m_activeTranscodeEndTime), sizeof(XTIME));

    Log(E_LEVEL_INFO,"Transcode Summary [Start Time:%ld:%ld,End Time:%ld:%ld]",
        m_activeTranscodeStartTime.time, m_activeTranscodeStartTime.milli,
        m_activeTranscodeEndTime.time, m_activeTranscodeEndTime.milli);

    (CMediaSessionNotificationMgr::GetInstance())->NotifyClients((MEDIA_SESSION_HANDLE) this,
                                                                  E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY,
                                                                 (ULONG)(&active_summary));
}



