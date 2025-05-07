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
#include "apicagen.h"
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
#include "hnsm_clnt_cm.h"
#include "hnsm_clnt_util.h"

static HNSMC_CONNECTION_ID f_hnsmc_connection_id = {0};
static BOOLEAN  f_connection_valid = FALSE;
static void HNSMC_ProcessPrepareForConnectionUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessPrepareForConnectionUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessConnectionCompleteUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_ProcessConnectionCompleteUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);



/****************************************************************************
*
*  Function Name:  HNSMC_ProcessPrepareForConnectionResults
*  Description   :Process Prepare for Connection Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ProcessPrepareForConnectionResults(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session)
{

	HNSM_DECLARE_FUNCTION("HNSMC_ProcessPrepareForConnectionResults");

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcessPrepareForConnectionUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessPrepareForConnectionUPNPSuccess(payload, session);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessConnectionCompleteResults
*  Description   :Process Connection Complete Results
*  Parameters    :
*  Returns       :None
*
*****************************************************************************/
void HNSMC_ProcessConnectionCompleteResults(
                                            _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                            _HNSM_IN_ HNSMC_Session *session)
{
    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcessConnectionCompleteUPNPError(payload, session);
    }
    else
    {
        HNSMC_ProcessConnectionCompleteUPNPSuccess(payload, session);
    }
}


/****************************************************************************
*
*  Function Name:  HNSMC_ProcessPrepareForConnectionUPNPError
*  Description   :Process Prepare for COnnection Error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessPrepareForConnectionUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessPrepareForConnectionUPNPError");

    HNSMC_HandleSSMError(payload->error_code, session);

}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessPrepareForConnectionUPNPSuccess
*  Description   :Process Prepare For Connection Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessPrepareForConnectionUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                        _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessPrepareForConnectionUPNPSuccess");
    HNSM_LOG_FN_ENTRY();

    if (session->hnsmc_session_state == HNSMC_STATE_CREATING_PREPARE_FOR_CONNECTION_CALLED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                        HNSM_XML_ActionType_CM_PrepareForConnection,
                                                        payload->action_result,
                                                        &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document failure"));
        }
        else
        {
            /*Below is currently written to undertake action of set next transport URI as a result
            of receiving prepareconneciton results; the action to be taken can be changed by introducing a
            job tpe check later on;*/

            session->hnsmc_CMID = action_result.params.cm_prepare_res.ConnectionID;
            session->hnsmc_AVTransportID = action_result.params.cm_prepare_res.AVTransportID;
            session->hnsmc_RcsID = action_result.params.cm_prepare_res.RcsID;

            f_hnsmc_connection_id.AVTransportID = action_result.params.cm_prepare_res.AVTransportID;
            f_hnsmc_connection_id.ConnectionID = action_result.params.cm_prepare_res.ConnectionID;
            f_hnsmc_connection_id.RcsID = action_result.params.cm_prepare_res.RcsID;

            f_connection_valid = TRUE;

            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 3", "Received PrepareForConnection response from MGW CM ID %u", session->hnsmc_CMID));

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Session is updated with CM:PrepareforConenciton results: cmid[%x] avtid[%x] rcsid[%x]",
                session->hnsmc_CMID,
                session->hnsmc_AVTransportID,
                session->hnsmc_RcsID));

            /* Invoke Action: SetNextAVTransportURI */
            if(HNSM_INT_STATUS_OK != HNSMC_PerformSetURIAction(session, TRUE))
            {
                HNSMC_DestroySession(NULL, session);
            }
            else
            {
                HNSMC_SetSessionState(session, HNSMC_STATE_CREATING_SETNEXTURI_CALLED);
            }
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"CM:PrepareforConenciton results received in IMporper stte: [%x]",
            session->hnsmc_session_state));
    }

    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessConnectionCompleteUPNPError
*  Description   :Process COnnection Complete Error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessConnectionCompleteUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessConnectionCompleteUPNPError");

    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Process  ConnectionComplete UPNP Error Occured"));
    HNSMC_HandleSSMError(payload->error_code, session);

    if (session->hnsmc_session_state == HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SetAVTransportURI got error code: %d, ret_status %x",
            payload->error_code,
            payload->ret_status));

        HNSMC_DestroyAllSessionsWithCMid(session, payload->error_code);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessConnectionCompleteUPNPSuccess
*  Description   :Process Connection Complete Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessConnectionCompleteUPNPSuccess(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessConnectionCompleteUPNPSuccess");

    if (session->hnsmc_session_state == HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED)
    {
        if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                HNSM_XML_ActionType_CM_ConnectionComplete,
                                                payload->action_result,
                                                &action_result))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the result document of AVT:SetTransportURi failure"));
        }
        else
        {
            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 11", "Received ConnectionComplete response from MGW CM ID %u", session->hnsmc_CMID));

            HNSMC_DestroyAllSessionsWithCMid(session, SYSTEM_EXCEPTION_TYPE_UNDEF);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not proper to acceopt comnnection complete results: session state[%x]",
            session->hnsmc_session_state));
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_PerformPrepareForConnectionAction
*  Description   :Perform Prepare for COnnection Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS  HNSMC_PerformPrepareForConnectionAction(
                                            _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_XML_Action action;
    USHORT device_id_len = HNSM_DEVICE_ID_LEN;
    UBYTE device_id[HNSM_DEVICE_ID_LEN] = {0};
    HNSM_INT_STATUS  hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformPrepareForConnectionAction");
    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    do
    {
        /* Invoke Action: PrepareForConnection */
        action.action_type = HNSM_XML_ActionType_CM_PrepareForConnection;

        /*No need of keeping cookie and instance ID*/
        /*Paramters corresponding to action*/

        /*TODO: check what should be the format for protocol info*/
        action.params.cm_prepare.remoteProtocolInfo = (UBYTE *)HNSM_CLNT_REMOTE_PROTOCOL_INFO;

        /*Fill device id from verifer */

        if (GCA_OK != APIDRMGetDRMDeviceId(device_id, &device_id_len))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"APIDRMGetDRMDeviceId FAILURE"));
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"CM:Prepare for conneciton device id %s", device_id));

        strncpy((char *)action.params.cm_prepare.PeerConnectionManager,(const char *)device_id, HNSM_DEVICE_ID_LEN);

        action.params.cm_prepare.PeerConnectionID = HNSM_INVALID_PEER_CONNECTION_ID;
        action.params.cm_prepare.Direction = (UBYTE *)HNSM_XML_PREPARE_FOR_CONN_DIRECTION_OUTPUT;

        hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action);
    }while(0);

    if (hnsm_status != HNSM_INT_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"CM:Prepare for conneciton aciton FAILURE"));

        HNSMC_HandlePerformActionFailure(HNSM_XML_ActionType_CM_PrepareForConnection, hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 2", "Sent PrepareForConnection request to MGW"));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"CM:Prepare for conneciton aciton invoked successfully"));
    }

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_PerformCMConnectionCompleteAction
*  Description   : Perform CM Connection Complete Actions
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
 HNSM_INT_STATUS HNSMC_PerformCMConnectionCompleteAction(
                                                    _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_XML_Action action;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformCMConnectionCompleteAction");

    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    /* Invoke Action: PrepareForConnection */
    action.action_type = HNSM_XML_ActionType_CM_ConnectionComplete;
    action.params.cm_comp.ConnectionID = hnsmc_session->hnsmc_CMID;

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_Util_InvokeAction(hnsmc_session, &action)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Invoking CM:ConnectionmComplete failure"));

        HNSMC_HandleInternalError(hnsmc_session);
    }
    else
    {
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED);
    }

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 10", "Sent ConnectionComplete request to MGW CM ID %u", hnsmc_session->hnsmc_CMID));

    return hnsm_status;
}


HNSM_INT_STATUS HNSMC_GetConnectionID(_HNSM_OUT_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    if(f_connection_valid == TRUE)
    {
        hnsm_status = HNSM_INT_STATUS_OK;
        hnsmc_session->hnsmc_CMID = f_hnsmc_connection_id.ConnectionID;
        hnsmc_session->hnsmc_AVTransportID = f_hnsmc_connection_id.AVTransportID;
        hnsmc_session->hnsmc_RcsID = f_hnsmc_connection_id.RcsID;
    }

    return hnsm_status;
}

void HNSMC_SetConnectionID(HNSMC_CONNECTION_ID connection_id, BOOLEAN connection_valid)
{
    f_hnsmc_connection_id.AVTransportID = connection_id.AVTransportID;
    f_hnsmc_connection_id.ConnectionID = connection_id.ConnectionID;
    f_hnsmc_connection_id.RcsID = connection_id.RcsID;
    f_connection_valid = connection_valid;
}

