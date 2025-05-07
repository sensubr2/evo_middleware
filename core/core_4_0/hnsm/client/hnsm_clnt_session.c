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
#include "ucos.h"
/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apievent.h"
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
#include "coretask.h"

#include "ssm_upnp_client.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemstring.h"
#include "ca_core.h"
#include "cmi_cmm.h"

#include "device.h"
#include "apisvm.h"

#include "hnsm_api.h"
#include "hnsm_common.h"
#include "svmhnsm.h"


#include "systemalarm.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"
#include "hnsm_clnt_session.h"
#include "hnsm_mem.h"
#include "hnsm_clnt_cm.h"
#include "hnsm_clnt_util.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Static memory allocation for HNSM client session */
static HNSMC_Session f_hnsmc_session[HNSMC_MAX_SESSIONS];
static const char *HNSMC_lntState2Str(HNSMC_STATE state);

#if HNSM_DEBUG_LEVEL > 0

/*!<
  \Description: convert clnt state to string
\*---------------------------------------------------------------------------*/
static const char *HNSMC_lntState2Str(HNSMC_STATE state)
{
    switch (state)
    {
        case HNSMC_STATE_UNDEF:
            return "undef";
        case HNSMC_STATE_CREATING_PREPARE_FOR_CONNECTION_CALLED:
            return "STATE_CREATING_PREPARE_FOR_CONNECTION_CALLED";
        case HNSMC_STATE_CREATING_SETNEXTURI_CALLED:
            return "STATE_CREATING_SETNEXTURI_CALLED";
        case HNSMC_STATE_CREATED:
            return "STATE_CREATED";
        case HNSMC_STATE_STARTING_SETURI_CALLED:
            return "STATE_STARTING_SETURI_CALLED";
        case HNSMC_STATE_STARTING_PLAY_CALLED:
            return "STATE_STARTING_PLAY_CALLED";
        case HNSMC_STATE_STARTED:
            return "STATE_STARTED";
        case HNSMC_STATE_STOPPING_STOP_CALLED:
            return "STATE_STOPPING_STOP_CALLED";
        case HNSMC_STATE_STOPPED:
            return "STATE_STOPPED";
        case HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED:
            return "STATE_DESTROYING_CONNECTION_COMPLETE_CALLED";
        case HNSMC_STATE_ERROR:
            return "STATE_ERROR";
        case HNSMC_STATE_LAST:
            return "undef";
        case HNSMC_STATE_STARTING_SEEK_CALLED:
            return "HNSMC_STATE_STARTING_SEEK_CALLED";
        case HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED:
            return "HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED";
        case HNSMC_STATE_INVALIDATED:
            return "HNSMC_STATE_INVALIDATED";
        case HNSMC_STATE_STARTED_SPEED_CHANGE:
            return "HNSMC_STATE_STARTED_SPEED_CHANGE";
    }
    return "unknown";
}

#endif

