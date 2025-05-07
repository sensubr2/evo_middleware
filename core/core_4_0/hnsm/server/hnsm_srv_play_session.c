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
#include "xtv1_037.h"
#include "uplayer.h"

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
#include "hnsm_srv_play_session.h"
#include "hnsm_log.h"
#include "hnsm_srv_xcatalog.h"
#include "xt_t048.h"

static ULONG hnsms_freed_session_handle[HNSMS_MAX_SESSIONS] = {HNSMS_SESSION_HANDLE_ILLEGAL};
static UBYTE last_indx = 0;

static HNSM_STATUS HNSM_GetFollowMePositionForLiveStreaming(UBYTE *channel_id, LONG *start_play_position);
static HNSM_STATUS HNSM_GetXLocatorFromServiceRef(SERVICE_REF* service_ref, XLOCATOR* source_locator);
static HNSM_STATUS HNSM_GetServiceRefFromChannelID(SERVICE_REF *serv_ref, UBYTE *channel_id);

void HNSMS_AddHandleToFreedSessionList(ULONG session_handle)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_AddHandleToFreedSessionList"));

    HNSM_LOG_FN_ENTRY();

    last_indx++;

    if(last_indx == HNSMS_MAX_SESSIONS)
    {
        last_indx = 0;
    }


    HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Add handle session[%d] at indx[%d]",
                    session_handle, last_indx));

    hnsms_freed_session_handle[last_indx] = session_handle;

}

void HNSMS_RemoveHandleFromFreedSessionList(ULONG session_handle)
{
    ULONG indx = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_RemoveHandleFromFreedSessionList"));

    HNSM_LOG_FN_ENTRY();

    for(; indx < HNSMS_MAX_SESSIONS; indx++)
    {
        if(hnsms_freed_session_handle[indx] == session_handle)
        {
            hnsms_freed_session_handle[indx] = HNSMS_SESSION_HANDLE_ILLEGAL;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Free session handle[%d] from indx[%d]",
                            session_handle, indx));
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_GetFreedSessionList
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
BOOLEAN HNSMS_DoesHandleExistsInFreedSessionList(_HNSM_IN_ HNSMS_SESSION_HANDLE SessionHandle)
{
    ULONG indx = 0;
    BOOLEAN is_exists = FALSE;

    HNSM_DECLARE_FUNCTION(("HNSMS_DoesHandleExistsInFreedSessionList"));

    for(; indx < HNSMS_MAX_SESSIONS; indx++)
    {
        if(hnsms_freed_session_handle[indx] == SessionHandle)
        {
            is_exists = TRUE;
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Checksession handle[%d] in freed sesison list, exisys[%d]",
                    SessionHandle, is_exists));
    return is_exists;
}

void HNSMS_KeepAlivePlaySessionHandler(HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD *payload)
{
    HNSMS_Session *hnsm_session = NULL;
    HNSM_STATUS  status = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_KeepAlivePlaySessionHandler"));

    HNSM_LOG_FN_ENTRY();

    if((payload != NULL) && (payload->keepalive_resp != NULL))
    {
        hnsm_session = HNSMS_SessionGetByHNSMSSessionHandle(payload->hnsm_ssn_handle);

        if(hnsm_session != NULL)
        {

            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Keepalive session[%d], client IP[%s]",
                            payload->hnsm_ssn_handle,
                            payload->client_ip));

            /*perform Ip check*/
            if(strncmp(payload->client_ip, hnsm_session->horizontal_dev_ip_addr, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH))
            {
                /*kepalive has come from some other client whcih is not recignised; retyrn error*/
            }
            else
            {
                /*below means that playsession is created but DLNA MT session is not yet created
                ignore keepalive and donot cancel streaming start timer; still give OK response*/
                if(hnsm_session->SessionInfo & E_HNSMS_SESSION_INFO_STREAMING_START_TIMER_RUNNING)
                {
                    status = HNSM_STATUS_SUCCESS;
                }
                else
                {
                    if(hnsm_session->SessionInfo & E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING)
                    {
                        HNSMS_CLEAR_TIMER_INFO(hnsm_session->SessionInfo);

                        /*cancel the previous keepalive alaram since client has sent heartbeat*/
                        HNSMS_UtilTimeOut_setAlarm(hnsm_session, HNSMS_SESSION_KEEPALIVE_SECS);

                        hnsm_session->SessionInfo |= E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING;

                        status = HNSM_STATUS_SUCCESS;
                    }
                    else
                    {
                        /*This condition will come when HNSM is already getting destroyed due to some error
                        or otherwise; it may also come when keepalive has timed out and then keepalive
                        request is received; keeping it simple; since sesion still exists; return success*/
                        status = HNSM_STATUS_SUCCESS;
                    }
                }
                    }
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "NOt able to locate the hnsm session by play sesion handle[%d] Check in teradown list",
                payload->hnsm_ssn_handle));

            /*Check in the list of session freed but not really torn*/
            /*Check with RB: IP check cannot be performed here*/
            if(TRUE == HNSMS_DoesHandleExistsInFreedSessionList(payload->hnsm_ssn_handle))
            {
                /*return OK if device has still not closed the playsession*/
                status = HNSM_STATUS_SUCCESS;
            }
            else
            {
                status = HNSM_STATUS_SESSION_NOT_FOUND;
            }
        }
    }
    payload->keepalive_resp->hnsm_status = status;
}


