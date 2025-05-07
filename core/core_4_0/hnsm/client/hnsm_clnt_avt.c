/*
    Copyright (c) NDS Limited 2013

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


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"
#include "content_util.h"

#include "coredbg.h"

#include "ssm_upnp_client.h"

#include "systemalarm.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"
#include "hnsm_clnt_avt.h"
#include "hnsm_mem.h"
#include "hnsm_clnt_util.h"

static HNSM_INT_STATUS f_mgw_transport_status = HNSM_INT_STATUS_OK;

static void HNSMC_SetGatewayTransportStatus(HNSM_INT_STATUS transport_status);

static HNSM_INT_STATUS HNSMC_GetGatewayTransportStatus(void);

static void HNSMC_ProcessSetNextTransportURIUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessSetNextTransportURIUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcesSetTransportURIUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessSetTransportURIUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session) ;

static void HNSMC_ProcessAVTPlayUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcesAVTPlayUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcesAVTStopUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessAVTStopUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);


static HNSM_INT_STATUS HNSMC_TransportStateChange(
                                    _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                    _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transportState,
                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

static void HNSMC_ProcessAVTStartRbSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);
static void HNSMC_ProcessAVTPauseSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessAVTGetPlaybackinfoSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessAVTSetPositionSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessSetNextTransportURIResults
*  Description   :Process of Set Next Transport state URI Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ProcessSetNextTransportURIResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcessSetNextTransportURIUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessSetNextTransportURIUPNPSuccess(payload, session);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessSetTransportURIResults
*  Description   :Process of Set Transport state URI Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/

void HNSMC_ProcessSetTransportURIResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessSetTransportURIResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcesSetTransportURIUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessSetTransportURIUPNPSuccess(payload, session);
    }
    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTPlayResults
*  Description   :Process AVT Play Results
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
void HNSMC_ProcessAVTPlayResults(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTPlayResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcesAVTPlayUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessAVTPlayUPNPSuccess(payload, session);
    }
    if(session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE)
    {
        HNSMC_SetSessionState(session, HNSMC_STATE_STARTED);
    }
    else
    {
        HNSMC_SetSessionState(session, HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED);

        /* Handling the race condition where MGW Client task receives transportState transition before 'PLAY_RESPONSE_RECEIVED'*/
        if((session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.variable_type == E_HNSM_XML_VariableType_AVT_TransportState) &&
           (session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.specific.transportState == E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING))
        {
            HNSMC_ProcessAVTTransportStateVariable(&(session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled), session);
            session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.specific.transportState = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
            session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.InstanceID = 0;
            session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.variable_type = E_HNSM_XML_VariableTypeUndef;
        }
    }
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTStopResults
*  Description   :Process AVT Stop Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ProcessAVTStopResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{
    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcesAVTStopUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessAVTStopUPNPSuccess(payload, session);
    }
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTSetKeepAliveResults
*  Description   :Process AVT Alive Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ProcessAVTSetKeepAliveResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTSetKeepAliveResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        // ERROR scenario , Need to handle latter
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," Error Code "
            "for session id %x, error_code %x", session->hnsmc_session_handle,payload->error_code));

        HNSMC_HandleSSMError(payload->error_code, session);
    }
    else
    {
        /*Client will only Start the timer for keep Alive in started state, */
        if (session->hnsmc_session_state == HNSMC_STATE_STARTED || session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE)
        {
             HNSMC_Util_SetAlaram(&session->keep_alive_timeout_alarm_hdl,
                session->hnsmc_session_handle, HNSMC_SESSION_KEEP_ALIVE);
             HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," Setting KEEP ALIVE ALRAM for session id %x",
                session->hnsmc_session_handle));
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM state is not started :"
                " current state %d", session->hnsmc_session_state));
        }
    }
}



