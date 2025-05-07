/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"


/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

/* Component Includes */
#include "svm_remote_device.h"
#include "svm_client.h"
#include "coredbg.h"

    /* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_api.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_cm.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"
#include "hnsm_log.h"
#include "hnsm_srv_xcatalog.h"
#include "ms.h"
#include "xporting.h"

/*
*  ! static variables
*/
#define HNSM_PLAY_SESSION_CS_PLAY_ID_START_INDEX (10)

static HNSMS_Session  f_hnsms_session[HNSMS_MAX_SESSIONS];
/*handle should  unique each time*/
static ULONG f_unique_session_handle = 0u;
/* Maximum number of horizontal streaming session allowed */
static ULONG f_max_horizontal_streaming_session = 0;
void *sem_handle = NULL;


/*
*  ! static function declarations.
*/
static BYTE *HNSMS_SessionState2Str(_HNSM_IN_ E_HNSMS_SESSION_STATE state);
static BYTE *HNSMS_TransportState2Str(_HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE state);
static void HNSMS_PrintSessions(void);

/*Extern declarations*/
extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);
void HNSMS_IsValidSessionAvailable(_HNSM_IN_OUT_ BOOLEAN *is_session_valid);
extern void HNSMS_RemoveHandleFromFreedSessionList(ULONG session_handle);


/****************************************************************************
*
*  Function Name:  HNSMS_SessionInit
*  Description   :    Initialize all of the sessions (to be called at module init)
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_SessionInit(void)
{
    UBYTE idx = 0;
#ifdef SEM_DEBUG
    int stat = -1;
#endif

    memset(f_hnsms_session, 0x00, (HNSMS_MAX_SESSIONS * sizeof(HNSMS_Session)));

#ifndef SEM_DEBUG
        (void)X_NDS_OS_CreateSemaphore( &sem_handle, 1 );
#else
        stat = X_NDS_OS_CreateSemaphore( &sem_handle, 1, "HNSM::SRVSession" );
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_SessionInit X_NDS_OS_CreateSemaphore[0x%X]", stat));
#endif


    for ( ; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        f_hnsms_session[idx].ConnectionID = HNSM_CONNECTION_ID_ILLEGAL;
        f_hnsms_session[idx].SessionHandle = HNSMS_SESSION_HANDLE_ILLEGAL;
        f_hnsms_session[idx].context_id = CONTEXT_ID_INVALID;
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionTerm
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_SessionTerm(void)
{
    UBYTE idx = 0;

    for ( ; idx < HNSMS_MAX_SESSIONS; idx++)
    {
#ifdef ENABLE_REF_API_SUPPORT
        HNSMS_RemoveHandleFromFreedSessionList(f_hnsms_session[idx].SessionHandle);
#endif
        HNSMS_SessionFree(&f_hnsms_session[idx]);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionInitialize
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_SessionInitialize( _HNSM_IN_OUT_ HNSMS_Session* pSession,
                                _HNSM_IN_ LONG Connection_ID)
{
    HNSM_INT_STATUS status;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionInitialize"));

    pSession->SessionInfo = E_HNSMS_SESSION_INFO_UNDEF;
    pSession->ConnectionID = Connection_ID;
    pSession->AVTransportID = pSession->ConnectionID;
    pSession->player_session_handle = PLAYER_INVALID_SESSION_HANDLE;
    pSession->hnsms_session_state = E_HNSMS_SESSION_STATE_UNDEFINED;
    pSession->hnsms_xml_transport_state = E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT;
    pSession->timeOutAlarmHdl  = SYSTEMALARM_HANDLE_ILLEGAL;
    pSession->session_error = E_HNSMS_SESSION_ERROR_TYPE_UNDEFINED;
    pSession->error_reason = 0;
    pSession->udn_id = HNSMS_UDN_ID_ILLEGAL;
    pSession->notify_ms_session_cancelled = FALSE;
    pSession->ms_error = MS_STATUS_OK;
    pSession->context_id = CONTEXT_ID_INVALID;
    pSession->client_id = 0;
    pSession->transition_type = E_HNSMS_TRANSITION_TYPE_NONE;
    pSession->playSpeed = 1000;
    pSession->rb_handle = XPVR_RB_HANDLE_ILLEGAL;

    memset (pSession->src_url, 0, HNSM_URL_MAX_LENGTH);
    memset (pSession->horizontal_dev_ip_addr, 0, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);
    memset (pSession->http_query_params, 0, HNSM_URL_QUERY_PARAMS_MAX_LENGTH);

    status = HNSMS_LIST_New (&pSession->qAsync_action_list);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return sessionhandle[%d] status [%d] session type [%d] connection id [%d]",
        pSession->SessionHandle,
        status,
        pSession->SessionInfo,
        pSession->ConnectionID));

    return status;
}

/****************************************************************************
*
*  Function Name : HNSMS_AllocateNewSession
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session* HNSMS_AllocateNewSession(void)
{
    ULONG idx = 0;
    HNSMS_Session* hnsmsSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_AllocateNewSession"));

    f_unique_session_handle++;

    if (f_unique_session_handle == HNSMS_SESSION_HANDLE_ILLEGAL)
    {
        f_unique_session_handle = 1u;
    }

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if (f_hnsms_session[idx].SessionHandle == HNSMS_SESSION_HANDLE_ILLEGAL)
        {
            f_hnsms_session[idx].SessionHandle = f_unique_session_handle;
            hnsmsSession = &(f_hnsms_session[idx]);
            break;
        }/*End of If*/
    }/*End of for loop*/

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return hnsmsSession[0x%X]", hnsmsSession));

    return hnsmsSession;
}