HNSM_STATUS HNSMS_KeepAlivePlaySession(HNSMS_SESSION_HANDLE play_ssn_handle, UBYTE* client_ip)
{
    HNSM_STATUS ret_status = HNSM_STATUS_ERROR;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD keepalive_playsession_pl;
    HNSMS_SESSION_KEEPALIVE_PLAYSESSION_RESPONSE keepalive_playsession_resp;
    UBYTE size_to_copy = 0;
    HNSM_PL_SYNC_RETURN ret_pl;

    HNSM_DECLARE_FUNCTION("HNSMS_KeepAlivePlaySession");
    HNSM_LOG_FN_ENTRY();

    if((play_ssn_handle != HNSMS_SESSION_HANDLE_ILLEGAL) && (client_ip != NULL))
    {
        keepalive_playsession_pl.keepalive_resp = &keepalive_playsession_resp;

        keepalive_playsession_pl.hnsm_ssn_handle = play_ssn_handle;

        size_to_copy = strlen(client_ip);

        if(size_to_copy >= HNSM_REMOTE_DEVICE_IP_MAX_LENGTH)
        {
            size_to_copy = HNSM_REMOTE_DEVICE_IP_MAX_LENGTH -1;
        }

        strncpy(keepalive_playsession_pl.client_ip, client_ip, size_to_copy);

        keepalive_playsession_pl.client_ip[size_to_copy] = '\0';

        status = HNSM_SendMessageSync(
                    EV_HNSMS_SRV_MSG_TYPE_KEEPALIVE_PLAYSESSION,
                    &keepalive_playsession_pl,
                    sizeof(HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD),
                    &ret_pl,
                    sizeof(ret_pl));

        if(HNSM_INT_STATUS_OK != status)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                    "KEEPALIVE invokation of playsession [%d]failed with status [%d]",
                    play_ssn_handle,
                    status));
        }
        else
        {
            ret_status = keepalive_playsession_resp.hnsm_status;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "KEEPALIVE of play session status [%d]",
                    keepalive_playsession_resp.hnsm_status));
        }
    }
    else
    {
        ret_status = HNSM_STATUS_PARAMETER_ERROR;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}