/****************************************************************************
*
*  Function Name:  HNSMC_Session_Init
*  Description   :Initializes the session
*  Parameters    :
*  Returns       : STATUS
*
*****************************************************************************/
STATUS HNSMC_Session_Init(void)
{
    ULONG ssn_indx = 0;

    for (ssn_indx = 0u; ssn_indx< HNSMC_MAX_SESSIONS; ssn_indx++)
    {
        f_hnsmc_session[ssn_indx].content_id = NULL;
        f_hnsmc_session[ssn_indx].gateway_content_uri = NULL;
        memset(f_hnsmc_session[ssn_indx].device_UDN, 0,HNSM_UPNP_DEVICE_UDN_LEN);
        f_hnsmc_session[ssn_indx].hnsmc_CMID = HNSM_CM_ID_ILLEGAL;
        f_hnsmc_session[ssn_indx].hnsmc_AVTransportID = HNSM_AVT_ID_ILLEGAL;
        f_hnsmc_session[ssn_indx].hnsmc_RcsID = HNSM_RCS_ID_ILLEGAL;
        f_hnsmc_session[ssn_indx].hnsmc_session_handle = HNSM_SESSION_HANDLE_ILLEGAL;
        f_hnsmc_session[ssn_indx].hnsmc_job_type = HNSMC_JOB_UNDEF;
        f_hnsmc_session[ssn_indx].xconn_id = XCONNECTION_INVALID;
        f_hnsmc_session[ssn_indx].xconn_state = HNSM_XCONN_NOT_AVAILABLE;
        f_hnsmc_session[ssn_indx].hnsmc_session_state = HNSMC_STATE_UNDEF;
        f_hnsmc_session[ssn_indx].listner_cb = NULL;
        f_hnsmc_session[ssn_indx].user_tag = HNSM_INALID_USER_TAG;
        f_hnsmc_session[ssn_indx].action_responce_timeout_alarm_hdl =  SYSTEMALARM_HANDLE_ILLEGAL;
        f_hnsmc_session[ssn_indx].keep_alive_timeout_alarm_hdl =  SYSTEMALARM_HANDLE_ILLEGAL;
        f_hnsmc_session[ssn_indx].transport_state = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
        memset(&f_hnsmc_session[ssn_indx].ssn_start_params, 0, sizeof(HNSMC_SSN_START_PARAMS));
        memset(&f_hnsmc_session[ssn_indx].hnsmc_job_params, 0x00, sizeof(HNSMC_JOB_PARAMS));
    }

    return OK;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_FindFreeSession
*  Description   : Finds a Free Session
*  Parameters    :
*  Returns       : HNSM_SEssion *
*
*****************************************************************************/
HNSMC_Session* HNSMC_FindFreeSession(void)
{
    ULONG indx = 0;
    HNSM_DECLARE_FUNCTION("HNSMC_FindFreeSession");
    HNSM_LOG_FN_ENTRY();

    for (indx = 0u; indx < HNSMC_MAX_SESSIONS; indx++)
    {
        if (f_hnsmc_session[indx].hnsmc_session_handle == HNSM_SESSION_HANDLE_ILLEGAL)
        {
            HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"session = [%x]", &(f_hnsmc_session[indx])));
            return &(f_hnsmc_session[indx]);
        }
    }
    HNSM_LOG_FN_EXIT();

    return NULL;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_GetSessionByHandle
*  Description   :Gets HNSM Session by Handle
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
HNSMC_Session* HNSMC_GetSessionByHandle(
                                        _HNSM_IN_ HNSMC_SESSION_HANDLE session_handle)
{
    ULONG indx = 0;

    for (indx = 0u; indx < HNSMC_MAX_SESSIONS; indx++)
    {
        if (f_hnsmc_session[indx].hnsmc_session_handle == session_handle)
        {
            return &(f_hnsmc_session[indx]);
        }
    }

    return NULL;
}