/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessSetNextTransportURIUPNPError
*  Description   :Process of Set Next Transport State URI results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessSetNextTransportURIUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessSetNextTransportURIUPNPError");

    if (payload->error_code == SSM_UPNP_SOAP_E_ACTION_TIMEOUT)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Timeout from the GW-no answer received"));
        HNSMC_HandleSSMError(payload->error_code, session);
    }

    /*Below part of code shall come during error ahndling*/
    if (session->hnsmc_session_state == HNSMC_STATE_CREATING_SETNEXTURI_CALLED)
    {
        /* error case.*/
        HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"SetAVTransportURI got error code: %d, ret_status %x",
                        payload->error_code,
                        payload->ret_status));

        if (payload->error_code == 718 /*UPNP_INVALID_INSTANCE_ID*/)
        {
            /* if the reason for failure is UPNP_INVALID_INSTANCE_ID there is no use to call connection complete*/
            //HNSMC_DestroyAllSessionsWithCMid(session, NsmClntUpnpErrorToException (payload->error_code));
        }
        else
        {
            /* We send connection complete which will casue session destroy to be send*/
            /* convert code to exception */
            //session->destroy_exception = NsmClntUpnpErrorToException (payload->error_code);

            /*cant help even if it fails*/
            (void)HNSMC_PerformCMConnectionCompleteAction(session);
        }
    }
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessSetNextTransportURIUPNPSuccess
*  Description   : Process Set Next Transport URI Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessSetNextTransportURIUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;
    HNSMC_EVENT_PAYLOAD event_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessSetNextTransportURIUPNPSuccess");
    HNSM_LOG_FN_ENTRY();

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 5",
                            "Received SetNextAVTransportURI response from MGW AVT InstanceID %u hnsmc_session_state %d",
                            session->hnsmc_AVTransportID, session->hnsmc_session_state));
    if (session->hnsmc_session_state == HNSMC_STATE_CREATING_SETNEXTURI_CALLED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_SetNextAVTransportURI,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the reuslt document failed"));
        }
        else
        {
            HNSMC_SetSessionState(session, HNSMC_STATE_CREATED);

            HNSMC_FormListenerCallbackEventPayload(HNSMC_EVENT_SESSION_CREATED, session, NULL, &event_pl);

            if (NULL != session->listner_cb)
            {
                session->listner_cb(session->hnsmc_session_handle, &event_pl);
            }
            if(event_pl.event_payload.hnsmc_ssn_created_pl.gateway_content_URI != NULL)
            {
                HNSM_Mem_Free(event_pl.event_payload.hnsmc_ssn_created_pl.gateway_content_URI);
            }
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcesSetTransportURIUPNPError
*  Description   :Process Set Transport URI error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcesSetTransportURIUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcesSetTransportURIUPNPError");

    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Error Occured in Set Transport URI"));
    HNSMC_HandleSSMError(payload->error_code, session);

    if (session->hnsmc_session_state == HNSMC_STATE_CREATING_SETNEXTURI_CALLED)
    {
        /* error case.*/
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SetAVTransportURI got error code: %d, ret_status %x",
                        payload->error_code,
                        payload->ret_status));

        if (payload->error_code == 718 /*UPNP_INVALID_INSTANCE_ID*/)
        {
            /* if the reason for failure is UPNP_INVALID_INSTANCE_ID there is no use to call connection complete*/
            //HNSMC_DestroyAllSessionsWithCMid(session, NsmClntUpnpErrorToException (payload->error_code));
        }
        else
        {
            /* We send connection complete which will casue session destroy to be send*/
            /* convert code to exception */
            //session->destroy_exception = NsmClntUpnpErrorToException (payload->error_code);

            /*cant help even if it fails*/
            (void)HNSMC_PerformCMConnectionCompleteAction(session);
        }
    }
}

/*Done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessSetTransportURIUPNPSuccess
*  Description   :Process Set Transport URI Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessSetTransportURIUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessSetTransportURIUPNPSuccess");
    HNSM_LOG_FN_ENTRY();


    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 7", "Received SetAVTransportURI response from MGW AVT InstanceID %u", session->hnsmc_AVTransportID));
    if (session->hnsmc_session_state == HNSMC_STATE_STARTING_SETURI_CALLED)
    {

        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_SetAVTransportURI,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:SetTransportURi failure"));
        }
        else
        {
            /*this funciton is currently written to undertake action of play as a result
            of receiving set next transport URI results; the action to be taken can be changed by introducing a
            job tpe check later on; currently this will by defualt invoke set next transport URI*/

            /* Invoke Action: Play */
            if(HNSM_INT_STATUS_OK != HNSMC_PerformPlayAction(session))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Invoking AVT:PLAY HAS FAILED"));
            }
        }
    }
    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcesAVTPlayUPNPError
*  Description   : Process AVT Play Error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcesAVTPlayUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcesAVTPlayUPNPError");

    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Error in Proces AV TPlay Response"));
    HNSMC_HandleSSMError(payload->error_code, session);

    if (session->hnsmc_session_state == HNSMC_STATE_STARTING_PLAY_CALLED)
    {
        if (payload->error_code == 718 /*UPNP_INVALID_INSTANCE_ID*/)
        {
            /* destroy all sessions with the same CM ID including the present one */
            /*TODO: as a part of error handling; no handling of UPNP exceoptions is dione now*/
            //HNSMC_DestroyAllSessionsWithCMid(session, NsmClntUpnpErrorToException (payload->error_code));
        }
        else
        {
            /*TODO: as a part of error handling; no failed notification*/
            //HNSMC_StopOrFailSession(session,HNSMC_EVENT_SESSION_FAILED,NsmClntUpnpErrorToException (payload->error_code));
        }
    }
    else
    {
        /*TODO: as a part of error handling; no failed notification exists as of now*/
        //event_payload.speed_request_response.status = VRM_JOB_STATUS_FAILURE;
        //session->cb(HNSMC_EVENT_SESSION_FAILED, session->session_handle, &event_payload);
    }
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTPlayUPNPSuccess
*  Description   : Process UPNP Play Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessAVTPlayUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTPlayUPNPSuccess");
    HNSM_LOG_FN_ENTRY();

    if (( session->hnsmc_session_state == HNSMC_STATE_STARTING_PLAY_CALLED )
        || ( session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE ))
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_Play,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:SetTransportURi failure"));
        }
        else
        {
            /*No action reqwuired to be taken as of now*/
            if( session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE )
            {
                HNSMC_TransportPlaySpeedChange( session );
            }
            else
            {
                /*TODO: remove below done for test*/
                //Test_HNSM_Statevariablechange(E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING);
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SUCCESS:: TAKE NOP ACTION; wait for transport state"));
            }
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to accept play results: session state[%x]",
            session->hnsmc_session_state));
    }

    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcesAVTStopUPNPError
*  Description   :Process AVT Stop Error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcesAVTStopUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcesAVTStopUPNPError");


    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Proces AVT Stop UPNP Error Occured"));
    HNSMC_HandleSSMError(payload->error_code, session);

    if (session->hnsmc_session_state == HNSMC_STATE_STOPPING_STOP_CALLED)
    {
        /*TODO: as a part of error handling; no failed notification as of now*/
        /*HNSMC_StopOrFailSession(session,
                        NSM_CLNT_SESSION_EVENT_FAILED,
                        NsmClntUpnpErrorToException (payload->error_code));*/
    }
}


/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTStopUPNPSuccess
*  Description   :Process AVT Stop Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessAVTStopUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTStopUPNPSuccess");

    if (session->hnsmc_session_state == HNSMC_STATE_STOPPING_STOP_CALLED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_Stop,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:SetTransportURi failure"));
        }
        else
        {
            /*No action reqwuired to be taken as of now*/
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"No action reqwuired to be taken as of now; wait for STOPPED transport state"));

            /*TODO:r emove  below; doen for ttest*/
            //Test_HNSMS_NotifyTransportStateChange(E_HNSM_XML_TRANSPORT_STATE_STOPPED);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to acceopt stop results: session state[%x]",
            session->hnsmc_session_state));
    }
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_PerformPlayAction
*  Description   :Perform Play Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformPlayAction(HNSMC_Session* hnsmc_session)

{
    HNSM_XML_Action action;

    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    /* Invoke Action: PrepareForConnection */
    action.action_type = HNSM_XML_ActionType_AVT_Play;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;
    action.params.play.Speed = hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed;
    action.params.play.Position = hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.position;

    if( HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 8", "Sent AVTPlay request to MGW AVT InstanceID %u", hnsmc_session->hnsmc_AVTransportID));

        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STARTING_PLAY_CALLED);
    }

    return hnsm_status;
}
HNSM_INT_STATUS HNSMC_PerformPlaySpeedChange(HNSMC_Session* hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    memset(&action, 0x00, sizeof(HNSM_XML_Action));
    action.action_type = HNSM_XML_ActionType_AVT_Play;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;
    action.params.play.Speed = hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed;
    if( HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START ", "Sent AVTPlay SPEED CHANGE request to MGW AVT InstanceID %u", hnsmc_session->hnsmc_AVTransportID));
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STARTED_SPEED_CHANGE);
    }
    return hnsm_status;
}

HNSM_INT_STATUS HNSMC_PerformSetPositionAction(HNSMC_Session* hnsmc_session)