void HNSMS_SetMSErrorInSession(HNSMS_Session *session)
{
    /*if some other error is not already set*/
    if(session->notify_ms_session_cancelled != TRUE)
    {
        /*Mark the flag as TRUE , MS need error code "Cancelled" when session is closed
          without callings the MS_OpenItem . Otherwise URL entry is never cleared seamlessly*/
        session->notify_ms_session_cancelled = TRUE;
        session->ms_error = MS_STATUS_OPERATION_CANCELED;
    }
    /*otherwise error has been already set in sesison; dponot override*/
}



/****************************************************************************
*
*  Function Name:  HNSMS_StopHorizontalSession
*  Description   :When session is timed out or when servces go down or when teardown is called
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_StopHorizontalSession(HNSMS_Session *session)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    STATUS plyr_status;
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    XULONG prog_id = 0;
    PLAYER_CONFIG_PARAM config = {0};
    PLAYER_RB_RETAINER_CONFIG_PARAM rb_retainer_config_param = {0};
    HNSM_DECLARE_FUNCTION("HNSMS_StopHorizontalSession");

    HNSMS_UtilTimeOut_CancelAlarm(session);

    if (session->player_session_handle != PLAYER_INVALID_SESSION_HANDLE &&
       ((session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING) ||
        (session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTED)))
    {
        /*HNSM going down; no need to set any timers;session should be freed
                    as soon as player stops the session; for ref
          HNSM session timed out:
              streaming start timeout - session should be freed
                    as soon as player stops the session sice request for create playsession could
                    have come from illegitimate client
              keepalive timeout -session should be freed as soon as player stops the session
          HNSM session torn -session should be freed as soon as player stops the session*/

        /*This wont affect legacy*/
        HNSMS_CLEAR_TIMER_INFO(session->SessionInfo);

        /*ms requrst status to be notified only when player eas never started*/
        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING)
        {
            /*if some other error is nmot already set; the error will finallky be
            sent once player has stopped the session*/
            HNSMS_SetMSErrorInSession(session);
        }
#ifdef ENABLE_REF_API_SUPPORT
        if(session->param.req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
        {
            /* Even if play position is passed from CD as 0 it has to be considered as valid and stored*/
            if(session->play_position_info.is_valid_play_position == TRUE)
            {
                /*CD APP passess 0x7FFFFFFF play position for Audio & Subtitle language changes*/
                if(session->play_position_info.play_position == HNSM_INVALID_PLAY_POSITION)
                {
                    /* Based on the stop mode value decision to retain rb or not is taken */
                    rb_retainer_config_param.type = PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_AUDIO_SUBTITLE_CHANGE;
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, " Invalid play_position used for PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_AUDIO_SUBTITLE_CHANGE"));
                }
                else
                {
                    rb_retainer_config_param.type = PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_FOLLOW_ME;
                    rb_retainer_config_param.param.rb_retain_last_play_pos = (session->play_position_info.play_position * 1000);
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, " Valid play_position used for PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_FOLLOW_ME"));
                }
            }

            config.config_type = PLAYER_CONFIG_TYPE_RB_RETAINER_CONFIG;
            config.plugin_config_param = (void *) &rb_retainer_config_param;
            plyr_status = PLAYER_SetConfig (session->player_session_handle, config);

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, " PLAYER_SetConfig %d", plyr_status));
        }
        else if ((session->param.req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING)
                && (session->play_position_info.is_valid_play_position == TRUE)
                && (session->play_position_info.play_position != HNSM_INVALID_PLAY_POSITION))
        {
           sscanf(&session->param.instance_id[HNSM_PLAY_SESSION_CS_PLAY_ID_START_INDEX],"%lu",&prog_id);
           status = HNSMS_StoreToCatalog(prog_id, (session->play_position_info.play_position * 1000));
           HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, " Play position %ld should be stored into catalog %d", session->play_position_info.play_position,status));
        }
