/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Home Network streaming manager
*  Task/Module Name    : Interface to deal with XTV Unified Player
*  File Name           : MGUP.c
*  Author              : Kunal Kishor
*
*  Description         : TODO
******************************************************************************/

/* System includes */
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* XTV includes */
#include "xtvtypes.h"

#include "uplayer.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apicommon.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "coredbg.h"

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
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_xml.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_cm.h"
#include "hnsm_srv_svm.h"
#include "hnsm_log.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_player.h"
#include "hnsm_srv_horizontal_dev.h"


#define ILLEGAL_CLIENT_HANDLE (0xffff)
/*
*  ! static variables
*/

static PLAYER_CLIENT_HANDLE f_hnsm_plyr_handle = ILLEGAL_CLIENT_HANDLE;

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
static STATUS HNSMS_UnifiedPlayerClBk(_HNSM_IN_ PLAYER_CLIENT_HANDLE client_handle,
     _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params);

static void HNSMS_NotifySessionError(_HNSM_IN_ HNSMS_Session *session);

static HNSM_INT_STATUS HNSMS_HandledUplayerCBForHorizontalDevice(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params);
static HNSM_INT_STATUS HNSMS_HandledUplayerCBForVerticalDevice(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params);
static void HNSMS_HandledUplayerEventForHorizontalDevice(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload);
static void HNSMS_HandledUplayerEventForVerticalDevice(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload);
/****************************************************************************
*
*  Function Name:  HNSM_PLAYER_Init
*  Description   :    Register HNSM as a client with player.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_PLAYER_Init( void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    STATUS player_status = PLAYER_STATUS_ERROR;
    LONG client_data = HNSM_INVALID_CLIENT_VALUE;
    PLAYER_NOTIFY_EVENT_MASK event_group;

    event_group = PLAYER_NOTIFY_EVENT_STYPE_LIVE_TO_HTTP
        | PLAYER_NOTIFY_EVENT_STYPE_STREAM_TO_HORIZONTAL_DEVICE
        | PLAYER_NOTIFY_EVENT_STYPE_CONTENT_STREAMING
        | PLAYER_NOTIFY_EVENT_STYPE_LIVE_STREAMING
        | PLAYER_NOTIFY_EVENT_STYPE_PLAY_TO_HORIZONTAL_DEVICE
        | PLAYER_NOTIFY_EVENT_STYPE_SIDELOAD
        | PLAYER_NOTIFY_EVENT_STYPE_FILE_TRANSFER;

    HNSM_DECLARE_FUNCTION(("HNSM_PLAYER_Init"));
    HNSM_LOG_FN_ENTRY() ;

    player_status = PLAYER_RegisterClient((UBYTE *) "CLIENT_HNSM_GATEWAY",
           (PLAYER_CLIENT_CALLBACK_FUNC)HNSMS_UnifiedPlayerClBk,
            client_data,
            event_group,
            &f_hnsm_plyr_handle);

    if ( PLAYER_STATUS_OK == player_status)
    {
        status = HNSM_INT_STATUS_OK;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Player register is succesful player handle [%d]", f_hnsm_plyr_handle));
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "PLAYER_RegisterClient failed or nCallback is NULL!!!%d", player_status));
    }

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSM_PLAYER_Term
*  Description   :    Deregister HNSM from player.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_PLAYER_Term(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    STATUS player_status = PLAYER_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSM_PLAYER_Term"));
    HNSM_LOG_FN_ENTRY() ;

    if (f_hnsm_plyr_handle != ILLEGAL_CLIENT_HANDLE)
    {
        player_status = PLAYER_UnRegisterClient(f_hnsm_plyr_handle);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "player handle [%d] status [%d]", f_hnsm_plyr_handle, status));

        if (player_status == PLAYER_STATUS_OK)
        {
            f_hnsm_plyr_handle = ILLEGAL_CLIENT_HANDLE;
            status = HNSM_INT_STATUS_OK;
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Player Deregister is unsuccesful"));
        }
    }

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandlePlayerEvent
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/

void HNSMS_HandlePlayerEvent(_HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandlePlayerEvent"));
    HNSM_LOG_FN_ENTRY() ;

    session = HNSMS_SessionGetByHNSMSSessionHandle(payload->session_handle);

    if (session != NULL)
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Connection ID %d hnsm session handle[%d] state %d session_error:%d",
                        session->ConnectionID,
                        session->SessionHandle,
                        session->hnsms_session_state,
                        session->session_error));

        if (session->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
        {
            HNSMS_HandledUplayerEventForVerticalDevice(session, payload);
        }
        else if (session->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
        {
            HNSMS_HandledUplayerEventForHorizontalDevice(session, payload);
        }
        else
        {
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhandled session SessionInfo , hence ignored SessionInfo 0x%x",
                session->SessionInfo));
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandledUplayerEventForHorizontalDevice
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandledUplayerEventForHorizontalDevice(_HNSM_IN_ HNSMS_Session *session,
    _HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_HandledUplayerEventForHorizontalDevice"));

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "player notified state : %d", payload->player_notify_session_state));

    switch (payload->player_notify_session_state)
    {
        case PLAYER_NOTIFY_SESSION_STARTED:
            HNSMS_UpdateSessionState(session ,E_HNSMS_SESSION_STATE_STARTED);
            break;

        case PLAYER_NOTIFY_SESSION_STOPPED:
            HNSMS_HandlePlayerStopEventForHorizontalDevice(session);
         break;

        default:
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Unhandled notification: %d", payload->player_notify_session_state));
        break;
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandledUplayerEventForVerticalDevice
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandledUplayerEventForVerticalDevice(_HNSM_IN_ HNSMS_Session *session,
    _HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_HandledUplayerEventForVerticalDevice"));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " payload->state %d has come for Connection ID %d and session handle %d",
                    payload->state , session->ConnectionID, session->SessionHandle));
        switch (payload->state)
        {
            case HNSMS_TRANSPORT_STATE_STOPPED:
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "HNSMS_TRANSPORT_STATE_STOPPED has come for Connection ID %d",
                                session->ConnectionID));

                /* Set the hnsms state to stopped */
                HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STOPPED);

                /* Set the player session handle to invalid */
                session->player_session_handle = PLAYER_INVALID_SESSION_HANDLE;

                /* if ConnectionID is illegal it means play called on same CM
                 * so stop is happening in the old session, so connection complete
                 * to be triggered for the session
                 */

                if ((session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
                    session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED ||
                    session->session_error == E_HNSMS_SESSION_ERROR_TYPE_COMMUNICATION ||
                    session->session_error == E_HNSMS_SESSION_ERROR_TYPE_WRITE_DELAY)
                    ||(session->ConnectionID == HNSM_CONNECTION_ID_ILLEGAL))
                {
                    HNSMS_UpdateTransportState(session, E_HNSM_XML_TRANSPORT_STATE_STOPPED);

                    /* Incase of connection is invalid not to send transport state stopped */
                    if(session->ConnectionID != HNSM_CONNECTION_ID_ILLEGAL)
                    {
                        HNSMS_NotifySessionError(session);
                    }
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "TimeoutOccurred So Calling Connection Complete Connection ID [%d]",
                                      session->ConnectionID ));

                        /* Stopped because of timeout so do the connection complete also */
                    HNSMS_ConnectionComplete (session);
                }
                else
                {
                    HNSMS_Util_SetTransportState(session, E_HNSM_XML_TRANSPORT_STATE_STOPPED, true/*send notification*/);

                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 9", "Sent STOPPED to IPC AVT Instance ID %d", session->AVTransportID));
                }
            }
            break;

            case HNSMS_TRANSPORT_STATE_STARTED :
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "HNSMS_TRANSPORT_STATE_STARTED has come for Connection ID [%d]",
                                session->ConnectionID));

                HNSMS_Util_SetTransportState(session, E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING, true /*send notification*/);
            }
            break;

            case HNSMS_TRANSPORT_STATE_PLAYING:
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "HNSMS_TRANSPORT_STATE_PLAYING has come for Connection ID [%d]",
                                session->ConnectionID));

                HNSMS_Util_SetTransportState(session, E_HNSM_XML_TRANSPORT_STATE_PLAYING, true /*send notification*/);
            }
            break;

            default:
            break;
        }
    }