{
    HNSM_XML_Action action;

    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    /* Invoke Action: PrepareForConnection */
    action.action_type = HNSM_XML_ActionType_AVT_SetPosition;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;

    action.params.play.Origin = hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.origin;
    action.params.play.Position = hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.position;

    if( HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 9", "Sent AVT Setposition request to MGW AVT InstanceID %u", hnsmc_session->hnsmc_AVTransportID));
    }

    return hnsm_status;
}

/****************************************************************************
*  Function Name:  HNSMC_ProcessAVTTransportStatusVariable
*  Description   :Process AVT Transport Status
*  Parameters    : var_state, hnsmc_session
*  Returns       : HNSM_INT_STATUS_OK
*****************************************************************************/
HNSM_INT_STATUS HNSMC_ProcessAVTTransportStatusVariable(
                                                        _HNSM_IN_ HNSM_XML_VariableState* var_state,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTTransportStatusVariable");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"received transport Status %d",
                        var_state->specific.transportStatus));

    HNSMC_SetGatewayTransportStatus(var_state->specific.transportStatus);

    return HNSM_INT_STATUS_OK;
}

static void HNSMC_SetGatewayTransportStatus(HNSM_INT_STATUS transport_status)
{
    f_mgw_transport_status = transport_status;
}
static HNSM_INT_STATUS HNSMC_GetGatewayTransportStatus(void)
{
    return f_mgw_transport_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTTransportStateVariable
*  Description   :Process AVT Transport State
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_ProcessAVTTransportStateVariable(
                                                        _HNSM_IN_ HNSM_XML_VariableState* var_state,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    SYSTEM_EXCEPTION_Type exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    /* the transport state can be notified alone,
      or with transportstatus and the transportplayspeed for the change speed notification
      or with transportstatus for stopped state, in case stopped because of error */

    /*in case of stopped, get the transport status saying the exception if it exist */
    if (var_state->specific.transportState == E_HNSM_XML_TRANSPORT_STATE_STOPPED)
    {
        exception = (SYSTEM_EXCEPTION_Type)HNSMC_GetGatewayTransportStatus();
    }
    else
    {
        exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
        /*reset GW transport status in other transport state (other than STOPPED) from GW*/
        HNSMC_SetGatewayTransportStatus(HNSM_INT_STATUS_OK);
    }

    hnsm_status = HNSMC_TransportStateChange(hnsmc_session, var_state->specific.transportState, exception);

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessAVTReviewBufferStateVariable
*  Description   :Process AVT review buffer State
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_ProcessAVTReviewBufferStateVariable(
                                                        _HNSM_IN_ E_HNSM_XML_RB_STATUS rbStatus,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTReviewBufferStateVariable");
    HNSM_LOG_FN_ENTRY();
    SYSTEM_EXCEPTION_Type exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_EVENT_PAYLOAD event_pl;
    HNSMC_EVENT event;
    if(!((rbStatus > E_HNSM_XML_RB_STATUS_UNDEF) && (rbStatus < E_HNSM_XML_RB_STATUS_LAST)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Invalid rbStatus state received: [%x]", rbStatus));
    }
    else
    {
        if (rbStatus == E_HNSM_XML_RB_STATUS_STARTED)
        {
            event = HNSMC_EVENT_SESSION_RB_STARTED;
        }
        else if (rbStatus == E_HNSM_XML_RB_STATUS_STOPPED)
        {
            event = HNSMC_EVENT_SESSION_RB_STOPPED;
        }
        HNSMC_FormListenerCallbackEventPayload(
                            event,
                            hnsmc_session,
                            &exception,
                            &event_pl);
        if (NULL != hnsmc_session->listner_cb)
        {
            hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
        }
        hnsm_status = HNSM_INT_STATUS_OK;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x Rb state now rbStatus %d",
            hnsmc_session->hnsmc_session_handle, rbStatus));
    }
    return hnsm_status;
}

/*  Function Name:  HNSMC_TransportStateChange
*  Description   :Process Transport State Change
*  Parameters    :
*  Returns       :HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_TransportStateChange(
                                    _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                    _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transportState,
                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_TransportStateChange");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"start. transportState = %d", transportState));

    if(!((transportState > E_HNSM_XML_TRANSPORT_STATE_UNDEF) && (transportState < E_HNSM_XML_TRANSPORT_STATE_LAST)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Invalid transprot state received: [%x]", transportState));
    }

    switch (transportState)
    {
        case E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING:
            HNSMC_TransportStateTransitioning(hnsmc_session, exception);
            break;

        case E_HNSM_XML_TRANSPORT_STATE_STOPPED:
            HNSMC_TransportStateStopped(hnsmc_session, exception);
            break;

        case E_HNSM_XML_TRANSPORT_STATE_PLAYING:
            HNSMC_TransportStatePlaying(hnsmc_session, exception);
            break;
        case E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK:
        case E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING:
        case E_HNSM_XML_TRANSPORT_STATE_RECORDING:
        case E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT:
            HNSM_LOG_WARN((HNSM_TRACE_INFO_ERROR,"No required to handled this time"));
            break;

        case E_HNSM_XML_TRANSPORT_STATE_UNDEF:
        case E_HNSM_XML_TRANSPORT_STATE_LAST:
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Illegal transport state!"));
            hnsm_status = HNSM_INT_STATUS_NOT_OK;
            break;
    }

    return hnsm_status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_PerformSetURIAction
*  Description   :Perform Set URI Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformSetURIAction(HNSMC_Session *session, BOOLEAN isSetNext)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    ULONG Drm_tag=0;
    HNSMC_EVENT_PAYLOAD event_pl;
    HNSM_DECLARE_FUNCTION("HNSMC_PerformSetURIAction");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Start isSetNext:%d", isSetNext));

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    /*if gateway content URI is not already set*/
    if(session->gateway_content_uri == NULL)
    {
        if(NULL == (session->gateway_content_uri = (UBYTE *)HNSM_Mem_Alloc(HNSM_MAX_CONTENT_URI_LEN)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for gateway_content_uri,size [%x]", HNSM_MAX_CONTENT_URI_LEN));
        }
        else
        {
            /* Convert content identifier to gateway understandable URI format */
            if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_FormContentUri(
                                                                    session->content_id,
                                                                    session->gateway_content_uri,
                                                                    HNSM_MAX_CONTENT_URI_LEN)))
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Forming Gateway content URI from content ID[%s] failure", session->content_id));
                HNSM_Mem_Free(session->gateway_content_uri);
                session->gateway_content_uri = NULL;
            }
        }
    }

    if(session->gateway_content_uri != NULL)
    {
        if(isSetNext)
        {
            /* Invoke Action: Set next transport URI*/
            action.action_type = HNSM_XML_ActionType_AVT_SetNextAVTransportURI;
        }
        else
        {
            /* Invoke Action: Set next transport URI*/
            action.action_type = HNSM_XML_ActionType_AVT_SetAVTransportURI;
        }

        action.InstanceID = session->hnsmc_AVTransportID;
        action.params.avt_url.URI = (BYTE *)session->gateway_content_uri;
        action.params.avt_url.URIMetaData.URI_tag = session->hnsmc_session_handle;
        /*TODO: fetch from navigator CA module and pass it*/
        if( NAV_STATUS_OK == NAVIGATOR_API_GetDRMTagFromUDN(&Drm_tag, session->device_UDN) )
        {
            action.params.avt_url.URIMetaData.vgdrm_tag = Drm_tag;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"VG DRM TAG as paseed:[%x]", Drm_tag));

        action.params.avt_url.URIMetaData.job_params.job_type = HNSM_JobType2SystemJob(session->hnsmc_job_type);


        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"speed %d:next%d", session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed,isSetNext));

        if ((session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed != 1000) && (isSetNext == TRUE))
        {
            HNSMC_SetSessionState(session, HNSMC_STATE_CREATED);

            HNSMC_FormListenerCallbackEventPayload(HNSMC_EVENT_SESSION_CREATED, session, NULL, &event_pl);

            if (NULL != session->listner_cb)
            {
                session->listner_cb(session->hnsmc_session_handle, &event_pl);
            }
            if(event_pl.event_payload.hnsmc_ssn_created_pl.gateway_content_URI != NULL)
            {
                HNSM_Mem_Free(event_pl.event_payload.hnsmc_ssn_created_pl.gateway_content_URI);
            }
            hnsm_status = HNSM_INT_STATUS_OK;
        }
        else
        {
        hnsm_status = HNSMC_Util_InvokeAction(session, &action);

        if( hnsm_status == HNSM_INT_STATUS_OK )
        {
            if(action.action_type == HNSM_XML_ActionType_AVT_SetNextAVTransportURI)
            {
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 4", "Sent SetNextAVTransportURI request to MGW AVT Instance ID %u", session->hnsmc_AVTransportID));
            }
            else
            {
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 6", "Sent SetAVTransportURI request to MGW AVT Instance ID %u", session->hnsmc_AVTransportID));
            }
        }
        }
    }
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/*Done*/
/****************************************************************************
*
*  Function Name:  HNSMC_PerformAVTStopAction
*  Description   :Perform AVT Stop Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformAVTStopAction(HNSMC_Session* hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformAVTStopAction");
    HNSM_LOG_FN_ENTRY();

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    /* Invoke Action: PrepareForConnection */
    action.action_type = HNSM_XML_ActionType_AVT_Stop;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;

    /*TODO: remove the blow testcode*/
    //last_action = HNSM_XML_ActionType_AVT_Stop;

    hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action);

    if(hnsm_status != HNSM_INT_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to Perform Perform AVT Stop Action due to Error"));
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 3", "Sent AVTStop request to MGW AVT InstanceID %u", action.InstanceID));

        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STOPPING_STOP_CALLED);
        HNSMC_Util_SetAlaram(&hnsmc_session->action_responce_timeout_alarm_hdl,
                hnsmc_session->hnsmc_session_handle, HNSMC_SESSION_STOP_TIMEOUT);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," Setting ACTION RESPONCE ALRAM for session id %x",
        hnsmc_session->hnsmc_session_handle));
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_SendAVTKeepLive
*  Description   : Send the AVT cammonds to gateway and start the timer
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/

