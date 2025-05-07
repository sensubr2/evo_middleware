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

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"


#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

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
#include "coredbg.h"
#include "content_util.h"

#include "svm_remote_device.h"
#include "svm_client.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_avt.h"
#include "hnsm_log.h"

#include "locator.h"

#include "sac_support.h"

/* $$$$$$$$ Call from the Client $$$$$$$$$*/
/*
1. Prepare for Connection
2. Set Next Avt
3. Set AVT
4. AVT_Play
5. Stopped
6. Connection Complete
*/

#define IS_SESSION_STATE(state)   ((state > E_HNSMS_SESSION_STATE_UNDEFINED) &&\
                                   (state < E_HNSMS_SESSION_STATE_LAST))

#define IS_SET_NEXT_AVT_ALLOWED(state) (state >= E_HNSMS_SESSION_STATE_PREPARED)

#define IS_SET_AVT_ALLOWED(state)   (state >= E_HNSMS_SESSION_STATE_VALIDATED)

#define IS_PLAY_ALLOWED(state)    (state >= E_HNSMS_SESSION_STATE_INITAILISED)

#define IS_GET_POSITION_ALLOWED(state)    ((state == E_HNSM_XML_TRANSPORT_STATE_PLAYING) ||\
                                           (state == E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK))

#define IS_STOP_ALLOWED(state)   ((state == E_HNSMS_SESSION_STATE_STARTING) ||\
                                  (state == E_HNSMS_SESSION_STATE_STARTED))
#define IS_RB_START_ALLOWED(state)   ((state == E_HNSMS_SESSION_STATE_STARTING) ||\
                                      (state == E_HNSMS_SESSION_STATE_STARTED))

/*
*  ! static function
*/
static HNSM_INT_STATUS ActionInitiatePlay(_HNSM_IN_ HNSMS_Session *session,
    _HNSM_IN_ LOCATOR *locator);
HNSM_INT_STATUS CreateSrvRefFromURL(_HNSM_IN_ HNSMS_Session *session,
    _HNSM_OUT_ LOCATOR *locator);

static HNSM_INT_STATUS HNSMS_Process_AVT_PlayInSameCM(
                            HNSMS_Session *session,
                            _HNSM_OUT_ LONG *error_code,
                            _HNSM_OUT_ BYTE **error_text);

static bool IsSameServiceRequest(UBYTE *current_src_url,UBYTE *next_src_url);

/*Extern declarations*/
extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);


