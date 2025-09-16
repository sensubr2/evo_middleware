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
*  Project Name         :   Sideloading
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   ctransfersession.cpp
*  Author               :   Divya K.V.
*  Originated           :   28/06/2013
*
*  Description          :   Implementation of class CTransferSession.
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

#include "cmediasessionmgr.hpp"
#include "ctransfersession.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include "device.h"
#include "apisvm.h"

#ifdef __cplusplus
}
#endif


CTransferSession::CTransferSession ()
                : CMediaSession ("TRANSFER")
{
    m_sessionType = E_TRANSFER_MEDIA_SESSION;
    m_contextHandle = INVALID_HANDLE_VALUE;
    m_playerHandle = PLAYER_INVALID_SESSION_HANDLE;
    m_progHandle = INVALID_PROG_HANDLE;
    m_playerErrorReason = PLAYER_ERROR_REASON_OK;
    m_transferStatus = E_TRANSFER_STATUS_UNDEFINED;
    m_progId = INVALID_PROG_ID;
    m_lastError = XSTATUS_OK;
    m_isToBeStarted = FALSE;
    m_isStopping = FALSE;
    m_contextId = 0;
    m_listPosn = 0;
    m_isToBeDeleted = FALSE;

    memset (m_clientDevIP, 0, REMOTE_DEVICE_IP_MAX_LENGTH);
    memset (&m_activeTransferStartTime, 0, sizeof (m_activeTransferStartTime));
    memset (&m_activeTransferEndTime, 0, sizeof (m_activeTransferEndTime));/*ULive01926247*/
}

CTransferSession::~CTransferSession()
{
    Log (E_LEVEL_INFO, "Transfer Session 0x%x destroyed!!!", this);

    (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSession ((MEDIA_SESSION_HANDLE) this);

    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                           (MEDIA_SESSION_HANDLE) this,
                                                           E_MSP_NOTIFY_SESSION_DESTROYED,
                                                           0);
}

MSP_STATUS CTransferSession::Init (PVOID pInitParams)
{
    MSP_STATUS stat;
    TRANSFER_SESSION_INIT_PARAMS *pTransferParams;
    CONTEXT contextInfo;
    USHORT status;
    REMOTE_CLIENT_INFO clientInfo;

    pTransferParams = (TRANSFER_SESSION_INIT_PARAMS *)pInitParams;

    m_contextId = pTransferParams->context_id;
    m_offset = pTransferParams->offset;

    status = APIGetContext (m_contextId, CONTEXT_TYPE_PLAYER, &contextInfo);

    if (status == OK) {

        APIGetRemoteClientInfo (contextInfo.player_context.param.transfer.client_id,
                                &clientInfo);

        memcpy (m_clientDevIP, clientInfo.dev_ip, REMOTE_DEVICE_IP_MAX_LENGTH);

        Log (E_LEVEL_INFO, "Transfer session  client Ip is %s", m_clientDevIP);
    }

    // convert content identifer  to program Id
    stat = (CMSPHelper::GetInstance ())->GetProgId (
                                                &m_progId,
                                                pTransferParams->src_content_identifier);

    return stat;
}

void CTransferSession::InvalidateActiveHandles ()
{
    //reset the handles....
    m_playerHandle = PLAYER_INVALID_SESSION_HANDLE;
    m_contextId = 0;
    m_transferStatus = E_TRANSFER_STATUS_UNDEFINED;
    m_playerErrorReason = PLAYER_ERROR_REASON_OK;
}