#endif
        plyr_status = PLAYER_StopSession(session->player_session_handle,
                                         stop_mode, (LONG)PLAYER_ERROR_REASON_OK);

        if (PLAYER_STATUS_OK != plyr_status)
        {
            /* This case is not expected so no error handling is there */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player stop is failed plyr_status %d", plyr_status));
        }
        else
        {
            HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STOPING);
            status = HNSM_INT_STATUS_OK;
        }
    }
    /*undefined state; starting pending state; stopped state*/
    else if (session->hnsms_session_state != E_HNSMS_SESSION_STATE_STOPING)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Calling session free [%d]", session->SessionHandle));

        /*undefined state:services going down;will come for ref if streaming start timer was running */
        /*Starting pending state; services going down*/
        /*if some other error is not already set*/
        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING_PENDING)
        {
            HNSMS_SetMSErrorInSession(session);

            HNSMS_NotifyErrorToMS(session);
        }

        /*session not yt started;
        if timeout: free the session imemdiately; just ppush the handle to fred list so that teardown succeeds
        if services going down, free the session immediuately; donot push the handle to freed session list
        if called from teardown flow, free the session immediuately; donot push the handle to freed session list*/

#ifdef ENABLE_REF_API_SUPPORT
            if(session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
            {
                HNSMS_RemoveHandleFromFreedSessionList(session->SessionHandle);
            }
            else
            {
                /*if session is not already torn then only add to the list*/
                if(!(session->SessionInfo & E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED))
                {
                    HNSMS_AddHandleToFreedSessionList(session->SessionHandle);
                }
                else
                {
                /* its possible that uplayer error was raised before playsession deletion in that case store lpp directly from here */
                    if((session->param.req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING) && (session->play_position_info.is_valid_play_position == TRUE) && (session->play_position_info.play_position != HNSM_INVALID_PLAY_POSITION))
                    {
                        sscanf(&session->param.instance_id[HNSM_PLAY_SESSION_CS_PLAY_ID_START_INDEX],"%lu",&prog_id);
                        status = HNSMS_StoreToCatalog(prog_id, (session->play_position_info.play_position * 1000));
                    }
                }
            }
#endif
        HNSMS_SessionFree(session);

        status = HNSM_INT_STATUS_OK;
    }
    else if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_STOPING)
    {
        status = HNSM_INT_STATUS_OK;
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_StopSessionOnError
*  Description   :This funciton is used to clean up RB when timeout happens,
                  in case of vertical device
*  Parameters    :
*  Returns       :
*
*****************************************************************************/

HNSM_INT_STATUS HNSMS_StopSessionOnError(HNSMS_Session *session)
{
    STATUS plyr_status = PLAYER_STATUS_ERROR;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMS_StopSessionOnError");

    if(session->stream_type != E_HNSMS_STREAM_TYPE_PLAYBACK)
    {
        plyr_status = PLAYER_Execute(session->player_session_handle, PLAYER_COMMAND_STOP_RB, NULL);
        if (PLAYER_STATUS_OK != plyr_status)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player stop failed player_status %d", plyr_status));
        }
    }
    status = HNSMS_StopSession(session);
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_StopSession
*  Description   :This funciton is only for vertical device
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_StopSession(HNSMS_Session *session)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    STATUS plyr_status;
    HNSM_DECLARE_FUNCTION("HNSMS_StopSession");

    HNSMS_UtilTimeOut_CancelAlarm(session);

    if (session->player_session_handle != PLAYER_INVALID_SESSION_HANDLE &&
       ((session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING) ||
        (session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTED)))
    {

        plyr_status = PLAYER_StopSession(session->player_session_handle,
                                         PLAYER_STOP_MODE_DEFAULT, (LONG)PLAYER_ERROR_REASON_OK);

        if (PLAYER_STATUS_OK != plyr_status)
        {
            /* This case is not expected so no error handling is there */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player stop is failed plyr_status %d", plyr_status));
        }
        else
        {
            HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STOPING);
            status = HNSM_INT_STATUS_OK;
        }
    }
    else if (session->hnsms_session_state != E_HNSMS_SESSION_STATE_STOPING)
    {
        /* This handles following use cases
         * 1) prepare connection request came from IPC after that no request from IPC
         * 2) SetNextAvt request came from IPC after that no request from IPC
         * 3) SetAVT request came from IPC after that no request from IPC
         * 4) Stop request came from IPC after that no request from IPC
         * 5) Play request came from IPC and it is in pending case and after that no request from IPC
         */
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Calling Connection Complete [%d]", session->ConnectionID ));

        if(session->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
        {
            status = HNSMS_ConnectionComplete(session);
        }
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  HNSAMS_StopAllActiveSessions
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_StopAllActiveSessions(void)
{
    ULONG idx = 0;
    HNSMS_Session *session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMS_StopAllActiveSessions");
    HNSM_LOG_FN_ENTRY() ;

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        session = &(f_hnsms_session[idx]);
        /*for vertical check conection ID*/
        if(session->ConnectionID != HNSM_CONNECTION_ID_ILLEGAL)
        {
            session->session_error = E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED;
            (void)HNSMS_StopSessionOnError(session);
        }
        /*for horizontal check hnsm session handle*/
        else if(session->SessionHandle != HNSMS_SESSION_HANDLE_ILLEGAL)
        {
            session->session_error = E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED;
            HNSMS_StopHorizontalSession(session);
        }
    }

    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionFree
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_SessionFree( _HNSM_IN_ HNSMS_Session *pSession)
{
    SVM_CLIENT_PARAMS client_params;
    STATUS status = NOT_OK;
    HNSMS_Session *pPendingSession = NULL;
    ULONG local_client_id = 0;

    /*For PCLint; status not accessed*/
    status = status;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionFree"));
    HNSM_LOG_FN_ENTRY() ;

    if (pSession->qAsync_action_list !=NULL)
    {
        HNSMS_LIST_Free (pSession ->qAsync_action_list);
        pSession->qAsync_action_list = NULL;
    }

    if(pSession->udn_id != HNSMS_UDN_ID_ILLEGAL)
    {
        HNSMS_FreeClientUDNInfo(pSession->udn_id);
        pSession->udn_id = HNSMS_UDN_ID_ILLEGAL;
    }

    if(pSession->client_id != 0)
    {
        if (pSession->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
        {
            client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        }
        else if (pSession->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
        {
            client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        }
        local_client_id = pSession->client_id;
        pSession->client_id = 0;
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"SessionHandle [%d] connection id [%d] context id [%d]",
                        pSession->SessionHandle,
                        pSession->ConnectionID,
                        pSession->context_id));

    if(pSession->context_id != CONTEXT_ID_INVALID)
    {
        if (OK != (status = APIDestroyContext(pSession->context_id)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                            "APIDestroyContext failed context Id [%d] status %d\n",
                            pSession->context_id,
                            status));
        }
    }

    pSession->context_id = CONTEXT_ID_INVALID;

#ifdef ENABLE_REF_API_SUPPORT
    memset(&pSession->param, 0x00, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));
    memset(&pSession->get_audio_resp, 0x00, sizeof(HNSM_PLAY_SESSION_GET_AUD_RESPONSE));
    memset(&pSession->get_subt_resp, 0x00, sizeof(HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE));
    pSession->play_position_info.is_valid_play_position = FALSE;
    pSession->play_position_info.play_position = 0;
    pSession->keep_alive_rate = 0;
#endif

    /* cancel time out timer */
    HNSMS_UtilTimeOut_CancelAlarm(pSession);

    /*this is how we identify free sessions*/
    pSession->SessionHandle = HNSMS_SESSION_HANDLE_ILLEGAL;
    pSession->SessionInfo = E_HNSMS_SESSION_INFO_UNDEF;

    /* this is how we identify free slots */
    pSession->ConnectionID = HNSM_CONNECTION_ID_ILLEGAL;
    pSession->hnsms_session_state = E_HNSMS_SESSION_STATE_UNDEFINED;
    pSession->notify_ms_session_cancelled =  FALSE;
    pSession->ms_error = MS_STATUS_OK;

    memset (pSession->src_url, 0, HNSM_URL_MAX_LENGTH);
    memset (pSession->horizontal_dev_ip_addr, 0, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);
    memset (pSession->http_query_params, 0, HNSM_URL_QUERY_PARAMS_MAX_LENGTH);

    if(local_client_id != 0)
    {
        /*
         * If the client is not using by any other session, clear client
         * and remote device info.
         */
        pPendingSession = HNSMS_SessionGetByClientID(local_client_id);
        if(!pPendingSession)
        {
            SVM_ClientGetInfo(local_client_id, &client_params);
            SVM_RemoveRemoteDevice(client_params.params.remote_device_id);
            SVM_ClientFreeSlot(local_client_id);
        }
    }
    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetPendingSessionByClientUDNID
*  Description   : The function is used only for vertical device
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetPendingSessionByClientUDNID(_HNSM_IN_ ULONG client_udn_id)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;
    HNSMS_PrintSessions();

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetPendingSessionByClientUDNID"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((f_hnsms_session[idx].udn_id == client_udn_id)
            && (f_hnsms_session[idx].hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING_PENDING))
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Input client UDN id [%d] retuned Session [0X%X]",
                    client_udn_id ,pSession));
    return pSession;
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetByConnectionID
*  Description   :This function is used only for vertical device
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetByConnectionID(_HNSM_IN_ LONG connection_id)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetByConnectionID"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if (f_hnsms_session[idx].ConnectionID == connection_id)
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Input connection_id [%d] retuned Session [0X%X]",
                    connection_id ,pSession));
    return pSession;
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetByClientID
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetByClientID(_HNSM_IN_ ULONG client_id)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetByClientID"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if (f_hnsms_session[idx].client_id == client_id)
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Input client_id [%d] retuned Session [0X%X]",
        client_id, pSession));
    return pSession;
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetByAVTransportID
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetByAVTransportID(_HNSM_IN_ LONG av_transport_id)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetByAVTransportID"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ( (f_hnsms_session[idx].ConnectionID != HNSM_CONNECTION_ID_ILLEGAL) &&
             (f_hnsms_session[idx].AVTransportID == av_transport_id))
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Input AVT Transport id [%d] retuned Session [0X%X]",
        av_transport_id,pSession));
    return  pSession;
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetByHNSMSSessionHandle
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetByHNSMSSessionHandle(_HNSM_IN_ HNSMS_SESSION_HANDLE SessionHandle)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetByHNSMSSessionHandle"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if (f_hnsms_session[idx].SessionHandle == SessionHandle)
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, " Input SessionHandle [%d] retuned Session [0X%X] ",
        SessionHandle,pSession));
    return  pSession;
}