/****************************************************************************
*
*  Function Name:  HNSMS_AVT_HandleSetAvt
*  Description   :    dummy function as of now.Conflict resolution will be added later.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_AVT_HandleSetAvt(_HNSM_IN_ const HNSM_XML_Action *action_request,
                             _HNSM_OUT_ LONG *error_code,
                             _HNSM_OUT_ BYTE **error_text)
{
    HNSMS_Session *session;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    STATUS status = ERROR;
    E_HNSMS_STREAM_TYPE stream_type_requested = E_HNSMS_STREAM_TYPE_NONE;
    bool is_same_service = false;

    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_HandleSetAvt"));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 5", "Received SetAVTransportURI request from IPC AVT Instance ID %u", action_request->InstanceID));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT InstanceID ID[%d]", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id %d", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        if (!IS_SET_AVT_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        /*  copy source URL in session params*/

        is_same_service = IsSameServiceRequest((UBYTE*)action_request->params.avt_url.URI, session->src_url);

        memcpy(session->src_url, action_request->params.avt_url.URI, HNSM_URL_MAX_LENGTH);
        session->http_request_identifier = action_request->params.avt_url.URIMetaData.URI_tag;
        session->drm_session_id = action_request->params.avt_url.URIMetaData.vgdrm_tag;

        if (ParseUrlForStreamType(session->src_url, &stream_type_requested) != HNSM_INT_STATUS_OK)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "ParseUrlForStreamType Failed Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        GetSessionTransitionType(stream_type_requested, &session->stream_type, &session->transition_type, is_same_service);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d] IP Client sac4 session id[0x%x]",
                       action_request->InstanceID,
                       action_request->params.avt_url.URIMetaData.vgdrm_tag));

        /* set time out timer if prepare next is requested */
        HNSMS_UtilTimeOut_setAlarm(session, HNSMS_SESSION_STOP_TIMEOUT);

        /* If SetURI Is called for first, change the state to Initialised other wise,
         * it is case of doing channel change within same CM connection,
         * so just update the values and use it during play request.
         */
        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_VALIDATED)
        {
            HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_INITAILISED);
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SETAVT SUCCESFUL AVTransportID [%d]", session->AVTransportID ));
        hnsm_status = HNSM_INT_STATUS_OK;
    }while (0);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return status [%d] hnsm status [%d]", status, hnsm_status));

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_AVT_HandleSetNextAvt
*  Description   :    copies the AVT Play URL to HNSM session.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_AVT_HandleSetNextAvt (_HNSM_IN_ const HNSM_XML_Action *action_request,
                                 _HNSM_OUT_ HNSMS_SRV_AsyncActionData *pAsnc_data,
                                 _HNSM_OUT_  LONG *error_code,
                                 _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session;

    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_HandleSetNextAvt"));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 3", "Received SetNextAVTransportURI request from IPC AVT IntsanceID %u", action_request->InstanceID));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id %d", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        if (!IS_SET_NEXT_AVT_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        /* set time out timer if prepare next is requested */
        HNSMS_UtilTimeOut_setAlarm(session, HNSMS_SESSION_STOP_TIMEOUT);

        /*TODO onflict check (It will done latter )*/

        hnsm_status = HNSM_INT_STATUS_OK;
        /* Set the hnsms state */

        /* If SetNext Is called for first, change the state to validated other wise,
         * it is case of doing channel change within same CM connection,
         * so just update the values and use it during play request.
         */
        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_PREPARED)
        {
            HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_VALIDATED);
            session->stream_type = E_HNSMS_STREAM_TYPE_NONE;
        }
        session->transition_type = E_HNSMS_TRANSITION_TYPE_TRANSITIONING;               //We donot know the next URL type requested at this point;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SETNEXT SUCCESFUL AVTransportID [%d]", session->AVTransportID ));
    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", hnsm_status));
    HNSM_LOG_FN_EXIT() ;
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_IsPlayAllowedOnClient
*  Description   :    .
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BOOLEAN HNSMS_IsPlayAllowedOnClient(ULONG client_udn_id)
{
    HNSMS_ClientDeviceUdnInfo* client_device_info = NULL;
    BOOLEAN play_allowed = FALSE;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsPlayAllowedOnClient"));

    if(NULL != (client_device_info = HNSMS_GetclientDeviceByUdnId(client_udn_id)))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "num of active essions[%d]", client_device_info->num_of_active_sessions));

        if(client_device_info->num_of_active_sessions > HNSMS_MAX_NUM_SESSIONS_PER_CLIENT - 1)
        {
            /*Donot allow since at a time only one streaming out can be allowed on a single  client*/
            /*In case there isa second streaming request from the same client; client_device_info->num_of_active_sessions  = 2
            This value will decrement only when we complete the earlier connection; So allow streaming only if client_device_info->num_of_active_sessions = 1 or 0*/
            /*0 means the first request from client; 1 means there was a second request from client when already streaming was in progress and this streaming
            has been closed now*/
            play_allowed = FALSE;
        }
        else
        {
            play_allowed = TRUE;
        }
    }
    else
    {
        play_allowed = TRUE;
    }

    return play_allowed;
}