MSP_STATUS CTransferSession::Start ()
{
    STATUS status = PLAYER_ERROR_UNKNOWN;
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isToBeStarted = FALSE;
    MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
    PLAYER_SESSION_START_PARAM transferStartParam;
    REMOTE_ACTION_ERROR remoteActionError;
    REMOTE_ACTION_IDENTIFIER identifier;

    do {

        SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);

        Log (E_LEVEL_INFO, "Transfer Session start invoked 0x%x", this);

        // change the suspend reason to unknown as are starting the session
        SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        memset (transferStartParam.content_id, 0, sizeof (transferStartParam.content_id));

        stat = (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                                                   m_progId,
                                                                   transferStartParam.content_id,
                                                                   sizeof(transferStartParam.content_id));

        if (MSP_STATUS_OK != stat)
            break;

        transferStartParam.play_type = PLAYER_TYPE_TRANSFER;
        transferStartParam.context_id = m_contextId;
        transferStartParam.session_user_data = (ULONG)this;
        transferStartParam.start_param.transfer.byte_offset = m_offset;
        /* src content id already set */

        status = PLAYER_StartSession (transferStartParam, &m_playerHandle);

        if (PLAYER_STATUS_OK != status && PLAYER_STATUS_ASYNCHRONOUS != status) {

            stat = MSP_STATUS_ERR_TRANSFER_FAILED;

            remoteActionError = ConvertUplayerErrToCoreError (status);

            identifier.context_id = m_contextId;

            APIRemoteActionUpdateError (FEATURE_ID_SYNC_AND_GO, &identifier, remoteActionError);

            Log (E_LEVEL_INFO, " PLAYER_StartSession fails for transfer session 0x%x,"
                                "status = %u",
                                this, status);

            InvalidateActiveHandles ();

            break;
        }

        // Suppress start notification if session is already active.
        if (m_sessionState != E_SESSION_STATE_ACTIVE) {
            /*ULive01926247: Update current time as active content transfer start time*/
            m_activeTransferStartTime = (XTIME) CTime::GetCurrentTime();

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                (MEDIA_SESSION_HANDLE) this,
                                                                E_MSP_NOTIFY_SESSION_STARTED,
                                                                0);
        }

    }while (FALSE);

    Log (E_LEVEL_INFO, "Session start status 0x%x", status);

    return stat;
}

MSP_STATUS CTransferSession::Stop ()
{
    STATUS status;
    BOOL isStopping = TRUE;
    MSP_STATUS stat = MSP_STATUS_ASYNC;
    PLAYER_ERROR_REASON playerReason;

    do {
        Log (E_LEVEL_INFO, "Transfer Session stop invoked 0x%x ", this);


        if (E_TRANSFER_STATUS_STARTED != m_transferStatus) {

            Log (E_LEVEL_INFO, "Wait for started notification prior to stopping...");
            break;
        }

        playerReason = GetPlayerErrorReason();

        status = PLAYER_StopSession (m_playerHandle, PLAYER_STOP_MODE_DEFAULT, playerReason);

        //please  note player status PLAYER_STATUS_OK is considered as  AYSNC in case of stop
        if ( (PLAYER_STATUS_OK != status) && (PLAYER_STATUS_ASYNCHRONOUS != status) ) {

            stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id %d",
                                 status, this, m_progId);
            break;
        }

        m_transferStatus = E_TRANSFER_STATUS_STOPPED;

    } while (FALSE);

    if (MSP_STATUS_ASYNC == stat) {

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
    }

    return stat;
}

MSP_STATUS CTransferSession::HandleSessionStartedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                        MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS status;

    Log (E_LEVEL_INFO, "Transfer Session Started Event Received for session 0x%x", pEvent->sess_handle);


    do {

        m_transferStatus = E_TRANSFER_STATUS_STARTED;

        if (m_isStopping) {

            status = PLAYER_StopSession (m_playerHandle,
                                         PLAYER_STOP_MODE_DEFAULT,
                                         PLAYER_STOP_REASON_STOPPED);

            if ((PLAYER_STATUS_OK != status) && (PLAYER_STATUS_ASYNCHRONOUS != status)) {

                stat = MSP_STATUS_ERR;

                Log (E_LEVEL_SEVERE, "Error %d Stopping Transfer for session 0x%x prog id %d",
                         status, this, m_progId);

                break;
            }

            m_transferStatus = E_TRANSFER_STATUS_STOPPED;
        }

    }while (FALSE);

    return MSP_STATUS_OK;
}

MSP_STATUS CTransferSession::HandleSessionStartErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS player_stat = NOT_OK;
    BOOL isStopping = TRUE;

    do {

        Log (E_LEVEL_INFO, "Transfer Session Start Error Event Received for session 0x%x player_err_reason : 0x%x ",
                                         pEvent->sess_handle, pEvent->data);

        //stop is being requested .. ignore the start error
        if (m_isStopping)
            break;

        m_transferStatus = E_TRANSFER_STATUS_ERROR_OCCURED;

        m_playerErrorReason = (PLAYER_ERROR_REASON) pEvent->data;

        player_stat = PLAYER_StopSession (m_playerHandle,
                                          PLAYER_STOP_MODE_DEFAULT,
                                          pEvent->data);

        if ( (PLAYER_STATUS_OK != player_stat) && (PLAYER_STATUS_ASYNCHRONOUS != player_stat) ) {

            stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id %d",
                                 player_stat, this, m_progId);
            break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    } while (FALSE);

    return stat;

}