void HNSMS_CreatePlaySessionHandler(HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD *payload)
{
    HNSMS_Session *hnsm_session = NULL;
    HNSM_STATUS  status = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_CreatePlaySessionHandler"));
    HNSM_LOG_FN_ENTRY();

    if((payload != NULL) && (payload->param != NULL) && (payload->create_resp != NULL))
    {
        do
        {
            if (TRUE != HNSMS_IsFeatureEnabled(HNSMS_GetFeatureFromRequestType(payload->param->req_type)))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Feature is not enabled"));
                status = HNSM_STATUS_FEATURE_NOT_AUTHORIZED;
                break;
            }

            if(HNSM_STATUS_SUCCESS != (status = HNSMS_CheckIfSessionAllowed(
                                                                payload->param->req_type,
                                                                payload->client_ip)))
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Session Allocation not allowed"));
                break;
            }

            if((hnsm_session = HNSMS_AllocateNewSession()) != NULL)
            {
                if(HNSM_INT_STATUS_OK != HNSMS_SessionInitialize(hnsm_session, HNSM_CONNECTION_ID_ILLEGAL))
                {
                    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSM play session initialization failed session handle [%d]",
                        hnsm_session->SessionHandle));
                }
                else
                {
                    memcpy(&hnsm_session->param, payload->param,
                            sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));

                    /* update the IP in session */
                    memcpy((UBYTE *)hnsm_session->horizontal_dev_ip_addr, (UBYTE *)payload->client_ip,
                        HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);

                    hnsm_session->keep_alive_rate = HNSMS_SESSION_KEEPALIVE_FREQ_SECS;

                    /* set streaming start timer; DLNA MT streamign request should be received
                    within this time once playsesison is created*/
                    HNSMS_UtilTimeOut_setAlarm(hnsm_session, HNSMS_SESSION_STREAMING_START_SECS);

                    hnsm_session->SessionInfo |= (E_HNSMS_SESSION_INFO_PLAYSESSION_STARTED |
                                                            E_HNSMS_SESSION_INFO_STREAMING_START_TIMER_RUNNING);

                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSM play session created session handle [%d]",
                        hnsm_session->SessionHandle));

                    /*allocate output structure*/
                    payload->create_resp->play_session_resp->hnsm_ssn_handle = hnsm_session->SessionHandle;
                    payload->create_resp->play_session_resp->keep_alive_rate = hnsm_session->keep_alive_rate;
                    payload->create_resp->play_session_resp->start_play_position = 0;

                    memcpy(&payload->create_resp->play_session_resp->param, &hnsm_session->param, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));
                    memset(&payload->create_resp->play_session_resp->get_audio_response,0,sizeof(HNSM_PLAY_SESSION_GET_AUD_RESPONSE));
                    memset(&payload->create_resp->play_session_resp->get_subt_response,0,sizeof(HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE));

                    if(payload->param->req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
                    {
                        HNSM_GetFollowMePositionForLiveStreaming(payload->param->channel_id, &payload->create_resp->play_session_resp->start_play_position);
                    }
                    status = HNSM_STATUS_SUCCESS;
                }
            }
            else
            {
                /*allocate should never fail since all validation has been eproformed before
                callign it; let the default status be returned*/

                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Allocate Play Session Failed"));
            }
        }while(0);
    }

    payload->create_resp->hnsm_status = status;

}


