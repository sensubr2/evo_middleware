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
#include "hnsm_clnt_cm.h"
#include "hnsm_clnt_session.h"
#define IS_COMMAND_TYPE_VALID(cmd_type) (((cmd_type > HNSMC_COMMAND_UNDEF) && (cmd_type < HNSMC_COMMAND_LAST)) ? TRUE: FALSE)
/*done*/
/*todo: MAKE SURE SESSION GETS DESTROYED; and also all dynamically allocated memroy is destroyed*/
/****************************************************************************
*
*  Function Name:  XMW_HNSMC_SessionCreate
*  Description   : Triggers Creation of HNSM Session
*  Parameters    :
*  Returns       : HNSM_STATUS
*
*****************************************************************************/
HNSM_STATUS XMW_HNSMC_SessionCreate(
                                        _HNSM_IN_  HNSMC_SSN_CREATE_PARAMS* session_params,
                                        _HNSM_OUT_ HNSMC_SESSION_HANDLE*    hnsmc_clnt_ssn_handle)
{

    HNSM_STATUS  status = HNSM_STATUS_ERROR;
    HNSMC_Session *new_session = NULL;

    HNSM_DECLARE_FUNCTION("XMW_HNSMC_SessionCreate");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"job type[%x]", session_params->job_type));

    HNSMC_PrintSessions();

    if ((NULL != session_params) && (NULL != hnsmc_clnt_ssn_handle))
    {
        if( HNSM_INT_STATUS_OK != HNSMC_PerformCreateParamsValidation(session_params))
        {
            status = HNSM_STATUS_PARAMETER_ERROR;
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"session create  request paramter error "));

        }
        else if(HNSM_INT_STATUS_OK != HNSMC_AllocateSession(session_params, &new_session))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMC_AllocateSession failure "));
        }
        else if(HNSM_INT_STATUS_OK != HNSMC_SessionCreateRequest(session_params, new_session))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMC_SessionCreateRequest failure "));
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session handle [%x] ", new_session->hnsmc_session_handle));
            *hnsmc_clnt_ssn_handle = new_session->hnsmc_session_handle;
            status = HNSM_STATUS_SUCCESS;
        }

        HNSM_LOG_FN_EXIT();
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"PARAMETER PASSED IS NULL"));
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"Session create return status[%x]", status));
    return status;
}

/*Done*/
/****************************************************************************
*
*  Function Name:  XMW_HNSMC_SessionDestroy
*  Description   :Triggers destruction of HNSM Session
*  Parameters    :
*  Returns       : HNSM_STATUS
*
*****************************************************************************/
HNSM_STATUS XMW_HNSMC_SessionDestroy(
                _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle)
{
    HNSM_STATUS  status = HNSM_STATUS_UNDEF;

    HNSM_DECLARE_FUNCTION("XMW_HNSMC_SessionDestroy");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"hnsmc_session_handle = 0x[%x]",  hnsmc_session_handle));

   HNSMC_PrintSessions();

    if(HNSM_INT_STATUS_OK != HNSMC_SessionDestroyRequest(hnsmc_session_handle))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMC_SessionDestroyRequest failure "));
        status = HNSM_STATUS_ERROR;
    }
    else
    {
        status = HNSM_STATUS_SUCCESS;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    HNSM_LOG_FN_EXIT();

    return status;
}

/*Done*/
/****************************************************************************
*
*  Function Name:  XMW_HNSMC_SessionStop
*  Description   : Triggers stopping of HNSM Session
*  Parameters    :
*  Returns       : HNSM_STATUS
*
*****************************************************************************/
HNSM_STATUS XMW_HNSMC_SessionStop(
                _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle)

{
    HNSM_STATUS status = HNSM_STATUS_UNDEF;

    HNSM_DECLARE_FUNCTION("XMW_HNSMC_SessionStop");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"hnsmc_session_handle = 0x[%x]",  hnsmc_session_handle));

    HNSMC_PrintSessions();

    if(HNSM_INT_STATUS_OK != HNSMC_SessionStopRequest(hnsmc_session_handle))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMC_SessionStopRequest failure "));
        status = HNSM_STATUS_ERROR;
    }
    else
    {
        status = HNSM_STATUS_SUCCESS;
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    HNSM_LOG_FN_EXIT();

    return status;

}