HNSM_INT_STATUS HNSMC_SendAVTKeepLive(_HNSM_IN_ HNSMC_Session *hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_SendAVTKeepLive");
    HNSM_LOG_FN_ENTRY();

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    action.action_type = HNSM_XML_ActionType_AVT_SetKeepAlive;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;

    /*Send the signal keep Alive to the Server box */
    hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_PerformStartRBAction
*  Description   : Send the private AVT cammonond (START RB) to gateway
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformStartRBAction(_HNSM_IN_ HNSMC_Session *hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMC_PerformStartRBAction");
    HNSM_LOG_FN_ENTRY();
    memset(&action, 0x00, sizeof(HNSM_XML_Action));
    action.action_type = HNSM_XML_ActionType_AVT_StartRB;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;
    hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action);
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_SendSetSpeed
*  Description   : Send the pause AVT command to gateway
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformAVTPauseAction(_HNSM_IN_ HNSMC_Session *hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMC_PerformAVTPauseAction");
    HNSM_LOG_FN_ENTRY();

    memset(&action, 0x00, sizeof(HNSM_XML_Action));
    action.action_type = HNSM_XML_ActionType_AVT_Pause;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;

    if( HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STARTED_SPEED_CHANGE);
    }
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

void HNSMC_ProcessAVTStartRbResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTStartRbResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
          HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to Start RB due to Error"));
    }
    else
    {
        HNSMC_ProcessAVTStartRbSuccess(payload, session);
    }
}

void HNSMC_ProcessAVTSetPositionResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTSetPositionResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
          HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to set position due to Error"));
    }
    else
    {
        HNSMC_ProcessAVTSetPositionSuccess(payload, session);
    }
}

void HNSMC_ProcessAVTPauseResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTPauseResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
          HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to pause due to Error"));
    }
    else
    {
        HNSMC_ProcessAVTPauseSuccess(payload, session);
    }
    HNSM_LOG_FN_EXIT();
}

void HNSMC_ProcessAVTGetPlaybackInfoResults(
                                    _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                    _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTGetPlaybackInfoResults");
    HNSM_LOG_FN_ENTRY();

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"AVTGetPosition got error code: %d, ret_status %x",
            payload->error_code,
            payload->ret_status));
        HNSMC_ProcessAVTGetPlaybackinfoFailure(session, HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_UPNP);
    }
    else
    {
        HNSMC_Util_CancelAlarm(&session->get_position_action_responce_timeout_alarm_hdl);
        HNSMC_ProcessAVTGetPlaybackinfoSuccess(payload, session);
    }
    HNSM_LOG_FN_EXIT();
}

static void HNSMC_ProcessAVTGetPlaybackinfoSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTGetPlaybackinfoSuccess");
    HNSM_LOG_FN_ENTRY();

    if ((session->hnsmc_session_state == HNSMC_STATE_STARTED)
        || (session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE))
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_GetPlaybackInfo,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:GETPLAYBACKINFO  failure"));
        }
        else
        {
            HNSMC_FormListenerCallbackPlaybackinfoEventPayload(session, &action_result.params.avt_play_res);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to accept GETPOSITION results: session state[%x]",
            session->hnsmc_session_state));
    }
    HNSM_LOG_FN_EXIT();
}