HNSM_STATUS HNSMS_CreatePlaySession(SP_REF_DEVICES_CONTEXT *ctx,
                                            UBYTE* client_ip,
                                            HNSMS_PLAY_SESSION_RESPONSE* play_session_resp)
{
    HNSM_STATUS ret_status = HNSM_STATUS_ERROR;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD create_playsession_pl;
    HNSMS_SESSION_CREATE_PLAYSESSION_RESPONSE create_playsession_resp;
    UBYTE size_to_copy = 0;
    HNSM_PL_SYNC_RETURN ret_pl;

    HNSM_DECLARE_FUNCTION("HNSMS_CreatePlaySession");

    HNSM_LOG_FN_ENTRY();

    if((ctx != NULL) && (play_session_resp != NULL) && (client_ip != NULL))
    {
        /*fill input params*/
        create_playsession_pl.param = &ctx->query_params.play_session_post_param;

        /*copy client Ip address for validation*/
        size_to_copy = strlen(client_ip);

        if(size_to_copy >= HNSM_REMOTE_DEVICE_IP_MAX_LENGTH)
        {
            size_to_copy = HNSM_REMOTE_DEVICE_IP_MAX_LENGTH -1;
        }

        strncpy(create_playsession_pl.client_ip, client_ip, size_to_copy);

        create_playsession_pl.client_ip[size_to_copy] = '\0';

        /*allocat output*/
        create_playsession_resp.play_session_resp = play_session_resp;

        create_playsession_pl.create_resp = &create_playsession_resp;


        status = HNSM_SendMessageSync(
                    EV_HNSMS_SRV_MSG_TYPE_CREATE_PLAYSESSION,
                    &create_playsession_pl,
                    sizeof(HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD),
                    &ret_pl,
                    sizeof(ret_pl));

        if(HNSM_INT_STATUS_OK != status)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                    "Messge posting for creation of playsession failed with status [%d]",
                    status));
        }
        else
        {
            ret_status = create_playsession_resp.hnsm_status;

            if(create_playsession_resp.hnsm_status != HNSM_STATUS_SUCCESS)
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "creation of play session failed with error [%d]",
                    create_playsession_resp.hnsm_status ));
            }
            else
            {
                /*Creation of playsesison successful*/
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "creation of play session successful handle [%d]",
                    create_playsession_resp.play_session_resp->hnsm_ssn_handle));
            }
        }

    }
    else
    {
        ret_status = HNSM_STATUS_PARAMETER_ERROR;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}

void HNSMS_DeletePlaySessionHandler(HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD *payload)
{
    HNSMS_Session *hnsm_session = NULL;
    HNSM_STATUS  status = HNSM_STATUS_ERROR;
    HNSMS_Session *pending_session = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_DeletePlaySessionHandler"));
    HNSM_LOG_FN_ENTRY();

    if((payload != NULL) && (payload->delete_playsession_resp != NULL))
    {
        hnsm_session = HNSMS_SessionGetByHNSMSSessionHandle(payload->hnsm_ssn_handle);

        if(hnsm_session != NULL)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Delete session[%d], client IP[%s]",
                        payload->hnsm_ssn_handle,
                        payload->client_ip));

            /*perform Ip check*/
            if(strncmp(payload->client_ip, hnsm_session->horizontal_dev_ip_addr, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH))
            {
                /*tear down has come from some other client whcih is not recignised; retyrn error*/
            }
            else
            {
                /*ensure that delete playsession request is not coming again*/
                if(!(hnsm_session->SessionInfo & E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED))
                {
                     HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "delete hnsm session for play sesion handle[%d] current state[%d], curretn info0x[%x]",
                                payload->hnsm_ssn_handle,
                                hnsm_session->hnsms_session_state,
                                hnsm_session->SessionInfo));
                    /*mark that teardown has been called*/
                    hnsm_session->SessionInfo |= E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED;
                    hnsm_session->play_position_info = payload->play_position_info;
                    /*Do we really have to capture the return status; can return OK here;
                    check once with RB*/
                    (void)HNSMS_StopHorizontalSession(hnsm_session);

                    status = HNSM_STATUS_SUCCESS;
                }
            }
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "NOt able to locate the hnsm session by play sesion handle[%d]",
                payload->hnsm_ssn_handle));

            /*Check in the list of session freed but not really torn*/
            /*Check with RB: IP check cannot be performed here*/
            if(TRUE == HNSMS_DoesHandleExistsInFreedSessionList(payload->hnsm_ssn_handle))
            {
                /*return OK */
                status = HNSM_STATUS_SUCCESS;

                /*remove this handle from list of freed sessions*/
                HNSMS_RemoveHandleFromFreedSessionList(payload->hnsm_ssn_handle);
            }
            else
            {
                status = HNSM_STATUS_SESSION_NOT_FOUND;
            }
        }
    }
    payload->delete_playsession_resp->hnsm_status = status;
}