STATUS HNSMS_SessionGetXconnBySessionHandle(HNSMS_SESSION_HANDLE playSessionID, XCONNECTION *xconn)
{
     HNSMS_Session *pSession = NULL;
     CONTEXT *context = NULL;
     STATUS status = NOT_OK;

     HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetXconnBySessionHandle"));
     pSession = HNSMS_SessionGetByHNSMSSessionHandle(playSessionID);

     if ((pSession != NULL) && (xconn != NULL))
     {
        CONTEXT_GetContextByID(pSession->context_id, &context);
        if (context != NULL)
        {
           *xconn = context->xconn;
            status = OK;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "returns xconn %d", *xconn));
        }
     }

     HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "returns status %d", status));
     return status;
}

/****************************************************************************
*
*  Function Name :  HNSMS_SessionGetActiveVerticalHorizontalStreamingSessions
*  Description   : Function return all active HNSM sessions with Horizontal,vertical devices
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_SessionGetActiveVerticalHorizontalStreamingSessions(HNSMS_SESSION_HANDLE *ptr_hnsm_session, uint8_t *num_sessions)
{

    ULONG idx = 0;
    uint8_t matching_sessions = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetActiveVerticalHorizontalStreamingSessions"));
    HNSMS_PrintSessions();

    for (idx = 0u; ((idx < HNSMS_MAX_SESSIONS)&& (matching_sessions < *num_sessions)); idx++)
    {
        /*
         * Session count calculated only Horizontal and vertical device connection
         * In case of Horizontal, only (LIVE + TRANSCODE) or (PVR + TRANSCODE) is considered
         */
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            && (((f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
                 && ( ((f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_LIVE)
                      && (f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE))
                   || ((f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_PVR)
                      && (f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE))))
               || ((f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV))))
        {
            *ptr_hnsm_session = f_hnsms_session[idx].SessionHandle;
            ptr_hnsm_session++;
            matching_sessions++;
        }
    }

    *num_sessions = matching_sessions;
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetByContextID
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session * HNSMS_SessionGetByContextID(_HNSM_IN_ CONTEXT_ID context_id)
{
    ULONG idx = 0;
    HNSMS_Session *pSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetByContextID"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if (f_hnsms_session[idx].context_id == context_id)
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Input context_id [%d] retuned Session [0X%X]",
        context_id, pSession));
    return pSession;
}