/****************************************************************************
*
*  Function Name :  HNSMS_Process_AVT_PlayInSameCM
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_Process_AVT_PlayInSameCM(
                            HNSMS_Session *session,
                            _HNSM_OUT_ LONG *error_code,
                            _HNSM_OUT_ BYTE **error_text)

{
    HNSMS_Session *new_session;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION(("HNSMS_Process_AVT_PlayInSameCM"));

    /* Within same CM Connection channel change is happening so do the following.
     * 1) Create new session copy the needed information from this session.
     * 2) Call Unified Player Play for the new session.
     * 3) Call Unified Player Stop for the this streaming session.
     */

    do
    {

        if (NULL == (new_session = HNSMS_AllocateNewSession()))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_HandlePlayInSameCM New Session Allocation Failed AVT Instance ID[%d]",
                            session->AVTransportID));
           break;
        }

        /* Intialise the session with the old session Connection ID */
        if(HNSM_INT_STATUS_NOT_OK == HNSMS_SessionInitialize(new_session, session->ConnectionID))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SessionInitialize failed Connection_ID %d",
                           session->ConnectionID));
            break;
        }

        /*This sesison is for live streaming to IPC*/
        HNSMS_SetSessionInfo(new_session, E_HNSMS_SESSION_INFO_VERTICAL_DEV);

        /* Copy the current session information into new session */
        new_session->client_id = session->client_id;
        new_session->http_request_identifier = session->http_request_identifier;
        new_session->drm_session_id = session->drm_session_id;
        new_session->udn_id = session->udn_id;
        new_session->stream_type = session->stream_type;
        new_session->transition_type = session->transition_type;
        new_session->playSpeed = session->playSpeed;
        new_session->playPosition = session->playPosition;
        new_session->rb_handle=session->rb_handle;

        memcpy(new_session->src_url, session->src_url, HNSM_URL_MAX_LENGTH);

        hnsm_status = HNSMS_Process_AVT_Play(new_session, error_code, error_text);

        /* Intialise the session with the old session Connection ID */
        if(HNSM_INT_STATUS_NOT_OK == hnsm_status)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_Process_AVT_Play failed Connection_ID %d",
                           session->ConnectionID));
            break;
        }

        /* Assign the Connection ID as Illegal so that any further upnp request should not use this session */
        session->ConnectionID = HNSM_CONNECTION_ID_ILLEGAL;
        session->AVTransportID = HNSM_AVT_ID_ILLEGAL;

        /* Assign the client id 0 so that client and remote devices will be freed when this session is freed */
        session->client_id = 0;

        /* Not Expecting failure in stop so nothing handled */
        (void)HNSMS_StopSession(session);

        hnsm_status = HNSM_INT_STATUS_OK;
    }
    while (0);

    if(hnsm_status != HNSM_INT_STATUS_OK)
    {
        if(new_session)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Freeing the new session"));
            HNSMS_SessionFree(new_session);
        }
    }
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_Process_AVT_Play
*  Description   :    .
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_Process_AVT_Play(
                                    HNSMS_Session *session,
                                    _HNSM_OUT_ LONG *error_code,
                                    _HNSM_OUT_ BYTE **error_text)
{
    LOCATOR locator ;
    STATUS status = ERROR;
    CONTEXT streaming_context;
    ULONG client_id;
    SVM_CLIENT_PARAMS client_params;
    SAC4_JOIN_SESSION_BY_ID_INFO session_id_info;
    SAC_SESSION_HANDLE p_session_handle;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    memset(&locator,0,sizeof(locator));

    HNSM_DECLARE_FUNCTION(("HNSMS_Process_AVT_Play"));
    HNSM_LOG_FN_ENTRY() ;

    do
    {
        if (HNSM_INT_STATUS_OK != CreateSrvRefFromURL(session, &locator))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);

            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Creating service ref from URL has failed !!!! AVT Instance ID[%d]", session->AVTransportID));
            break;
        }

        session_id_info.session_id = session->drm_session_id;
        if(CA_VGDRM_STATUS_OK !=  CA_DRM_JoinRunningSessionById(&session_id_info, &p_session_handle))

        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "joining running session failed, AVT Instance Id[%d] sac4 session id[0x%x]!!!!",
                            session->AVTransportID,
                            session_id_info.session_id));
            break;
        }

        (void)CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, p_session_handle);

        client_id = session->client_id;

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER;
        client_params.params.http_request_identifier = session->http_request_identifier;

        status = SVM_ClientSetInfo(client_id, &client_params);
        if (status != OK)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientSetInfo Failed for Http Identifier AVT Instance ID[%d] client_id[%d] http_request_identifier [%d]",
                            session->AVTransportID,
                            client_id,
                            session->http_request_identifier));
            break;
        }

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_DRM_SESSION_ID;
        client_params.params.drm_session_id = session->drm_session_id;

        status = SVM_ClientSetInfo(client_id, &client_params);
        if (status != OK)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientSetInfo Failed for IP Client sac4 session id AVT Instance ID[%d] client_id[%d] sac4 session id[0x%x]",
                            session->AVTransportID,
                            client_id,
                            session->drm_session_id));
            break;
        }

        if (OK != (status = APICreateContext(FEATURE_ID_MEDIA_GATEWAY, 0, &(session->context_id))))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Conetxt creation failed ConnectionID %d status %d",
                            session->ConnectionID,
                            status));
            break;
        }

        streaming_context.player_context.param.streaming.client_id = client_id;
        if (OK != (status = APIUpdateContext(session->context_id, &streaming_context, CONTEXT_TYPE_PLAYER)))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "APIUpdateContext failed ConnectionID %d status %d",
                            session->ConnectionID,
                            status));
            break;
        }

        if (HNSM_INT_STATUS_OK != ActionInitiatePlay(session, &locator))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Play with unified player failed.. AVT Instance Id[%d]!!!!",session->AVTransportID));
            break;
        }

        /* Set the hnsms state */
        HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STARTING);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "PLAY SUCCESFUL AVTransportID [%d]", session->AVTransportID ));

        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);
    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}