HNSM_STATUS HNSMS_DeletePlaySession(SP_REF_DEVICES_CONTEXT *ctx, UBYTE* client_ip)
{
    HNSM_STATUS ret_status = HNSM_STATUS_ERROR;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD delete_playsession_pl;
    HNSMS_SESSION_DELETE_PLAYSESSION_RESPONSE delete_playsession_resp;
    UBYTE size_to_copy = 0;
    HNSM_PL_SYNC_RETURN ret_pl;

    HNSM_DECLARE_FUNCTION("HNSMS_DeletePlaySession");
    HNSM_LOG_FN_ENTRY();

    /*TODO: make sure request has come from legitimate client*/
    if((ctx->play_session_handle != HNSMS_SESSION_HANDLE_ILLEGAL) && (client_ip != NULL))
    {
        delete_playsession_pl.delete_playsession_resp = &delete_playsession_resp;

        delete_playsession_pl.hnsm_ssn_handle = ctx->play_session_handle;

        size_to_copy = strlen(client_ip);
        if(size_to_copy >= HNSM_REMOTE_DEVICE_IP_MAX_LENGTH)
        {
            size_to_copy = HNSM_REMOTE_DEVICE_IP_MAX_LENGTH -1;
        }

        strncpy(delete_playsession_pl.client_ip, client_ip, size_to_copy);

        delete_playsession_pl.client_ip[size_to_copy] = '\0';
        delete_playsession_pl.play_position_info.play_position = ctx->query_params.specific_play_session_delete_param.play_position;
        delete_playsession_pl.play_position_info.is_valid_play_position= ctx->query_params.specific_play_session_delete_param.is_valid_play_position;

        status = HNSM_SendMessageSync(
                    EV_HNSMS_SRV_MSG_TYPE_DELETE_PLAYSESSION,
                    &delete_playsession_pl,
                    sizeof(HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD),
                    &ret_pl,
                    sizeof(ret_pl));

        if(HNSM_INT_STATUS_OK != status)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                    "Message post for DELETION of playsession failed with status [%d]",
                    status));
        }
        else
        {
            if(delete_playsession_resp.hnsm_status != HNSM_STATUS_SUCCESS)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "deletion of play session failed with error [%d]",
                    delete_playsession_resp.hnsm_status ));

                /*can propagate different error codes which may be required later*/
                ret_status = HNSM_STATUS_ERROR;
            }
            else
            {
                ret_status = HNSM_STATUS_SUCCESS;
            }
        }
    }
    else
    {
        ret_status = HNSM_STATUS_PARAMETER_ERROR;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));
    return ret_status;
}




HNSM_STATUS HNSMS_GetPlaySessionBySessionHandle(
                                            HNSMS_SESSION_HANDLE play_session_handle,
                                            UBYTE* client_ip,
                                            HNSMS_PLAY_SESSION_RESPONSE *  play_session_resp)
{
    HNSM_STATUS ret_status = HNSM_STATUS_ERROR;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD get_playsession_pl;
    HNSMS_SESSION_GET_PLAYSESSION_RESPONSE get_playsession_resp;
    UBYTE size_to_copy = 0;
    HNSM_PL_SYNC_RETURN ret_pl;

    HNSM_DECLARE_FUNCTION("HNSMS_GetPlaySessionBySessionHandle");
    HNSM_LOG_FN_ENTRY();

    /*TODO: make sure request has come from legitimate client*/
    if((play_session_handle != HNSMS_SESSION_HANDLE_ILLEGAL) && (client_ip != NULL) && (play_session_resp != NULL))
    {
        get_playsession_resp.play_session_resp = play_session_resp;

        get_playsession_pl.get_playsession_resp = &get_playsession_resp;

        get_playsession_pl.hnsm_ssn_handle = play_session_handle;

        size_to_copy = strlen(client_ip);

        if(size_to_copy >= HNSM_REMOTE_DEVICE_IP_MAX_LENGTH)
        {
            size_to_copy = HNSM_REMOTE_DEVICE_IP_MAX_LENGTH -1;
        }

        strncpy(get_playsession_pl.client_ip, client_ip, size_to_copy);

        get_playsession_pl.client_ip[size_to_copy] = '\0';

        status = HNSM_SendMessageSync(
                    EV_HNSMS_SRV_MSG_TYPE_GET_PLAYSESSION,
                    &get_playsession_pl,
                    sizeof(HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD),
                    &ret_pl,
                    sizeof(ret_pl));

        if(HNSM_INT_STATUS_OK != status)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                    "Getting playsession message post failed with status [%d]",
                    status));
        }
        else
        {
            if(get_playsession_resp.hnsm_status != HNSM_INT_STATUS_OK)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "getting play session failed with error [%d]",
                    get_playsession_resp.hnsm_status ));

                /*can propagate different error codes which may be required later*/
                ret_status = HNSM_STATUS_ERROR;
            }
            else
            {
                ret_status = HNSM_STATUS_SUCCESS;
            }
        }
    }
    else
    {
        ret_status = HNSM_STATUS_PARAMETER_ERROR;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}