/****************************************************************************
*
*  Function Name:  HNCMC_SessionGetByAVTInstanceID
*  Description   : Gets Session by AVT Instance ID
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
HNSMC_Session* HNCMC_SessionGetByAVTInstanceID(LONG AVT_instance_id)
{
    unsigned int i;

    for (i = 0u; i < HNSMC_MAX_SESSIONS; i++) {
        if ( (f_hnsmc_session[i].hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL) &&
            (f_hnsmc_session[i].hnsmc_AVTransportID == AVT_instance_id))
        {
            return &(f_hnsmc_session[i]);
        }
    }
    return NULL;
}


/****************************************************************************
*
*  Function Name:  HNSMC_NotifySessionErrorForDeviceUDN
*  Description   : Gets Session by AVT Instance ID
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
void HNSMC_NotifySessionErrorForDeviceUDN(const UBYTE *device_udn)
{
    unsigned int i;
    HNSMC_CONNECTION_ID connection_id;

    HNSM_DECLARE_FUNCTION("HNSMC_NotifySessionErrorForDeviceUDN");

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"device_udn: %s", device_udn));

    HNSMC_PrintSessions();

    /*On session error reset f_hnsmc_connection_id values*/
    connection_id.AVTransportID = HNSM_AVT_ID_ILLEGAL;
    connection_id.ConnectionID = HNSM_CM_ID_ILLEGAL;
    connection_id.RcsID = HNSM_RCS_ID_ILLEGAL;
    HNSMC_SetConnectionID(connection_id, FALSE);

    /* No point on checking and closing the session in case there is no UDN */
    if(!strnlen_s((const char *)device_udn, HNSM_UPNP_DEVICE_UDN_LEN))
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"device_udn string length: [%d]", strlen((const char *)device_udn)));
        return;
    }

    for (i = 0u; i < HNSMC_MAX_SESSIONS; i++)
    {
        if ((f_hnsmc_session[i].hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL)
            && (!strncmp((const char *)f_hnsmc_session[i].device_UDN,
            (const char *)device_udn, HNSM_UPNP_DEVICE_UDN_LEN)))
        {
            HNSMC_HandleInternalError(&f_hnsmc_session[i]);
        }
        /* Notify the disconnection even if the session handle is NULL, and there is active UDN passed here */
        else
        {
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"f_hnsmc_session device_UDN: [%d]%s", i, f_hnsmc_session[i].device_UDN));
            HNSMC_HandleSSMError(HNSM_UPNP_SOCKET_CONNECT_ERROR, &f_hnsmc_session[i]);
        }
    }

}

/****************************************************************************
*
*  Function Name:  HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN
*  Description   : Gets Session by AVT Instance ID
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
void HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN(const UBYTE *device_udn)
{
    unsigned int i;
    HNSMC_CONNECTION_ID connection_id;
    GATEWAY_STATUS_INFO status_info = {0};

    HNSM_DECLARE_FUNCTION("HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN");

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"device_udn: %s", device_udn));

    HNSMC_PrintSessions();

    /*On session error reset f_hnsmc_connection_id values*/
    connection_id.AVTransportID = HNSM_AVT_ID_ILLEGAL;
    connection_id.ConnectionID = HNSM_CM_ID_ILLEGAL;
    connection_id.RcsID = HNSM_RCS_ID_ILLEGAL;
    HNSMC_SetConnectionID(connection_id, FALSE);
    status_info.status = GATEWAY_STATUS_NOT_AVAILABLE;
    OSQEasyPost(&status_info, sizeof(status_info),
                    APP_EV_QUEUE, OSGetTaskID(),
                    APP_TASK, EV_MGW_GATEWAY_STATUS_EVENT);

    for (i = 0u; i < HNSMC_MAX_SESSIONS; i++)
    {
        if ((f_hnsmc_session[i].hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL)
            && (!strncmp((const char *)f_hnsmc_session[i].device_UDN,
            (const char *)device_udn, HNSM_UPNP_DEVICE_UDN_LEN)))
            {
                f_hnsmc_session[i].session_error = HNSMC_SESSION_ERROR_MGW_NOT_RESPONDING;
                HNSMC_HandleInternalError(&f_hnsmc_session[i]);
            }
        }
    }



/*To be don e only during error handling*/
/* destroying all nsm_clnt sessions with the same AVTransportID and ConnectionID (including the current session).*/
/****************************************************************************
*
*  Function Name:  HNSMC_DestroyAllSessionsWithCMid
*  Description   :Destroys Session
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_DestroyAllSessionsWithCMid (
                                    _HNSM_IN_ HNSMC_Session *session,
                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    unsigned int i;
    HNSMC_EVENT_PAYLOAD event_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_DestroyAllSessionsWithCMid");

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"Start SessionHdl: 0x%x ConnectionID:0x%x, AVTransportID: 0x%x",
                session->hnsmc_session_handle,
                session->hnsmc_CMID,
                session->hnsmc_AVTransportID));

    for (i = 0u; i < HNSMC_MAX_SESSIONS; i++)
    {
        if (f_hnsmc_session[i].hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL)
        {
            if ((f_hnsmc_session[i].hnsmc_CMID == session->hnsmc_CMID) &&
                (f_hnsmc_session[i].hnsmc_AVTransportID == session->hnsmc_AVTransportID))
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SessionHdl: 0x%x, destroying SessionHdl: 0x%x",
                                session->hnsmc_session_handle,
                                f_hnsmc_session[i].hnsmc_session_handle));

                HNSMC_FormListenerCallbackEventPayload(HNSMC_EVENT_SESSION_DESTROYED, session, NULL, &event_pl);

                if (NULL != session->listner_cb)
                {
                    session->listner_cb(session->hnsmc_session_handle, &event_pl);
                }

                HNSMC_FreeSession(session);
                /*TODO Need to verify the break statement*/
                break;
            }
        }
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"end SessionHdl: 0x%x",session->hnsmc_session_handle));
}