/****************************************************************************
*
*  Function Name :  HNSMS_AVT_Pause()
*  Description   :  Pause the playback/Initiate RB
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
 HNSM_INT_STATUS HNSMS_AVT_Pause(_HNSM_IN_ const HNSM_XML_Action *action_request,
                     _HNSM_OUT_ LONG *error_code,
                     _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session = NULL;
    STATUS plyr_status = PLAYER_STATUS_ERROR;
    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_Pause"));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 7", "Received AVTPause request from IPC AVT IntsanceID %u", action_request->InstanceID));
    HNSM_LOG_FN_ENTRY() ;
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));
    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id [%d]", action_request->InstanceID));
            break;
        }
        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }
        if (!IS_PLAY_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }
        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTED  || session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT transition_type [%d] and stream_type [%d]", session->transition_type,
                         session->stream_type));

            switch(session->transition_type)
            {
                case E_HNSMS_TRANSITION_TYPE_NONE:
                 plyr_status = PLAYER_SetSpeed(session->player_session_handle, 0 );
                 if (PLAYER_STATUS_OK != plyr_status)
                 {
                      HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
                      HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player set speed failed avt Instance ID [%d] plyr_status %d",
                         action_request->InstanceID,
                         plyr_status));
                 }
                 else
                 {
                     hnsm_status = HNSM_INT_STATUS_OK;
                 }
                 break;

                case E_HNSMS_TRANSITION_TYPE_NONE_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_NONE_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
                    break;
                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_RBPLAYBACK:
                    hnsm_status = HNSMS_Process_AVT_PlayInSameCM(session, error_code, error_text);
                    break;
                default:
                    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Invalid Transition type avt Instance ID [%d] plyr_status %d",
                         action_request->InstanceID,
                         plyr_status));
            }
            /* Within same CM Connection channel change is happening */
        }
    }while(0);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", hnsm_status));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

HNSM_INT_STATUS HNSMS_AVT_GetPlaybackInfo(_HNSM_IN_ const HNSM_XML_Action *action_request,
                                _HNSM_OUT_  HNSM_XML_Results *action_response,
                                _HNSM_OUT_ LONG *error_code,
                                _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session = NULL;
    STATUS plyr_status = PLAYER_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_GetPlaybackInfo"));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));
    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id [%d]", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        if (!IS_GET_POSITION_ALLOWED(session->hnsms_xml_transport_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d] session->hnsms_xml_transport_state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state,
                            session->hnsms_xml_transport_state));
            break;
        }

        plyr_status = PLAYER_GetPosition(session->player_session_handle, PLAYER_OFFSET_BEGINNING, &action_response->params.avt_play_res.position );
        if (PLAYER_STATUS_OK != plyr_status)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player get position failed for avt Instance ID [%d] plyr_status %d",
                action_request->InstanceID,
                plyr_status));
            break;
        }

        plyr_status = PLAYER_GetDuration(session->player_session_handle, &action_response->params.avt_play_res.duration );
        if (PLAYER_STATUS_OK != plyr_status)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player get duration failed for avt Instance ID [%d] plyr_status %d",
                action_request->InstanceID,
                plyr_status));
            break;
        }
        else
        {
            hnsm_status = HNSM_INT_STATUS_OK;
        }

    }while(0);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d] position: %ld duration: %ld", hnsm_status, action_response->params.avt_play_res.position, action_response->params.avt_play_res.duration));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_AVT_Play