void HNSMS_GetPlaySessionHandler(HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD *payload)
{
    HNSMS_Session *hnsm_session = NULL;
    HNSM_INT_STATUS  status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetPlaySessionHandler"));
    HNSM_LOG_FN_ENTRY();

    if((payload != NULL) && (payload->get_playsession_resp != NULL))
    {
        /*TODO: ignore request from illegitimate client*/
        if(payload->hnsm_ssn_handle != HNSMS_SESSION_HANDLE_ILLEGAL)
        {
            hnsm_session = HNSMS_SessionGetByHNSMSSessionHandle(payload->hnsm_ssn_handle);

            if(hnsm_session != NULL)
            {
                /*should not return the session if playsesison has been torn down*/
                if(hnsm_session->SessionInfo & E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "request info will fail for hnsm session handle[%d] since it is torn down",
                       payload->hnsm_ssn_handle));

                    status = HNSM_INT_STATUS_NOT_OK;
                }
                else
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "request info hnsm session for play sesion handle[%d] current state[%d]",
                       payload->hnsm_ssn_handle,
                       hnsm_session->hnsms_session_state ));

                    payload->get_playsession_resp->play_session_resp->keep_alive_rate = hnsm_session->keep_alive_rate;
                    payload->get_playsession_resp->play_session_resp->hnsm_ssn_handle = hnsm_session->SessionHandle;
                    payload->get_playsession_resp->play_session_resp->start_play_position = 0;

                    memcpy(&payload->get_playsession_resp->play_session_resp->param, &hnsm_session->param, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));
                    memcpy(&payload->get_playsession_resp->play_session_resp->get_audio_response, &hnsm_session->get_audio_resp, sizeof(HNSM_PLAY_SESSION_GET_AUD_RESPONSE));
                    memcpy(&payload->get_playsession_resp->play_session_resp->get_subt_response, &hnsm_session->get_subt_resp, sizeof(HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE));

                    if(hnsm_session->param.req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
                    {
                        HNSM_GetFollowMePositionForLiveStreaming(hnsm_session->param.channel_id, &payload->get_playsession_resp->play_session_resp->start_play_position);
                    }

                    status = HNSM_INT_STATUS_OK;
                }
            }
            else
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "NOt able to locate the hnsm session by play sesion handle[%d]",
                    payload->hnsm_ssn_handle));
            }
        }
    }
    payload->get_playsession_resp->hnsm_status = status;
}