STATUS HNSMS_SessionGetDeviceIpByContextID(_HNSM_IN_ CONTEXT_ID context_id, _HNSM_IN_ UBYTE* dev_ip_addr)
{
    HNSMS_Session *pSession = NULL;
    STATUS status = NOT_OK;

    pSession = HNSMS_SessionGetByContextID(context_id);
    if ((pSession != NULL) && (dev_ip_addr != NULL))
    {
        memcpy(dev_ip_addr, pSession->horizontal_dev_ip_addr, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);
        status = OK;
    }
    return status;
}

#ifdef ENABLE_REF_API_SUPPORT


/****************************************************************************
*
*  Function Name:  HNSMS_SessionFreeDLNAMTParams
*  Description   :Clears only partia paramters related to streaming
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_SessionFreeDLNAMTParams( _HNSM_IN_ HNSMS_Session *pSession)
{
    SVM_CLIENT_PARAMS client_params;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionFreeDLNAMTParams"));
    HNSM_LOG_FN_ENTRY() ;

    if (pSession->qAsync_action_list !=NULL)
    {
        HNSMS_LIST_Free (pSession ->qAsync_action_list);
        pSession->qAsync_action_list = NULL;
    }

    if(pSession->udn_id != HNSMS_UDN_ID_ILLEGAL)
    {
        HNSMS_FreeClientUDNInfo(pSession->udn_id);
        pSession->udn_id = HNSMS_UDN_ID_ILLEGAL;
    }

    if(pSession->client_id != 0)
    {
        if (pSession->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
        {
            client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        }
        else if (pSession->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
        {
            client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        }

        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"Removing Client and Remote Device client_id[%d]",
                        pSession->client_id));

        SVM_ClientGetInfo(pSession->client_id, &client_params);
        SVM_ClientFreeSlot(pSession->client_id);
        SVM_RemoveRemoteDevice(client_params.params.remote_device_id);

        pSession->client_id = 0;
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"SessionHandle [%d] connection id [%d] context id [%d]",
                        pSession->SessionHandle,
                        pSession->ConnectionID,
                        pSession->context_id));

    if(pSession->context_id != CONTEXT_ID_INVALID)
    {
        if (OK != APIDestroyContext(pSession->context_id))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                            "APIDestroyContext failed context Id [%d]\n",
                            pSession->context_id));
        }
    }

    pSession->context_id = CONTEXT_ID_INVALID;

    /* this is how we identify free slots */
    pSession->ConnectionID = HNSM_CONNECTION_ID_ILLEGAL;
    pSession->hnsms_session_state = E_HNSMS_SESSION_STATE_UNDEFINED;
    pSession->notify_ms_session_cancelled =  FALSE;
    pSession->ms_error = MS_STATUS_OK;

    memset (pSession->src_url, 0, HNSM_URL_MAX_LENGTH);
    memset (pSession->http_query_params, 0, HNSM_URL_QUERY_PARAMS_MAX_LENGTH);

    HNSMS_CLEAR_DLNA_INFO(pSession->SessionInfo);

    /*reset the wait for teardown bit; this is to ensure no residue on the
    same playsession for the second dlna mt request*/
    pSession->SessionInfo &= ~E_HNSMS_SESSION_INFO_WAIT_FOR_TEARDOWN;

    HNSM_LOG_FN_EXIT();
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
ULONG HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr)
{
    ULONG idx = 0;
    ULONG num_of_streaming_sessions = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            &&(strcmp((char *)dev_ip_addr,(char *)f_hnsms_session[idx].horizontal_dev_ip_addr) == 0))
        {
            if(!(f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
            {
                /*donot count the transder session which are independent of streaming*/
                num_of_streaming_sessions++;
            }
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active session on IP addr [%s] is [%d]",
                    dev_ip_addr, num_of_streaming_sessions));

    return num_of_streaming_sessions;
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetNumberOfTransferSessions
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
ULONG HNSMS_SessionGetNumberOfTransferSessions()
{
    ULONG idx = 0;
    ULONG num_of_Sessions = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetNumberOfTransferSessions"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            &&(f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
        {
            num_of_Sessions++;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active transfer sessionis [%d]",num_of_Sessions));
    return num_of_Sessions;
}



/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetNumberOfActiveStreamingClients
*  Description   :Number of horizontal Ip addresses currently streaming
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
ULONG HNSMS_SessionGetNumberOfActiveStreamingClients()
{
    ULONG idx = 0;
    ULONG num_of_client = 0;
    /*maintain the list of IP address for horizontal clients*/
    UBYTE dev_ip[MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS][HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];
    ULONG dev_ip_indx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetNumberOfActiveStreamingClients"));
    HNSMS_PrintSessions();

    memset(dev_ip, 0x00, (HNSM_REMOTE_DEVICE_IP_MAX_LENGTH*MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS));

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            && (f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
            && !(f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
        {
            for(dev_ip_indx = 0; dev_ip_indx < MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS; dev_ip_indx++)
            {
                /*if spome IP is set in the slot*/
                if(strlen(dev_ip[dev_ip_indx]))
                {
                    /*if IP already exists in the list*/
                    if(!strncmp((const char *)f_hnsms_session[idx].horizontal_dev_ip_addr,
                        (const char *)dev_ip[dev_ip_indx], HNSM_REMOTE_DEVICE_IP_MAX_LENGTH))
                    {
                        /*skip*/
                        break;
                    }
                }
                else
                {
                    strncpy((char *)dev_ip[dev_ip_indx], (const char *)f_hnsms_session[idx].horizontal_dev_ip_addr,
                        HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);
                    break;
                }
            }
        }
    }

    /*count number f clients now*/
    for(dev_ip_indx = 0; dev_ip_indx < MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS; dev_ip_indx++)
    {
        /*if spome IP is set in the slot*/
        if (strlen(dev_ip[dev_ip_indx]))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active horizonatl clients [%s]",dev_ip[dev_ip_indx]));
            num_of_client++;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active clients [%d]",num_of_client));
    return num_of_client;
}

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetNumberOfVerticalSessions
*  Description   : This will return the number of IP client box connected
*  Parameters    : None
*  Returns       : Number of Active IP clients
*
*****************************************************************************/
ULONG HNSMS_SessionGetNumberOfVerticalSessions(void)
{
    ULONG idx = 0;
    ULONG num_of_Sessions = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetNumberOfVerticalSessions"));

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            &&(f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV))
        {
            num_of_Sessions++;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active vertical session [%d]",num_of_Sessions));
    return num_of_Sessions;
}

#else

/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetNumberOfSessionsByDeviceIp
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
ULONG HNSMS_SessionGetNumberOfSessionsByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr)
{
    ULONG idx = 0;
    ULONG num_of_Sessions = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetNumberOfSessionsByDeviceIp"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            &&(strcmp((char *)dev_ip_addr,(char *)f_hnsms_session[idx].horizontal_dev_ip_addr) == 0))
        {
            num_of_Sessions++;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Number of active session on IP addr [%s] is [%d]",
                    dev_ip_addr, num_of_Sessions));
    return num_of_Sessions;
}

#endif


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetStreamingSessionByDeviceIp
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session *HNSMS_SessionGetStreamingSessionByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr, HNSMS_Session* session)
{
    HNSMS_Session *pSession = NULL;
    ULONG idx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SessionGetStreamingSessionByDeviceIp"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle)
            &&(strcmp((char *)dev_ip_addr,(char *)f_hnsms_session[idx].horizontal_dev_ip_addr) == 0)
            && (!(f_hnsms_session[idx].SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
            /*only if it doesnot matches the current session*/
            && (f_hnsms_session[idx].SessionHandle != session->SessionHandle))
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "retuned Session [0X%X]",pSession));
    return pSession;
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionGetPendingHorizontalDevice
*  Description   :Retrieves pending sesison for the device Ip
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_Session *HNSMS_SessionGetPendingHorizontalDevice(UBYTE* dev_ip_addr)
{
    HNSMS_Session *pSession = NULL;
    ULONG idx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsStreamingActiveOnSameDevice"));
    HNSMS_PrintSessions();

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        if ((f_hnsms_session[idx].hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING_PENDING)
            && (!strncmp(f_hnsms_session[idx].horizontal_dev_ip_addr, dev_ip_addr, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH))
            && (HNSMS_SESSION_HANDLE_ILLEGAL != f_hnsms_session[idx].SessionHandle))
        {
            pSession = &(f_hnsms_session[idx]);
            break;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Pending Session [0X%X]", pSession));
    return pSession;
}
/****************************************************************************
*
*  Function Name:  HNSMS_UpdateSessionState
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_UpdateSessionState(_HNSM_IN_OUT_ HNSMS_Session *session ,
    _HNSM_IN_ E_HNSMS_SESSION_STATE session_state)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_UpdateSessionState"));

    if (session != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Connection ID [%d] Session handle [%d] currents state [%s][%d] ==> next session state [%s][%d]",
            session->ConnectionID,
            session->SessionHandle,
            HNSMS_SessionState2Str(session->hnsms_session_state),
            session->hnsms_session_state,
            HNSMS_SessionState2Str(session_state),
            session_state));

        session->hnsms_session_state = session_state;
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_UpdateTransportState
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_UpdateTransportState(_HNSM_IN_OUT_ HNSMS_Session *session,
    _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transport_state)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_UpdateTransportState"));

    if (session != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Connection ID [%d] currents transport [%s][%d]  ==> next transport state [%s][%d]",
            session->ConnectionID,
            HNSMS_TransportState2Str(session->hnsms_xml_transport_state),
            session->hnsms_xml_transport_state,
            HNSMS_TransportState2Str(transport_state),
            transport_state));

        session->hnsms_xml_transport_state = transport_state;
    }
}


/****************************************************************************
*
*  Function Name:  HNSMS_SetSessionInfo
*  Description   :  this function sets the kind of request session is going to handlefor the session
*  Parameters    :session: HNSm session
*                       SessionInfo: type of request
*  Returns       : None
*
*****************************************************************************/
void HNSMS_SetSessionInfo(
                    _HNSM_IN_ HNSMS_Session *session,
                    _HNSM_IN_ E_HNSMS_SESSION_INFO session_info)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_SetSessionInfo"));

    if (session != NULL)
    {
        session->SessionInfo = session_info;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Connection ID [%d] session_type: 0x[%x]",
            session->ConnectionID,
            session->SessionInfo));
    }
}