/****************************************************************************
*
*  Function Name:  HNSMS_HandlePlayerError
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_HandlePlayerError(_HNSM_IN_ HNSMS_PLAYER_ERROR_PAYLOAD *payload)
{
    STATUS player_status = PLAYER_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandlePlayerError"));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "session handle [%d] Error reason: %d",
        payload->session->SessionHandle, payload->reason));

    switch (payload->reason)
    {
        case PLAYER_ERROR_REASON_MGW_NETWORK_ERROR:
        case PLAYER_ERROR_REASON_MGW_WRITE_DELAY_ERROR:
        {
            /*this error shall come only for vertical; check with RB if should be handled for horizontal as well*/
            if (payload->session!= NULL)
            {
                if(payload->reason == PLAYER_ERROR_REASON_MGW_NETWORK_ERROR)
                {
                    payload->session->session_error = E_HNSMS_SESSION_ERROR_TYPE_COMMUNICATION;
                }
                else if(payload->reason == PLAYER_ERROR_REASON_MGW_WRITE_DELAY_ERROR)
                {
                    payload->session->session_error = E_HNSMS_SESSION_ERROR_TYPE_WRITE_DELAY;
                }
            }

            player_status = PLAYER_StopSession(payload->session ->player_session_handle,
                            PLAYER_STOP_MODE_DEFAULT, payload->reason);

            HNSMS_UpdateSessionState(payload->session, E_HNSMS_SESSION_STATE_STOPING);

            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "session handle [%d] Player Stop session status: %d",
                payload->session->SessionHandle, player_status));
        }
        break;

        /*descrambling not allowed when servie is desuthorizeed and we try content straeming on the content
        alreadt recoded in unauthorized service*/
        case PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED:
        /*drm not entitled comes when we try streaming a content not streamable*/
        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
        default :
        /*handling is done only for horizontal device transcode connection*/
        if (payload->session->SessionInfo & (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV |
                                             E_HNSMS_SESSION_INFO_LIVE |
                                             E_HNSMS_SESSION_INFO_TRANSCODE))
        {
            if (payload->reason)
            {
                payload->session->error_reason = payload->reason;

                /*if hnsm state is less than started; there could be 2 possibilities; either xconnecion is
                created or not;
                If xconneciton is created the error will be propaged when we stop player with proper error code;
                as stop error reason; the error set here when notified will then be ignored
                If xconnection is not created, error will be propagated via hnsm request status when player
                finally stops the session*/
                if(payload->session->hnsms_session_state < E_HNSMS_SESSION_STATE_STARTED)
                {
                    /*set respective error code */
                    HNSMS_ConvertPlayerErrorReasonToMsStatus(payload->session->error_reason, (ULONG *)&payload->session->ms_error);
                    payload->session->notify_ms_session_cancelled = TRUE;
                }
            }

            /*keep the keepalive timer ticking*/

            /*donot free the session; just mark that we are waiting for teadown to be called
            this is because a seconcd dlna mt request should still be allowed on the session till teardown is called
            This is to handle the usecase when VGConnect closes the data socket and when user performs seek
            new DLNA MT request is sent on the same playsesson*/
            /*actual session free happens only if teardown is called or keepalive timesout*/
            payload->session->SessionInfo |= E_HNSMS_SESSION_INFO_WAIT_FOR_TEARDOWN;

            player_status = PLAYER_StopSession(payload->session ->player_session_handle,
                PLAYER_STOP_MODE_DEFAULT, (LONG)payload->reason);

            HNSMS_UpdateSessionState(payload->session, E_HNSMS_SESSION_STATE_STOPING);

            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "session handle [%d] Player Stop session status: %d",
                payload->session->SessionHandle, player_status));
        }
        else
        {
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Unhandled Status %d", payload->reason));
        }
        break;
    }
    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMS_UnifiedPlayerClBk
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static STATUS HNSMS_UnifiedPlayerClBk(_HNSM_IN_ PLAYER_CLIENT_HANDLE client_handle,
                  _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params)
{
    HNSM_INT_STATUS int_status = HNSM_INT_STATUS_NOT_OK;
    STATUS status = OK;
    HNSMS_Session *session = NULL;
    HNSM_DECLARE_FUNCTION(("HNSMS_UnifiedPlayerClBk"));

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "client_handle:%d ", client_handle ));

    if ((params != NULL) && (client_handle == f_hnsm_plyr_handle))
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "params->notification:%d param reason: %d",
                params->notification,params->reason));

        session = HNSMS_SessionGetByContextID(params->context_id);

        if(session != NULL)
        {
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "session->SessionInfo:%d ", session->SessionInfo));

            if (session->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
            {
                int_status = HNSMS_HandledUplayerCBForVerticalDevice(session, params);
            }
            else if (session->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
            {
                int_status = HNSMS_HandledUplayerCBForHorizontalDevice(session, params);
            }
            else
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhandled session type , hence ignored SessionInfo %d",
                    session->SessionInfo));
            }
        }
    }

    if(int_status != HNSM_INT_STATUS_OK)
    {
        status = NOT_OK;
    }
    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandledUplayerCBForHorizontalDevice
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_HandledUplayerCBForHorizontalDevice(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SESSION_PLAYER_EVENT_PAYLOAD ev_payload = {0};
    HNSMS_PLAYER_ERROR_PAYLOAD payload;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandledUplayerCBForHorizontalDevice"));

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Notified state: %d", params->notification));

    switch(params->notification)
    {
        case PLAYER_NOTIFY_SESSION_STARTED:
        case PLAYER_NOTIFY_SESSION_STOPPED :
        {
            ev_payload.session_handle = session->SessionHandle;
            ev_payload.jobType = HNSM_JOB_STREAM_LIVE_TO_HTTP;  /*need to finalize, new job type need to be defined*/
            ev_payload.player_notify_session_state = (ULONG)params->notification;
            if (params->notification == PLAYER_NOTIFY_SESSION_STARTED)
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " PLAYER_NOTIFY_SESSION_STARTED "));
            }
             else
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "PLAYER_NOTIFY_SESSION_STOPPED"));
            }
            if(HNSM_INT_STATUS_ASYNC == HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_PLAYER,
                                        &ev_payload, sizeof(HNSMS_SESSION_PLAYER_EVENT_PAYLOAD)))
            {
                status= HNSM_INT_STATUS_OK;
            }
         }
         break;
        case PLAYER_NOTIFY_SESSION_START_ERROR:
             /*Note Current Lower layer (MS) provides interface to Set the error
             before starting the xconn */
             HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "sent PLAYER_NOTIFY_SESSION_START_ERROR reason [%d] ",
                 params->reason));
             payload.reason = (ULONG)params->reason;
             payload.session = session;
             status = HNSM_SendMessage((HNSM_EVENT) EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR,
                 &payload, (UBYTE)sizeof(payload));
             break;
        case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "sent PLAYER_NOTIFY_SESSION_PLAY_ERROR reason [%d] ",
                params->reason));
            payload.reason = (ULONG)params->reason;
            payload.session = session;
            status = HNSM_SendMessage((HNSM_EVENT) EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR,
                &payload, (UBYTE)sizeof(payload));
        }
        break;
        case PLAYER_NOTIFY_SESSION_WARNING:
        {
            payload.session = session;
            payload.reason = (ULONG)params->reason;
            if(payload.reason == PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED)
            {
                status = HNSM_SendMessage((HNSM_EVENT) EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR,
                    &payload, (UBYTE)sizeof(payload));
            }
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "sent PLAYER_NOTIFY_SESSION_PLAY_ERROR reason [%d] ", params->reason));
        }
        break;
        default:
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Unhandled notification: %d", params->notification));
        break;
    }
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandledUplayerCBForverticalDevice
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_HandledUplayerCBForVerticalDevice(_HNSM_IN_ HNSMS_Session *session,
                                                               _HNSM_IN_ PLAYER_NOTIFY_PAYLOAD *params)
{
    HNSMS_PLAYER_ERROR_PAYLOAD payload;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandledUplayerCBForverticalDevice"));
    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Notified state: %d", params->notification));

    switch(params->notification)
    {
        case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            switch (params->reason)
            {
                case PLAYER_ERROR_REASON_MGW_NETWORK_ERROR :
                case PLAYER_ERROR_REASON_MGW_WRITE_DELAY_ERROR:
                payload.session = session;
                payload.reason = (ULONG)params->reason;
                status = HNSM_SendMessage((HNSM_EVENT) EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR,
                                &payload, (UBYTE)sizeof(payload));
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "sent EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR error_type[%d] ", params->reason));
                    break;
                default:
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhandled reason: %d", params->reason));
                    break;
            }
            break;

        case PLAYER_NOTIFY_SESSION_START_ERROR:
        case PLAYER_NOTIFY_SESSION_STOP_ERRROR:
        default:
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhanled notification: %d", params->notification));
        break;
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "status %d", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSessionError
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_NotifySessionError(_HNSM_IN_ HNSMS_Session *session)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_HandleSessionError"));

    if(session->session_error == E_HNSMS_SESSION_ERROR_TYPE_COMMUNICATION)
    {
        HNSMS_NotifyTransportStateStoppedWithError(session,HNSM_INT_STATUS_COMMUNICATION_ERROR);
    }
    else if(session->session_error == E_HNSMS_SESSION_ERROR_TYPE_WRITE_DELAY)
    {
        HNSMS_NotifyTransportStateStoppedWithError(session,HNSM_INT_STATUS_WRITE_DELAY_ERROR);
    }
    else
    {
        HNSMS_NotifyTransportStateStoppedWithError(session, HNSM_INT_STATUS_OK);
    }

    HNSM_LOG_FN_EXIT();
}