void HNSMC_PrintSessions(void)
{
    unsigned int i;
    HNSM_DECLARE_FUNCTION("HNSMC_PrintSessions");

    /* print header */
    HNSM_LOG_INFO( (HNSM_TRACE_INFO_INFO,"--- Display begin---") );

    for (i = 0u; i < HNSMC_MAX_SESSIONS; i++)
    {
        if (f_hnsmc_session[i].hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SessionHdl: 0x[%x], session state 0x[%x], jobtype 0x[%x]"\
                "user tag 0x[%x] content ID[%s]",
                f_hnsmc_session[i].hnsmc_session_handle,
                f_hnsmc_session[i].hnsmc_session_state,
                f_hnsmc_session[i].hnsmc_job_type,
                f_hnsmc_session[i].user_tag,
                f_hnsmc_session[i].content_id));

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"device UDN [%s] CMID:[%d], AVTID:[%d]"\
                "RCS ID[%x] ActionResponce alram 0x[%x] Live alram 0x[%x] ",
                f_hnsmc_session[i].device_UDN,
                f_hnsmc_session[i].hnsmc_CMID,
                f_hnsmc_session[i].hnsmc_AVTransportID,
                f_hnsmc_session[i].hnsmc_RcsID,
                f_hnsmc_session[i].action_responce_timeout_alarm_hdl,
                f_hnsmc_session[i].keep_alive_timeout_alarm_hdl));
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_SetSessionState
*  Description   :Sets the session state
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_SetSessionState(
    _HNSM_IN_ HNSMC_Session *pSession,
    _HNSM_IN_ HNSMC_STATE state)
{
    HNSM_DECLARE_FUNCTION("HNSMC_SetSessionState");

    /* irst check if this type of state transition is allowed */
    if (pSession->hnsmc_session_state == HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"sessionHdl: 0x%x ILLEGAL Transition from: %s(%d) , to %s(%d)",
                                    pSession->hnsmc_session_handle,
                                    HNSMC_lntState2Str(pSession->hnsmc_session_state),pSession->hnsmc_session_state,
                                    HNSMC_lntState2Str(state),state));
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"sessionHdl: 0x%x from: %s(%d) , to %s(%d)",
                                    pSession->hnsmc_session_handle,
                                    HNSMC_lntState2Str(pSession->hnsmc_session_state),pSession->hnsmc_session_state,
                                    HNSMC_lntState2Str(state),state));

        pSession->hnsmc_session_state = state;
    }


    HNSMC_PrintSessions();
}