MSP_STATUS CTransferSession::HandleSessionPlayErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS player_stat = NOT_OK;
    BOOL isStopping = TRUE;

    do {

        Log (E_LEVEL_INFO, "Transfer Session Start Play Error Event Received for"
                            "session 0x%x player_err_reason : 0x%x ",
                            pEvent->sess_handle, pEvent->data);

        //stop is being requested .. ignore the start error
        if (m_isStopping)
            break;

        m_transferStatus = E_TRANSFER_STATUS_ERROR_OCCURED;

        m_playerErrorReason = (PLAYER_ERROR_REASON) pEvent->data;

        player_stat = PLAYER_StopSession (m_playerHandle,
                                          PLAYER_STOP_MODE_DEFAULT,
                                          pEvent->data);

        if ((PLAYER_STATUS_OK != player_stat) &&
            (PLAYER_STATUS_ASYNCHRONOUS != player_stat)) {

            stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id %d",
                                 player_stat, this, m_progId);
            break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    } while (FALSE);

    return stat;
}



MSP_STATUS CTransferSession::HandleSessionPositionEvent (MEDIA_SESSION_EVENT *pEvent,
                                                         MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS player_stat = PLAYER_STATUS_OK;
    ULONG position[2] = {0};
    BOOL isStopping = TRUE;

    Log (E_LEVEL_INFO, "Transfer Session Position Event Received for session 0x%x player_err_reason : 0x%x ",
                    pEvent->sess_handle, pEvent->data);

    do {

        memcpy ((void*)position, pEvent->payload, pEvent->payload_size);

        //we are interested in first array element ..
        if (PLAYER_POSITION_EOF != position[0])  {
            break;
        }

        m_transferStatus = E_TRANSFER_STATUS_COMPLETED;

        Log (E_LEVEL_INFO, " Transfer Completed for session handle 0x%x", this);

        //stop is being requested .. ignore the EOF reached event...
        if (m_isStopping)
            break;

        player_stat = PLAYER_StopSession (m_playerHandle,
                                          PLAYER_STOP_MODE_DEFAULT,
                                          PLAYER_STOP_REASON_COMPLETED);

        if ((PLAYER_STATUS_OK != player_stat) && (PLAYER_STATUS_ASYNCHRONOUS != player_stat) ) {

             stat = MSP_STATUS_ERR;
             Log (E_LEVEL_SEVERE, "Error %d Stopping Player session  for session 0x%x prog id %d",
                                  player_stat, this, m_progId);
            break;
        }

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

    }while (FALSE);

    return stat;
}

MSP_STATUS CTransferSession::HandleSessionStoppedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                        MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    SESSION_ERROR_TYE errorType;
    BOOL isStopping = FALSE;
    ULONG completeReason = 0;

    do {

        Log (E_LEVEL_INFO, "Transfer Session Stopped Event Received for session 0x%x", pEvent->sess_handle);

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

        switch (m_transferStatus) {

            case E_TRANSFER_STATUS_STOPPED:
            {
                /*ULive01926247: Update current time as active content transfer End time*/
                m_activeTransferEndTime = (XTIME) CTime::GetCurrentTime();

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_STOPPED,
                                                                                m_suspendReason);

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;
                NotifyActiveTransferSummary();/*ULive01926247*/
                break;
            }

            case E_TRANSFER_STATUS_COMPLETED:
            {

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;

                /*ULive01926247: Update current time as active content transfer End time*/
                m_activeTransferEndTime = (XTIME) CTime::GetCurrentTime();

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_COMPLETED,
                                                                                completeReason);

                NotifyActiveTransferSummary();/*ULive01926247*/
                break;
            }

            case E_TRANSFER_STATUS_ERROR_OCCURED:
            {

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                                E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
                                                                                m_playerErrorReason);

                pResult->transfer_event = E_SESSION_TRANSFER_EVENT_ERROR_OCCURED;
                errorType = E_SESSION_ERROR_TYPE_FATAL ;
                pResult->error_type = errorType;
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