*  Description   :    start play after validation.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
 HNSM_INT_STATUS HNSMS_AVT_Play(_HNSM_IN_ const HNSM_XML_Action *action_request,
                     _HNSM_OUT_ LONG *error_code,
                     _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session = NULL;
    STATUS plyr_status = PLAYER_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_Play"));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 7", "Received AVTPlay request from IPC AVT IntsanceID %u", action_request->InstanceID));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id [%d]", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        if (!IS_PLAY_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_INITAILISED)
        {
            /* Set the alarm with Keep Alive Timeout value */
            HNSMS_UtilTimeOut_setAlarm(session, HNSM_KEEP_ALIVE_TIMEOUT);

            if(FALSE == HNSMS_IsPlayAllowedOnClient(session->udn_id))
            {
                /* Set the hnsms state */
                HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STARTING_PENDING);

                /*TODO: check what error code to be set; as of now set internal error*/
                /*As of now donot put any error coede since return path is decided based on error codes*/
                //HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Already one streaming is in progress for this client avt id [%d] udn_id [%d]",
                                action_request->InstanceID,
                                session->udn_id));

                /*Still put the hnsm status as OK since we want to send success response to client*/
                hnsm_status = HNSM_INT_STATUS_OK;
                break;
            }

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT transition_type [%d] and stream_type [%d]", session->transition_type,
                            session->stream_type));
            hnsm_status = HNSMS_Process_AVT_Play(session, error_code, error_text);
            session->transition_type = E_HNSMS_TRANSITION_TYPE_NONE;
        }
        else
        {
            session->playSpeed = action_request->params.play.Speed;
            session->playPosition= action_request->params.play.Position;

            if(action_request->params.play.Speed == PLUGIN_CATCHUP_TO_LIVE_SPEED)
            {
                if(session->stream_type == E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
                {
                    session->transition_type = E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE;
                    session->stream_type = E_HNSMS_STREAM_TYPE_LIVE;
                }
            }

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT transition_type [%d] and stream_type [%d] playSpeed [%d]", session->transition_type,
                            session->stream_type,session->playSpeed));

            switch(session->transition_type)
            {
                case E_HNSMS_TRANSITION_TYPE_NONE:
                    plyr_status = PLAYER_SetSpeed(session->player_session_handle,action_request->params.play.Speed);
                    if (PLAYER_STATUS_OK != plyr_status)
                    {
                         HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
                         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player set speed failed avt Instance ID [%d] plyr_status %d",
                        action_request->InstanceID,
                        plyr_status));
                    }
                    else
                    {
                        hnsm_status = HNSM_INT_STATUS_OK;
                    }
                    break;

                case E_HNSMS_TRANSITION_TYPE_NONE_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_NONE_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_RBPLAYBACK:
                    hnsm_status = HNSMS_Process_AVT_PlayInSameCM(session, error_code, error_text);
                    break;

                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_LIVE:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
                case E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
                case E_HNSMS_TRANSITION_TYPE_LIVE_TO_PLAYBACK:
                    plyr_status = PLAYER_Execute(session->player_session_handle, PLAYER_COMMAND_STOP_RB, NULL);
                    if (PLAYER_STATUS_OK != plyr_status)
                    {
                         HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
                         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "PLAYER_COMMAND_STOP_RB failed avt Instance ID [%d] plyr_status %d",
                        action_request->InstanceID,
                        plyr_status));
                    }
                    else
                    {
                        session->rb_handle=XPVR_RB_HANDLE_ILLEGAL;
                        hnsm_status = HNSMS_Process_AVT_PlayInSameCM(session, error_code, error_text);
                    }
                    break;

                default:
                    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Invalid Transition type avt Instance ID [%d] plyr_status %d",
                        action_request->InstanceID,
                        plyr_status));
           }
           /* Within same CM Connection channel change is happening */
        }
    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", hnsm_status));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

HNSM_INT_STATUS HNSMS_AVT_SetPosition(_HNSM_IN_ const HNSM_XML_Action *action_request,
                     _HNSM_OUT_ LONG *error_code,
                     _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session = NULL;
    STATUS plyr_status = PLAYER_STATUS_ERROR;
    HNSM_DECLARE_FUNCTION(("HNSMS_AVT_SetPosition"));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 9", "Received AVTSetPosition request from IPC AVT IntsanceID %u", action_request->InstanceID));
    HNSM_LOG_FN_ENTRY() ;
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));
    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id [%d]", action_request->InstanceID));
            break;
        }
        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }
        if (!IS_PLAY_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid AVT Instance ID[%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT stream_type [%d] and offset [%d] position", session->stream_type,
                     action_request->params.play.Origin,
                     action_request->params.play.Position));

        if(session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTING
            || session->hnsms_session_state == E_HNSMS_SESSION_STATE_STARTED)
        {

            plyr_status = PLAYER_SetPosition(session->player_session_handle,
                                                (PLAYER_OFFSET)action_request->params.play.Origin,
                                                action_request->params.play.Position);

             if (PLAYER_STATUS_OK != plyr_status)
             {
                  HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
                  HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player set position failed avt Instance ID [%d] plyr_status %d",
                     action_request->InstanceID,
                     plyr_status));
             }
             else
             {
                 hnsm_status = HNSM_INT_STATUS_OK;
             }
             break;

        }
    }while(0);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", hnsm_status));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_AVT_Stop
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_AVT_Stop(_HNSM_IN_ const HNSM_XML_Action *action_request,
                    _HNSM_OUT_ LONG *error_code,
                    _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    STATUS plyr_status = PLAYER_STATUS_ERROR;
    HNSMS_Session *session;

    HNSM_DECLARE_FUNCTION("HNSMS_AVT_Stop");
    HNSM_LOG_FN_ENTRY() ;

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 1", "Received AVTStop request from IPC AVT InstanceID %u", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt Instance ID %d", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened avt Instance ID %d", action_request->InstanceID));
            break;
        }

        if (!IS_STOP_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state invalid avt Instance ID [%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        plyr_status = PLAYER_StopSession(session->player_session_handle, PLAYER_STOP_MODE_DEFAULT, (LONG)PLAYER_ERROR_REASON_OK);
        if (PLAYER_STATUS_OK != plyr_status)
        {
           HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
           HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player stop failed avt Instance ID [%d] plyr_status %d",
                           action_request->InstanceID,
                           plyr_status));
           break;
        }

        /* set time out timer */
        HNSMS_UtilTimeOut_setAlarm(session, HNSMS_SESSION_STOP_TIMEOUT);

        /* Set the hnsms state */
        HNSMS_UpdateSessionState(session, E_HNSMS_SESSION_STATE_STOPING);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "STOP CALL SUCCESFUL AVTransportID [%d] player handle [%d]",
                       session->AVTransportID,
                       session->player_session_handle));
        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}