/****************************************************************************
*
*  Function Name:  HNSMS_PrintSessions
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_PrintSessions(void)
{
#ifdef _DEBUG

    ULONG idx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_PrintSessions"));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"\n************HNSMS_PrintSessions Starts**********\n"));

    for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Session Index[%d] SessionHandle[%d] player sesison handle[%d], "
            " session state[%d], Query params [%s] ,srcurl[%s],"
            idx,
            f_hnsms_session[idx].SessionHandle,
            f_hnsms_session[idx].player_session_handle,
            f_hnsms_session[idx].hnsms_session_state,
            f_hnsms_session[idx].http_query_params,
            f_hnsms_session[idx].src_url));
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"\n************HNSMS_PrintSessions End**********\n"));
#endif
}



/****************************************************************************
*
*  Function Name:  HNSMS_IsValidSessionAvailable
*  Description   :Check for the available sessions
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_IsValidSessionAvailable(_HNSM_IN_OUT_ BOOLEAN *is_session_valid)
{
    HNSMS_Session *session = NULL;
    ULONG idx;

        for (idx = 0u; idx < HNSMS_MAX_SESSIONS; idx++)
        {
            session = &(f_hnsms_session[idx]);
            if(session->SessionHandle != HNSMS_SESSION_HANDLE_ILLEGAL)
                *is_session_valid=TRUE;
        }
}

/****************************************************************************
*
*  Function Name:   HNSMS_GetMaxHorizontalStreamingSession
*  Description   :     This function return the maximum number of horizontal streaming session allowed
*                           which was set by the card personal bit
*  Parameters    :    None
*  Returns       :      Maximum number of horizontal streaming session allowed
*
*****************************************************************************/
ULONG HNSMS_GetMaxHorizontalStreamingSession(void)
{
    ULONG max_horizontal_streaming_session = 0;

    if(sem_handle)
    {
        (void)X_NDS_OS_RequestSemaphore(sem_handle);
    }
    max_horizontal_streaming_session = f_max_horizontal_streaming_session;
    if(sem_handle)
    {
        (void)X_NDS_OS_ReleaseSemaphore(sem_handle);
    }
    return max_horizontal_streaming_session;
}