MSP_STATUS CTransferSession::HandlePlayerEvents (MEDIA_SESSION_EVENT *pEvent,
                                                 MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    switch(pEvent->event) {

        case PLAYER_NOTIFY_SESSION_STARTED:
            stat = HandleSessionStartedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_POSITION:
            stat = HandleSessionPositionEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_STOPPED:
            stat = HandleSessionStoppedEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_START_ERROR:
            stat  = HandleSessionStartErrorEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            stat = HandleSessionPlayErrorEvent (pEvent, pResult);
            break;

        case PLAYER_NOTIFY_SESSION_START_SUSPENDED:
            Log (E_LEVEL_INFO, "PLAYER_NOTIFY_SESSION_START_SUSPENDED not handled for transfer");
            break;

        case PLAYER_NOTIFY_SESSION_START_RESUMED:
            Log (E_LEVEL_INFO, "PLAYER_NOTIFY_SESSION_START_RESUMED not handled for transfer");
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_SUSPENDED:
            Log (E_LEVEL_INFO, "PLAYER_NOTIFY_SESSION_PLAY_SUSPENDED not handled for transfer");
            break;

        case PLAYER_NOTIFY_SESSION_PLAY_RESUMED:
            Log (E_LEVEL_INFO, "PLAYER_NOTIFY_SESSION_PLAY_RESUMED not handled for transfer");
            break;

        default:
            break;
    }

    return stat;
}

MSP_STATUS CTransferSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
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

MSP_STATUS CTransferSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {
        switch(propSession) {

            case E_SESSION_PROP_PROG_ID:
                memcpy (value, &m_progId, sizeof(m_progId));
                break;

            case E_SESSION_PROP_TYPE:
                memcpy (value, &m_sessionType, sizeof (m_sessionType));
                break;

            case E_SESSION_PROP_LIST_POSN:
                memcpy (value, &m_listPosn, sizeof (m_listPosn));
                break;

            case E_SESSION_PROP_STATE:
                memcpy (value, &m_sessionState, sizeof (m_sessionState));
                break;

            case E_SESSION_PROP_TO_BE_STARTED:
                memcpy (value, &m_isToBeStarted, sizeof (m_isToBeStarted));
                break;

            case E_SESSION_PROP_IS_STOPPING:
                memcpy (value, &m_isStopping, sizeof (m_isStopping));
                break;

            case E_SESSION_PROP_SUSPEND_REASON:
                memcpy (value, &m_suspendReason, sizeof (m_suspendReason));
                break;

            case E_SESSION_PROP_PROG_HANDLE:
                memcpy (value, &m_progHandle, sizeof (m_progHandle));
                break;

            case E_SESSION_PROP_CLIENT_DEVICE_IP:
                memcpy (value, &m_clientDevIP, sizeof (m_clientDevIP));
                break;

            case E_SESSION_PROP_TO_BE_DELETED:
                memcpy (value, &m_isToBeDeleted, sizeof (m_isToBeDeleted));
                break;

            case E_SESSION_PROP_CLIENT_ID:
                memcpy (value, &m_clientId, sizeof (m_clientId));
                break;

            default:
                Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
                break;
        }
    }while(FALSE);

    return stat;
}

MSP_STATUS CTransferSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (propSession) {

           case E_SESSION_PROP_LIST_POSN:
                memcpy (&m_listPosn, value, sizeof (m_listPosn));
                break;

            case E_SESSION_PROP_STATE:
                memcpy (&m_sessionState, value, sizeof (m_sessionState));
                break;

            case E_SESSION_PROP_TO_BE_STARTED:
                memcpy (&m_isToBeStarted, value, sizeof (m_isToBeStarted));
                break;

            case E_SESSION_PROP_IS_STOPPING:
                memcpy (&m_isStopping, value, sizeof (m_isStopping));
                break;

            case E_SESSION_PROP_SUSPEND_REASON:
                memcpy (&m_suspendReason, value, sizeof (m_suspendReason));
                break;

            case E_SESSION_PROP_REPORT_ERR_TO_CLIENT:
                ReportErrorToClient ();
                break;

            case E_SESSION_PROP_TO_BE_DELETED:
                memcpy (&m_isToBeDeleted, value, sizeof (m_isToBeDeleted));
                break;

       	    case E_SESSION_PROP_CLIENT_ID:
		m_clientId = *((int *)value);
                break;

            default:
                Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
                break;
        }
    }while(FALSE);

    return stat;
}