/****************************************************************************
*
*  Function Name:  HNSMS_AVT_KeepAlive
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_AVT_KeepAlive(_HNSM_IN_ const HNSM_XML_Action *action_request,
                    _HNSM_OUT_ LONG *error_code,
                    _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session;

    HNSM_DECLARE_FUNCTION("HNSMS_AVT_KeepAlive");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id %d", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Set Alarm HNSM_KEEP_ALIVE_TIMEOUT InstanceID [%d] timeout [%d]",
                            action_request->InstanceID,
                            HNSM_KEEP_ALIVE_TIMEOUT));

        HNSMS_UtilTimeOut_setAlarm(session, HNSM_KEEP_ALIVE_TIMEOUT);
        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

HNSM_INT_STATUS HNSMS_AVT_StartRB(_HNSM_IN_ const HNSM_XML_Action *action_request,
                    _HNSM_OUT_ LONG *error_code,
                    _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session *session;
    STATUS plyr_status = PLAYER_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION("HNSMS_AVT_StartRB");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT Instance ID[%d]", action_request->InstanceID));

    do
    {
        session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);
        if (session == NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist avt id %d", action_request->InstanceID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened %d", action_request->InstanceID));
            break;
        }

        if (!IS_RB_START_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state invalid avt Instance ID [%d] Current state [%d]",
                            action_request->InstanceID,
                            session->hnsms_session_state));
            break;
        }

        plyr_status = PLAYER_Execute (session->player_session_handle,PLAYER_COMMAND_START_RB,(void *)&session->rb_handle);

        if (PLAYER_STATUS_OK != plyr_status)
        {
           HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
           HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Player start RB failed avt Instance ID [%d] plyr_status %d",
                           action_request->InstanceID,
                           plyr_status));
           break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Set Alarm HNSM_KEEP_ALIVE_TIMEOUT InstanceID [%d] timeout [%d]",
                            action_request->InstanceID,
                            HNSM_KEEP_ALIVE_TIMEOUT));

        HNSMS_UtilTimeOut_setAlarm(session, HNSM_KEEP_ALIVE_TIMEOUT);

        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  ActionInitiatePlay
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS ActionInitiatePlay(_HNSM_IN_ HNSMS_Session *session, _HNSM_IN_ LOCATOR *locator)
{
    STATUS plyr_status = PLAYER_STATUS_ERROR;
    HNSM_INT_STATUS  status = HNSM_INT_STATUS_NOT_OK;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    PLAYER_SESSION_START_PARAM start_params;

    HNSM_DECLARE_FUNCTION(("ActionInitiatePlay"));

    memset(&start_params, 0x00, sizeof(PLAYER_SESSION_START_PARAM));

    do
    {
        if(locator -> loc_type  == LOCATOR_TYPE_DVB_SERVICE)
        {
            if (OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
             CU_CONTENT_TYPE_SERVICE, (void *)&(locator->loc.srv_ref), content_identifier,
               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
            {
              HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CU_CreateContentIdentifier failed !!!!"));
              break;
            }
        } else if (locator -> loc_type  == LOCATOR_TYPE_XTV_EVENT)
        {
             if (OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                 CU_CONTENT_TYPE_PVR, (void *)&(locator->loc.xtv_prog_id), content_identifier,
                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
              {
                  HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CU_CreateContentIdentifier failed !!!!"));
                  break;
              }

        }

        if (session->transition_type == E_HNSMS_TRANSITION_TYPE_LIVE_TO_RBPLAYBACK)
        {
            start_params.play_type = PLAYER_TYPE_IPC_RB_STREAMING;
        }
        else
        {
            start_params.play_type = PLAYER_TYPE_STREAMING;
            start_params.start_param.livehttp.position= session->playPosition;
        }

        /* LIVE_TO_IPC_FROM_RB_POC:
         * destnDevType as PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITH_TRANSCODING
         * was added as a part of POC done to do live streaming to IPC from RB since,
         * in POC, we were routing the request to rb_streaming plugin.
         * Currently this is put #if 0. In future, this can be reused and
         * reworked with new destnDevType.
         *
         * Search for LIVE_TO_IPC_FROM_RB_POC to get full changes
         */