/****************************************************************************
*
*  Function Name :   HNSMS_SetMaxHorizontalStreamingSession
*  Description   :   Set the maximum number of horizontal streaming session. Also check if
*  Parameters    :   IN - Maximum number of horizontal streaming session to be set/allowed
*  Returns       :   None
*
*****************************************************************************/
void HNSMS_SetMaxHorizontalStreamingSession(_HNSM_IN_ ULONG max_horizontal_streaming_session)
{
    HNSMS_Session *session = NULL;
    ULONG current_horizontal_streaming_session = 0;
    ULONG idx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_SetMaxHorizontalStreamingSession"));

    /* Check if the number sent doesn't exceed the maximum number of sessions allowed by XPVR  if it exceeds then reset the number
            of sessions to zero */
    if(max_horizontal_streaming_session > MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"\nHNSMS_SetMaxHorizontalStreamingSession Failed - Param [%d] Max [%d]\n",
            max_horizontal_streaming_session, MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS));
        max_horizontal_streaming_session = 0;
    }
    if(sem_handle)
    {
        (void)X_NDS_OS_RequestSemaphore(sem_handle);
    }
    f_max_horizontal_streaming_session = max_horizontal_streaming_session;
    if(sem_handle)
    {
        (void)X_NDS_OS_ReleaseSemaphore(sem_handle);
    }
    /* Get the current number of horizontal streaming session. If the number of horizontal streaming session is
        more than allowed then start stopping it */
    current_horizontal_streaming_session = HNSMS_SessionGetNumberOfActiveStreamingClients();
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"\nHNSMS_SetMaxHorizontalStreamingSession - Current [%d] Max [%d]\n",
        current_horizontal_streaming_session, max_horizontal_streaming_session));
    while((max_horizontal_streaming_session < current_horizontal_streaming_session) &&
        (idx < HNSMS_MAX_SESSIONS))
    {
        /* Stop the sessions according to the index  */
        session = &(f_hnsms_session[idx]);
        if(session->SessionHandle != HNSMS_SESSION_HANDLE_ILLEGAL)
        {
            session->session_error = E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED;
            HNSMS_StopHorizontalSession(session);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"\nHNSMS_SetMaxHorizontalStreamingSession - Stop [%d] Session\n",idx));
            current_horizontal_streaming_session--;
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"\nHNSMS_SetMaxHorizontalStreamingSession - Current [%d] idx [%d]\n",
                            current_horizontal_streaming_session, idx));
        idx++;
    }
}