PLAYER_ERROR_REASON CTransferSession::GetPlayerErrorReason(void)
{
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;
    PLAYER_ERROR_REASON errorReason = PLAYER_ERROR_REASON_OK;
    MSP_DISABLE_REASON reason = E_MSP_DISABLE_REASON_INVALID;

    GetProperty(E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

    switch(suspendReason) {

        case E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE:
            errorReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
            break;

        case E_SUSPEND_REASON_STOPPED_FOR_THERMAL_SHUTDOWN:
            errorReason = PLAYER_ERROR_REASON_THERMAL_SHUTDOWN;
            break;

        case E_SUSPEND_REASON_DEFERRED:
            (CMediaSessionMgr::GetInstance())->GetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                                            &reason);

            switch (reason) {

                case E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY:
                    errorReason = PLAYER_ERROR_REASON_CARD_REMOVED;
                    break;

                case E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING:
                    errorReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
                    break;

                default:
                    break;
            }

            // resetting the suspend reason so that on getting stopped notification,
            //transfer session will be destroyed as we dont have to persist the Transfer session.
            suspendReason = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
            SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);
            break;

        default:
            errorReason = PLAYER_ERROR_REASON_OK;
            break;
    }

    Log (E_LEVEL_INFO, "GetPlayerErrorReason - PlayerErrReason : %d suspendReason: %d", errorReason,suspendReason);

    return errorReason;
}

REMOTE_ACTION_ERROR CTransferSession::ConvertUplayerErrToCoreError(STATUS status)
{
    REMOTE_ACTION_ERROR remoteActionError = (REMOTE_ACTION_ERROR)0;

    switch(status)
    {
        case PLAYER_ERROR_MAX_LIMIT_REACHED:
            remoteActionError = REMOTE_ACTION_ERROR_RESOURCE_NOT_AVAILABLE;
            break;

        case PLAYER_ERROR_PROG_NOT_FOUND:
            remoteActionError = REMOTE_ACTION_ERROR_CONTENT_NOT_FOUND;
            break;

        case PLAYER_ERROR_NOT_ENTITLED:
            remoteActionError = REMOTE_ACTION_ERROR_CONTENT_UNAUTHORIZED;
            break;

        default:
            break;
    }
    Log(E_LEVEL_INFO, "ConvertUplayerErrToCoreError: remote_action_error = %d", remoteActionError);

    return remoteActionError;
}

MSP_STATUS CTransferSession::ReportErrorToClient (void)
{
    REMOTE_ACTION_ERROR remoteActionError = (REMOTE_ACTION_ERROR)0;
    REMOTE_ACTION_IDENTIFIER identifier;

    remoteActionError = REMOTE_ACTION_ERROR_RESOURCE_NOT_AVAILABLE;

    Log(E_LEVEL_INFO, "ReportErrorToClient: remote_action_error = %d  contextId:%d ",
         remoteActionError, m_contextId);

    identifier.context_id = m_contextId;

    APIRemoteActionUpdateError (FEATURE_ID_SYNC_AND_GO, &identifier, remoteActionError);
}

void CTransferSession::NotifyActiveTransferSummary()
{/*ULive01926247: Notify MSP Clients about active transfer summary */
    MSP_SESSION_ACTIVE_SUMMARY active_summary;

    /*Reference: Post Active Transfer summary notification after every STOP & COMPLETE notifications*/
    /*Copy Session Type information*/
    active_summary.session_type = E_TRANSFER_MEDIA_SESSION;

    /*Copy Active transfer Start Time Summary*/
    memcpy(&(active_summary.info.transfer_session.transfer_start_time), &(m_activeTransferStartTime), sizeof(XTIME));

    /*Copy Active transfer End Time Summary*/
    memcpy(&(active_summary.info.transfer_session.transfer_end_time), &(m_activeTransferEndTime), sizeof(XTIME));

    Log(E_LEVEL_INFO,"Transfer Summary[Start Time:%ld:%ld,End Time:%ld:%ld]",
        m_activeTransferStartTime.time, m_activeTransferStartTime.milli,
        m_activeTransferEndTime.time, m_activeTransferEndTime.milli);

    (CMediaSessionNotificationMgr::GetInstance())->NotifyClients((MEDIA_SESSION_HANDLE) this,
                                                                  E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY,
                                                                 (ULONG)(&active_summary));
}