static void HNSMC_FreeStreamFromHTTPParams(HNSMC_Session* hnsmc_session)
{
    void** tag_to_be_freed = NULL;
    tag_to_be_freed = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params.license_data.license_blob_tag;
    if(tag_to_be_freed != NULL)
    {
        SVM_FreeCMMMemory(tag_to_be_freed);
        hnsmc_session->hnsmc_job_params.stream_from_http_job_params.license_data.license_blob_tag = NULL;
    }

    tag_to_be_freed = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params.license_data.license_id_tag;
    if(tag_to_be_freed != NULL)
    {
        SVM_FreeCMMMemory(tag_to_be_freed);
        hnsmc_session->hnsmc_job_params.stream_from_http_job_params.license_data.license_id_tag = NULL;
    }

    tag_to_be_freed = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params.pmt_data.pmt_mem_tag;
    if(tag_to_be_freed != NULL)
    {
        SVM_FreeCMMMemory(tag_to_be_freed);
        hnsmc_session->hnsmc_job_params.stream_from_http_job_params.pmt_data.pmt_mem_tag = NULL;
    }

    hnsmc_session->hnsmc_job_params.stream_from_http_job_params.mgw_status = HNSM_MGW_STATUS_UNDEF;

    hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.specific.transportState = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
    hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.variable_type = E_HNSM_XML_VariableTypeUndef;
    hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.InstanceID = 0;

    memset_s((void *)&hnsmc_session->hnsmc_job_params.stream_from_http_job_params.ca_drm_status, sizeof(HNSM_CADRM_STATUS), 0x00, sizeof(HNSM_CADRM_STATUS));

    HNSM_Mem_Free(hnsmc_session->hnsmc_job_params.stream_from_http_job_params.eit_pf_data.eit_pf_section_zero);
    HNSM_Mem_Free(hnsmc_session->hnsmc_job_params.stream_from_http_job_params.eit_pf_data.eit_pf_section_one);

}