#if HNSM_DEBUG_LEVEL > 0


/****************************************************************************
*
*  Function Name:  HNSMS_TransportState2Str
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BYTE *HNSMS_TransportState2Str(_HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE state)
{
    switch (state)
    {
    case E_HNSM_XML_TRANSPORT_STATE_UNDEF:
        return (BYTE *)"undef";
    case E_HNSM_XML_TRANSPORT_STATE_STOPPED:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_STOPPED";
    case E_HNSM_XML_TRANSPORT_STATE_PLAYING:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_PLAYING";
    case E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING";
    case E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK";
    case E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING";
    case E_HNSM_XML_TRANSPORT_STATE_RECORDING:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_RECORDING";
    case E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT:
        return (BYTE *)"E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT";
    }
    return (BYTE *)"unknown";
}


/****************************************************************************
*
*  Function Name:  HNSMS_SessionState2Str
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BYTE *HNSMS_SessionState2Str(_HNSM_IN_ E_HNSMS_SESSION_STATE state)
{
    switch (state)
    {
    case E_HNSMS_SESSION_STATE_UNDEFINED:
        return (BYTE *)"undef";
    case E_HNSMS_SESSION_STATE_PREPARED:
        return (BYTE *)"E_HNSMS_SESSION_STATE_PREPARED";
    case E_HNSMS_SESSION_STATE_VALIDATED:
        return (BYTE *)"E_HNSMS_SESSION_STATE_VALIDATED";
    case E_HNSMS_SESSION_STATE_INITAILISED:
        return (BYTE *)"E_HNSMS_SESSION_STATE_INITAILISED";
    case E_HNSMS_SESSION_STATE_STARTING:
        return (BYTE *)"E_HNSMS_SESSION_STATE_STARTING";
    case E_HNSMS_SESSION_STATE_STARTING_PENDING:
        return (BYTE *)"E_HNSMS_SESSION_STATE_STARTING_PENDING";
    case E_HNSMS_SESSION_STATE_STARTED:
        return (BYTE *)"E_HNSMS_SESSION_STATE_STARTED";
    case E_HNSMS_SESSION_STATE_STOPING:
        return (BYTE *)"E_HNSMS_SESSION_STATE_STOPING";
    case E_HNSMS_SESSION_STATE_STOPPED:
        return (BYTE *)"E_HNSMS_SESSION_STATE_STOPPED";
    case E_HNSMS_SESSION_STATE_LAST:
        return (BYTE *)"E_HNSMS_SESSION_STATE_LAST";
    }
    return (BYTE *)"unknown";
}
#endif