/****************************************************************************
*
*  Function Name : HNSM_GetFollowMePositionForLiveStreaming
*  Description   : This function is used to retrieve the start play position of the follow me information when the session is going on.
*  Parameters    : [in] channel_id  - channel id 
*                   [out] start_play_position - start play position of the follow me
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_STATUS HNSM_GetFollowMePositionForLiveStreaming(UBYTE *channel_id, LONG *start_play_position)
{
    SERVICE_REF serv_ref                = {0};
    XLOCATOR source_locator             = {{{0}}};
    XPVR_FOLLOW_ME_INFO follow_me_info  = {0};
    XSTATUS  xstatus                    = XSTATUS_ERROR;
    HNSM_STATUS ret_status              = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSM_GetFollowMePositionForLiveStreaming"));
    HNSM_LOG_FN_ENTRY();

    if((channel_id != NULL) && (start_play_position != NULL))
    {
        ret_status = HNSM_GetServiceRefFromChannelID(&serv_ref, channel_id);

        if (ret_status == HNSM_STATUS_SUCCESS)
        {
            ret_status = HNSM_GetXLocatorFromServiceRef(&serv_ref, &source_locator);

            if(ret_status == HNSM_STATUS_SUCCESS)
            {
                xstatus = XPVR_GetFollowMeInfo(&source_locator, &follow_me_info);
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR,"XPVR_GetFollowMeInfo: xstatus[%d]", xstatus));
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR,"is_follow_me[%d], position[%ld]", follow_me_info.is_follow_me, follow_me_info.follow_me_position));

                if((xstatus == XSTATUS_OK) && (follow_me_info.is_follow_me == XTRUE))
                {
                    /*Position is in mili second so need to convert in second*/
                    *start_play_position = (follow_me_info.follow_me_position / 1000);
                }
                else
                {
                    /* when Follow Me is not available for a service, it should have MAX value.*/
                    *start_play_position = HNSM_INVALID_PLAY_POSITION;
                }
                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR,"*start_play_position[%ld]", *start_play_position));
            }
        }
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : HNSM_GetXLocatorFromServiceRef
*  Description   : This function is used to retrieve the source locator from given service reference
*  Parameters    : [in] service_ref  - service reference
*                   [out] source_locator - source locator
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_STATUS HNSM_GetXLocatorFromServiceRef(SERVICE_REF* service_ref, XLOCATOR* source_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    HNSM_STATUS         ret_status      = HNSM_STATUS_ERROR;
    XLOCATOR_EVENT      event_locator   = {0};
    MW_EVENT_REF        current_event   = {0};

    HNSM_DECLARE_FUNCTION(("HNSM_GetServiceRefFromChannelID"));
    HNSM_LOG_FN_ENTRY();

    if((service_ref != NULL) && (source_locator != NULL))
    {
        current_event.event_id            = 0;
        current_event.original_network_id = service_ref->original_network_id;
        current_event.transport_stream_id = service_ref->transport_stream_id;
        current_event.service_id          = service_ref->service_id;

        xstatus = XMW_LOCATOR_EVENT_Make(XFALSE, current_event, &event_locator);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR,"XMW_LOCATOR_EVENT_Make: xstatus[%d]", xstatus));

        if(xstatus  == XSTATUS_OK)
        {
            XMW_LOCATOR_MakeFromLocatorEvent((const XLOCATOR_EVENT *)&event_locator, source_locator);
            ret_status = HNSM_STATUS_SUCCESS;
        }
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : HNSM_GetServiceRefFromChannelID
*  Description   : This function is used to retrieve the channel id from given service reference
*  Parameters    : [in] serv_ref  - service reference
*                   [out] channel_id - source id
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_STATUS HNSM_GetServiceRefFromChannelID(SERVICE_REF *serv_ref, UBYTE *channel_id)
{
    UBYTE service_ref_params_read = 0;
    HNSM_STATUS ret_status = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSM_GetServiceRefFromChannelID"));
    HNSM_LOG_FN_ENTRY();

    if((serv_ref != NULL) && (channel_id != NULL))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR,"channel_id[%s]", channel_id));

        service_ref_params_read = sscanf(
                 (char *)channel_id,"dvb://%hx.%hx.%hx",
                  &serv_ref->original_network_id,
                  &serv_ref->transport_stream_id,
                  &serv_ref->service_id);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "service_ref_params_read[%d], SID[%x], TSID[%x], NID[%x]",
                 service_ref_params_read,serv_ref->service_id, serv_ref->transport_stream_id, serv_ref->original_network_id));

        ret_status = (service_ref_params_read == 3) ? HNSM_STATUS_SUCCESS : HNSM_STATUS_ERROR;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status[%d]", ret_status));

    return ret_status;
}