#if 0
        start_params.destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITH_TRANSCODING;
#else
        start_params.destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_VERTICAL_WITHOUT_TRANSCODING;
#endif
        start_params.context_id = session->context_id;
        start_params.start_param.livehttp.hnsmsSessionHdl = session->SessionHandle;
        start_params.start_param.livehttp.speed = session->playSpeed;
        start_params.start_param.livehttp.rbHandle = session->rb_handle;

        memcpy((UBYTE *)start_params.content_id,content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        plyr_status = PLAYER_StartSession(start_params, &session->player_session_handle);

        if ((plyr_status == PLAYER_STATUS_OK) || (plyr_status == PLAYER_STATUS_ASYNCHRONOUS))
        {
            session->transition_type = E_HNSMS_TRANSITION_TYPE_NONE;
            status = HNSM_INT_STATUS_OK;
        }
        else
        {
            session->player_session_handle = PLAYER_INVALID_SESSION_HANDLE;
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                      "AVTransportID [%d] context_id [%d] content_id [%s] plyr_status [%d]"
                      "status %d player_session_handle = %d speed %d rbHandle %ld",
                      session->AVTransportID,
                      session->context_id,
                      start_params.content_id,
                      plyr_status,
                      status,
                      session->player_session_handle,
                      session->playSpeed,
                      session->rb_handle));

    }while(0);

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  CreateSrvRefFromURL
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS CreateSrvRefFromURL(_HNSM_IN_ HNSMS_Session *session, _HNSM_OUT_ LOCATOR *locator)
{
    UBYTE* skipped_buffer = NULL;
    UBYTE event_ref_params_read = 0;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("CreateSrvRefFromURL"));

    if (session->src_url != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "URL from client [%s]", session->src_url));

        skipped_buffer = (UBYTE *)strstr((char *)session->src_url, HNSM_STREAM);
        if(skipped_buffer != NULL)
        {
            locator -> loc_type = LOCATOR_TYPE_DVB_SERVICE;
            event_ref_params_read = sscanf(
                            (char *)skipped_buffer,
                            HNSM_STREAM"%hu.%hu.%hu?cnid=%hu",
                            &locator->loc.srv_ref.original_network_id,
                            &locator->loc.srv_ref.transport_stream_id,
                            &locator->loc.srv_ref.service_id,
                            &locator->loc.srv_ref.original_network_id);

            if(event_ref_params_read == HNSM_SERVICE_REF_PARAM)
            {
                status = HNSM_INT_STATUS_OK;
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "serv_ref->service_id [%d] serv_ref->transport_stream_id [%d] "
                    "serv_ref->original_network_id [%d]",
                    locator->loc.srv_ref.service_id,
                    locator->loc.srv_ref.transport_stream_id,
                    locator->loc.srv_ref.original_network_id));
            }
         }
        else
        {
            skipped_buffer = (UBYTE *)strstr((char *)session->src_url, HNSM_PVRSTREAM);
            if(skipped_buffer != NULL)
            {
                locator -> loc_type = LOCATOR_TYPE_XTV_EVENT;
                event_ref_params_read = sscanf(
                            (char *)skipped_buffer,
                            HNSM_PVRSTREAM"%x",
                            &locator->loc.xtv_prog_id);

                if(event_ref_params_read == HNSM_XTVPLAY_REF_PARAM)
                {
                    status = HNSM_INT_STATUS_OK;
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "locator->loc.xtv_prog_id[%d] ",

                    locator->loc.xtv_prog_id));
                 }
            }
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", status));
    return status;
}