/*******************************************************************************
 *
 *  Function Name : XMW_HNSMC_SessionStart
 *  Description      :Triggers start of HNSM Session
 *
 *  Parameters    :
 *  Returns          :
 *
 *
 ******************************************************************************/
HNSM_STATUS XMW_HNSMC_SessionStart(
                _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                _HNSM_IN_ HNSMC_SSN_START_PARAMS* ssn_start_params)

{
	HNSM_STATUS  status = HNSM_STATUS_ERROR;

	HNSM_DECLARE_FUNCTION("XMW_HNSMC_SessionStart");
	HNSM_LOG_FN_ENTRY();

	HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"hnsmc_session_handle = 0x[%x]",  hnsmc_session_handle));

	HNSMC_PrintSessions();

	/*Perform validation of input params*/
	if( HNSM_INT_STATUS_OK != HNSMC_PerformStartParamsValidation(ssn_start_params))
	{
	    status = HNSM_STATUS_PARAMETER_ERROR;
	    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"session start  request paramter error "));
	}

	/* Post to HNSM to service the request */
	else if(HNSM_INT_STATUS_OK != HNSMC_SessionStartRequest(hnsmc_session_handle, ssn_start_params))
	{
	    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"session start request failed for hnsmc_session_handle[%x]", hnsmc_session_handle));
	}
	else
	{
	    status = HNSM_STATUS_SUCCESS;
	}

	HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

	HNSM_LOG_FN_EXIT();

	return status;
}


HNSM_STATUS XMW_HNSMC_SetSessionParams(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                            _HNSM_IN_ XULONG no_of_params,
                            _HNSM_IN_ HNSMC_PARAMETER* hnsmc_params)

{
    HNSM_STATUS  status = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION("XMW_HNSMC_SetSessionParams");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"hnsmc_session_handle = 0x[%x], no_of_params[%x]",
        hnsmc_session_handle,
        no_of_params));

    HNSMC_PrintSessions();

    /*Perform validation of input params*/
    if( HNSM_INT_STATUS_OK != HNSMC_PerformSetParamsValidation(no_of_params, hnsmc_params))
    {
        status = HNSM_STATUS_PARAMETER_ERROR;
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"session set paramters error "));
    }
    /*Perform session request with input params*/
    else if( HNSM_INT_STATUS_OK != HNSMC_SessionSetParamRequest(hnsmc_session_handle, no_of_params, hnsmc_params))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"session set params request failed for hnsmc_session_handle[%x]",
            hnsmc_session_handle));
    }
    return status;
}
 HNSM_STATUS XMW_HNSMC_SessionExecuteCommand(_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                                              _HNSM_IN_ HNSMC_COMMAND_TYPE cmd_type)
{
    HNSM_STATUS  status = HNSM_STATUS_ERROR;
    HNSM_DECLARE_FUNCTION("XMW_HNSMC_SessionExecuteCommand");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"hnsmc_session_handle = 0x[%x], cmd_type[%x]",
        hnsmc_session_handle,
        cmd_type));
    HNSMC_PrintSessions();
    if (IS_COMMAND_TYPE_VALID(cmd_type) == FALSE)
    {
        status = HNSM_STATUS_PARAMETER_ERROR;
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Execute cammonds paramters error "));
    }
    else if (HNSM_INT_STATUS_OK != HNSMC_SessionExecuteCommandRequest(hnsmc_session_handle, cmd_type))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Execute cammonds request failed for hnsmc_session_handle[%x]",
            hnsmc_session_handle));
    }
    else
    {
        status = HNSM_STATUS_SUCCESS;
    }

    HNSM_LOG_FN_EXIT();

    return status;

}

/*This API shall be removed once proper refactoring is done for connection ID clean up, call from AppEngine also need to be removed*/
void XMW_HNSMC_ClearConnectionID(void)
{
    HNSMC_CONNECTION_ID connection_id;

    connection_id.AVTransportID = HNSM_AVT_ID_ILLEGAL;
    connection_id.ConnectionID = HNSM_CM_ID_ILLEGAL;
    connection_id.RcsID = HNSM_RCS_ID_ILLEGAL;
    HNSMC_SetConnectionID(connection_id, FALSE);
}