/* send destroyed notification and free session */
/****************************************************************************
*
*  Function Name:  HNSMC_FreeSession
*  Description   : Free the HNSM Session
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_FreeSession(HNSMC_Session* hnsmc_session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_FreeSession");
    HNSM_LOG_FN_ENTRY();

    /* This is how we identify free slots */
    if(hnsmc_session != NULL)
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                HNSMC_FreeStreamFromHTTPParams(hnsmc_session);
                break;

            default:
                break;
        }
        if (NULL != hnsmc_session->content_id)
        {
            HNSM_Mem_Free(hnsmc_session->content_id);
            hnsmc_session->content_id = NULL;
        }
        if (NULL != hnsmc_session->gateway_content_uri)
        {
            HNSM_Mem_Free(hnsmc_session->gateway_content_uri);
            hnsmc_session->gateway_content_uri = NULL;
        }

        memset(hnsmc_session->device_UDN, 0, HNSM_UPNP_DEVICE_UDN_LEN);
        hnsmc_session->hnsmc_CMID = HNSM_CM_ID_ILLEGAL;
        hnsmc_session->hnsmc_AVTransportID = HNSM_AVT_ID_ILLEGAL;
        hnsmc_session->hnsmc_RcsID = HNSM_RCS_ID_ILLEGAL;
        hnsmc_session->hnsmc_session_handle = HNSM_SESSION_HANDLE_ILLEGAL;
        hnsmc_session->hnsmc_job_type = HNSMC_JOB_UNDEF;
        hnsmc_session->hnsmc_session_state = HNSMC_STATE_UNDEF;
        hnsmc_session->listner_cb = NULL;
        hnsmc_session->user_tag = HNSM_INALID_USER_TAG;
        hnsmc_session->xconn_id = XCONNECTION_INVALID;
        hnsmc_session->xconn_state = HNSM_XCONN_NOT_AVAILABLE;
        HNSMC_Util_CancelAlarm(&hnsmc_session->keep_alive_timeout_alarm_hdl);
        HNSMC_Util_CancelAlarm(&hnsmc_session->action_responce_timeout_alarm_hdl);
        HNSMC_Util_CancelAlarm(&hnsmc_session->get_position_action_responce_timeout_alarm_hdl);
        hnsmc_session->transport_state = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
        memset(&hnsmc_session->ssn_start_params, 0, sizeof(hnsmc_session->ssn_start_params));
    }

}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_DoSessionChangesForStartRequest
*  Description   : Session CHanges done
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_DoSessionChangesForStartRequest(
                                            _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                            _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS* ssn_start_params)
{
    if (hnsmc_session->hnsmc_session_state == HNSMC_STATE_STOPPED)
    {
        hnsmc_session->transport_state = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
    }

    hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed = ssn_start_params->speed;
    hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.position = ssn_start_params->position;
    return HNSM_INT_STATUS_OK;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_InitializeStreamFromHttpSession
*  Description   :Initializes HNSM Session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_InitializeStreamFromHttpSession(
                            _HNSM_IN_ HNSMC_Session *pThis,
                            _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS* ssn_create_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_InitializeStreamFromHttpSession");
    HNSM_LOG_FN_ENTRY();

    if(NULL == (pThis->content_id = (UBYTE *)HNSM_Mem_Alloc(strlen((const char *)ssn_create_params->content_id) + 1)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for content id of size, [%x]", strlen((const char *)ssn_create_params->content_id) + 1));
    }
    else
    {
        /*Assuming content ID as passed from Unified plugin is null terminated*/
        strncpy((char *)pThis->content_id, (const char *)ssn_create_params->content_id, strlen((const char *)ssn_create_params->content_id) + 1);

        memset(pThis->device_UDN, 0, HNSM_UPNP_DEVICE_UDN_LEN);
        pThis->hnsmc_CMID = HNSM_CM_ID_ILLEGAL;
        pThis->hnsmc_AVTransportID = HNSM_AVT_ID_ILLEGAL;
        pThis->hnsmc_RcsID = HNSM_RCS_ID_ILLEGAL;

        pThis->hnsmc_session_handle = ssn_create_params->user_tag;
        pThis->hnsmc_job_type = HNSMC_JOB_STREAM_FROM_HTTP;
        pThis->hnsmc_session_state = HNSMC_STATE_UNDEF;
        pThis->listner_cb = ssn_create_params->listener_cb_func;
        pThis->user_tag = ssn_create_params->user_tag;
        pThis->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed = ssn_create_params->speed;
        pThis->action_responce_timeout_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        pThis->keep_alive_timeout_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        pThis->session_error = HNSMC_SESSION_ERROR_UNDEF;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSM session is created values are contentid:[%s], devUDN[%s], CMID[%x], AVTID[%x]"
            "RCSID[%x], session handle[%x], jobtype[%x], sessio state[%x], user tag[%x]",
            pThis->content_id, pThis->device_UDN, pThis->hnsmc_CMID, pThis->hnsmc_AVTransportID, pThis->hnsmc_RcsID,
            pThis->hnsmc_session_handle, pThis->hnsmc_job_type, pThis->hnsmc_session_state, pThis->user_tag));

        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_FN_EXIT();

    return status;

}

/****************************************************************************
*
*  Function Name:  HNSMC_GetSessionByXconnId
*  Description   :Gets HNSM Session by XconnId
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
HNSMC_Session* HNSMC_GetSessionByXconnId(
                                        _HNSM_IN_ ULONG xconnId)
{
    ULONG indx = 0;

    for (indx = 0u; indx < HNSMC_MAX_SESSIONS; indx++)
    {
        if (f_hnsmc_session[indx].xconn_id == xconnId)
        {
            return &(f_hnsmc_session[indx]);
        }
    }

    return NULL;
}

/****************************************************************************
*
*  Function Name : HNSMC_GetSessionHavingValidCMId
*  Description   : Gets CM Connection ID from any active session so
*                  that it can use it with out calling prepare connection.
*  Parameters    :
*  Returns       : HNSM_Session *
*
*****************************************************************************/
HNSMC_Session* HNSMC_GetSessionHavingValidCMId(void)
{
    ULONG indx = 0;

    for (indx = 0u; indx < HNSMC_MAX_SESSIONS; indx++)
    {
        /* Not checking session state invalidated because, not to take the session when prepare connection is not yet completed */
        if ((f_hnsmc_session[indx].hnsmc_CMID != HNSM_CM_ID_ILLEGAL) &&
            ((f_hnsmc_session[indx].hnsmc_session_state != HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED)&&
            (f_hnsmc_session[indx].hnsmc_session_state != HNSMC_STATE_ERROR)))
        {
            return &(f_hnsmc_session[indx]);
        }
    }

    return NULL;
}