HNSM_INT_STATUS ParseUrlForStreamType(UBYTE *src_url,E_HNSMS_STREAM_TYPE *stream_type)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    UBYTE* skipped_buffer = NULL;

    HNSM_DECLARE_FUNCTION(("ParseUrlForStreamType"));

    if (src_url != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "URL from client [%s]", src_url));

        skipped_buffer = (UBYTE *)strstr((char *)src_url, HNSM_STREAM);
        if(skipped_buffer != NULL)
        {
            *stream_type = E_HNSMS_STREAM_TYPE_LIVE;
        }
        else
        {
            skipped_buffer = (UBYTE *)strstr((char *)src_url, HNSM_PVRSTREAM);
            if(skipped_buffer != NULL)
            {
                *stream_type = E_HNSMS_STREAM_TYPE_PLAYBACK;
            }
        }
    }
    else
    {
        status = HNSM_INT_STATUS_NOT_OK;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

bool IsSameServiceRequest(UBYTE *current_src_url,UBYTE *next_src_url)
{
    UBYTE* current_skipped_buffer = NULL,*next_skipped_buffer = NULL;
    USHORT current_service_id,next_service_id;
    USHORT current_transport_stream_id,next_transport_stream_id;
    USHORT current_original_network_id,next_original_network_id;

    HNSM_DECLARE_FUNCTION(("IsSameServiceRequest"));

    if ((current_src_url != NULL) && (next_src_url != NULL) )
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "URL from client [%s] and next is [%s]\n", current_src_url,next_src_url));
        current_skipped_buffer = (UBYTE *)strstr((char *)current_src_url, HNSM_STREAM);
        next_skipped_buffer = (UBYTE *)strstr((char *)next_src_url, HNSM_STREAM);

        if ((current_skipped_buffer == NULL) || (next_skipped_buffer == NULL))
        {
            /*One may be live and other may be playback url*/
             return false;
        }

        if ((current_skipped_buffer != NULL) && (next_skipped_buffer == NULL))
        {
            sscanf((char *)current_skipped_buffer,HNSM_STREAM"%hu.%hu.%hu?cnid=%hu",&current_original_network_id,&current_transport_stream_id,
            &current_service_id,&current_original_network_id);

            sscanf((char *)next_skipped_buffer,HNSM_STREAM"%hu.%hu.%hu?cnid=%hu",&next_original_network_id,&next_transport_stream_id,
            &next_service_id,&next_original_network_id);

            if ((current_original_network_id == next_original_network_id) && (current_service_id == next_service_id) &&(current_original_network_id == next_original_network_id))
            {
                return true;
            }
            else
            {
                return false;
            }
        }
    }

    HNSM_LOG_FN_EXIT();
    return false;
}

void GetSessionTransitionType(E_HNSMS_STREAM_TYPE next_stream_type,E_HNSMS_STREAM_TYPE *current_stream_type,E_HNSMS_TRANSITION_TYPE *transition,bool same_service)
{

    HNSM_DECLARE_FUNCTION(("GetSessionTransitionType"));

    if ((next_stream_type == E_HNSMS_STREAM_TYPE_PLAYBACK) && (*transition == E_HNSMS_TRANSITION_TYPE_TRANSITIONING))
    {
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_PLAYBACK)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK;
        }
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_LIVE)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_LIVE_TO_PLAYBACK;
        }
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK;
        }
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_NONE)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_NONE_TO_PLAYBACK;
        }

        *current_stream_type = E_HNSMS_STREAM_TYPE_PLAYBACK;

    }

    if ((next_stream_type == E_HNSMS_STREAM_TYPE_LIVE) && (*transition == E_HNSMS_TRANSITION_TYPE_TRANSITIONING))
    {
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_PLAYBACK)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_LIVE;
        }
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_LIVE)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_LIVE_TO_LIVE;
        }
        if ((*current_stream_type == E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK) && (same_service))
        {
            *transition = E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE;
        }
        if ((*current_stream_type == E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK) && (!same_service))
        {
            *transition = E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE;
        }
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_NONE)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_NONE_TO_LIVE;
        }

        *current_stream_type = E_HNSMS_STREAM_TYPE_LIVE;
    }

    /* case for review buffer initiation as AVTsetnextavt shall not be called but
     * we need to ascertain that avtsetplay is called for RB playback */

    if ((next_stream_type == E_HNSMS_STREAM_TYPE_LIVE) && (*transition == E_HNSMS_TRANSITION_TYPE_NONE))
    {
        if (*current_stream_type == E_HNSMS_STREAM_TYPE_LIVE)
        {
            *transition = E_HNSMS_TRANSITION_TYPE_LIVE_TO_RBPLAYBACK;
            *current_stream_type = E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
        }
        if ((*current_stream_type == E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK) && (same_service))
        {
            *transition = E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE;
        }
    }

    HNSM_LOG_FN_EXIT();
}