void HNSMC_ProcessAVTGetPlaybackinfoFailure(
                                _HNSM_IN_ HNSMC_Session *session,
                                _HNSM_IN_ HNSMC_GET_PLAYBACKINFO_ACTION_ERROR error)
{
    HNSMC_EVENT_PAYLOAD event_pl;
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTGetPlaybackinfoFailure");
    HNSM_LOG_FN_ENTRY();

    HNSMC_Util_CancelAlarm(&session->get_position_action_responce_timeout_alarm_hdl);
    memset(&event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

    event_pl.event = HNSMC_EVENT_SESSION_PLAY_POSITION_RETRIEVED;
    event_pl.user_tag = session->hnsmc_session_handle;
    event_pl.event_payload.hnsmc_ssn_avt_pl.error = error;
    event_pl.hnsm_status = HNSM_STATUS_ERROR;

    if (NULL != session->listner_cb)
    {
        session->listner_cb(session->hnsmc_session_handle, &event_pl);
    }

    HNSM_LOG_FN_EXIT();
}


static void HNSMC_ProcessAVTPauseSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTPauseSuccess");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMC_STATE_STARTED_SPEED_CHANGE state=%d",session->hnsmc_session_state));
    if ((session->hnsmc_session_state == HNSMC_STATE_STARTED)
        || (session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE ))
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_Pause,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:Pause failure"));
        }
        else
        {
            if( session->hnsmc_session_state == HNSMC_STATE_STARTED_SPEED_CHANGE )
            {
                HNSMC_TransportPlaySpeedChange( session);
                HNSMC_SetSessionState( session, HNSMC_STATE_STARTED);
            }
            else
            {
                HNSM_LOG_INFO(( HNSM_TRACE_INFO_INFO,"SUCCESS:: TAKE NOP ACTION; wait for transport state"));
            }
        }
    }
    else
    {
        HNSM_LOG_ERROR(( HNSM_TRACE_INFO_ERROR,"Session state is not proper to accept play results: session state[%x]",
            session->hnsmc_session_state));
    }
    HNSM_LOG_FN_EXIT();
}

static void HNSMC_ProcessAVTStartRbSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTStartRbSuccess");
    HNSM_LOG_FN_ENTRY();
    if (session->hnsmc_session_state == HNSMC_STATE_STARTED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_StartRB,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:start Rb failure"));
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SUCCESS:: TAKE NOP ACTION; wait for transport state"));
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to accept play results: session state[%x]",
            session->hnsmc_session_state));
    }
    HNSM_LOG_FN_EXIT();
}


static void HNSMC_ProcessAVTSetPositionSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessAVTSetPositionSuccess");
    HNSM_LOG_FN_ENTRY();
    if (session->hnsmc_session_state == HNSMC_STATE_STARTED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_AVT_SetPosition,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:Set position failure"));
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SUCCESS:: TAKE NOP ACTION;"));
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to accept play results: session state[%x]",
            session->hnsmc_session_state));
    }
    HNSM_LOG_FN_EXIT();
}

HNSM_INT_STATUS HNSMC_PerformGetPlaybackInfoAction(_HNSM_IN_ HNSMC_Session *hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMC_PerformGetPlaybackInfoAction");
    HNSM_LOG_FN_ENTRY();

    memset(&action, 0x00, sizeof(HNSM_XML_Action));
    action.action_type = HNSM_XML_ActionType_AVT_GetPlaybackInfo;
    action.InstanceID = hnsmc_session->hnsmc_AVTransportID;

    if( HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        HNSMC_Util_SetAlaram(&hnsmc_session->get_position_action_responce_timeout_alarm_hdl,
        hnsmc_session->hnsmc_session_handle, HNSMC_GETPOSITION_RESPONSE_TIMEOUT);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," Setting GETPOSITION ACTION RESPONCE ALRAM for session id %x",
        hnsmc_session->hnsmc_session_handle));
    }
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}
