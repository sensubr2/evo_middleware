/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM request handling file.
*  File Name           : ppm_request.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM request handling file.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* cmcf, for logging */
#include "diag_common.h"
#include "diag_log.h"

/* API includes */
#include "apippm.h"

/* PPM Internal Includes */
#include "ppm_internal.h"
#include "ppm_agents.h"
#include "ppm_event.h"
#include "ppm_log.h"
#include "ppm_task.h"
#include "ppm_util.h"
#include "ppm_param.h"
#include "ppm_request.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static PPM_REQUEST_SESSION f_ppm_request_session[PPM_MAX_REQUEST_SESSIONS];


/******************************************************************************
*  Function Name : PPM_ResetRequests
******************************************************************************/
/*!
*  \brief         Reset all PPM sessions / requests.
*
*  \param[in]     None.
*  \param[out]    none.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_ResetRequests(void)
{
    memset(f_ppm_request_session, 0x00U, PPM_MAX_REQUEST_SESSIONS * (sizeof(PPM_REQUEST_SESSION)));
}


/******************************************************************************
*  Function Name : PPM_CreateRequest
******************************************************************************/
/*!
*  \brief         This call creates a new PPM request, returns a new unique handle.
*
*  \param[in]     client_handle          - Already registered client handle via
*                                          PPM_API_RegisterClient.
*  \param[in]     request_operation_type - Request type ADD / UPDATE/ DELETE.
*  \patam[out]   *request_handle         - Resultant request handle, to be used
*                                          for all request operations associated
*                                          with this request.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_CreateRequest(
                        PPM_API_CLIENT_HANDLE                   client_handle,
                        PPM_API_REQUEST_OPERATION_TYPE          request_operation_type,
                        PPM_API_REQUEST_HANDLE                 *request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t num_client_reqs = 0U;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_CreateRequest"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if ((f_ppm_request_session[l_indx].in_use) &&
            (f_ppm_request_session[l_indx].client_handle == client_handle))
        {
            num_client_reqs++;
        }
    }

    if (PPM_MAX_REQUEST_SESSIONS_PER_CLIENT > num_client_reqs)
    {
        PPM_UTIL_LockMutex();
        for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
        {
            if (!(f_ppm_request_session[l_indx].in_use))
            {
                memset(&f_ppm_request_session[l_indx], 0x00U, sizeof(PPM_REQUEST_SESSION));
                f_ppm_request_session[l_indx].in_use         = true;
                f_ppm_request_session[l_indx].client_handle  = client_handle;
                f_ppm_request_session[l_indx].operation_type = request_operation_type;
                f_ppm_request_session[l_indx].ppm_req_handle = PPM_UTIL_GenerateUniqueHandle();
                int_status = PPM_INT_STATUS_OK;
                break;
            }
        }
        PPM_UTIL_UnlockMutex();
    }
    else
    {
        int_status = PPM_INT_STATUS_RESOURCE_CREATION_FAILED;
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        *request_handle = f_ppm_request_session[l_indx].ppm_req_handle;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_SetParameters
******************************************************************************/
/*!
*  \brief         Set PPM API parameters array, with PPM internal param structure.
*                 PPM_SetParameters will be made multiple times, if same params
*                 are set they will be overriden.
*
*  \param[in]     request_handle - PPM request handle.
*  \param[in]     no_of_params   - Number of params set by PPM client.
*  \param[in]     params         - PPM API params as array of size no_of_params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_SetParameters(PPM_API_REQUEST_HANDLE         request_handle,
                                 uint32_t                       no_of_params,
                                 PPM_API_PARAMETER             *params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_SetParameters"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if ((f_ppm_request_session[l_indx].in_use) &&
            (f_ppm_request_session[l_indx].ppm_req_handle == request_handle))
        {
            break;
        }
    }

    if (PPM_MAX_REQUEST_SESSIONS > l_indx)
    {
        int_status =
            PPM_PARAM_LIST_CopyParams(f_ppm_request_session[l_indx].operation_type,
                                      params, no_of_params,
                                      &(f_ppm_request_session[l_indx].int_param_list));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_ExecuteRequest
******************************************************************************/
/*!
*  \brief         Following steps to to be done to execute the request.
*                 1) User has to create the request using #PPM_INT_CreateRequest
*                 2) Set All the parameters needed to execute the request using
*                    #PPM_SetParameters.
*                 3) Execute the request using this interface.
*
*  \param[in]     request_handle - request handle got during PPM_INT_CreateRequest()
*  \param[in]     user_tag - user tag which will be given back in the execution
*                            response listener.
*  \param[in]     exe_listener - execution response listener which will be called
*                                by PPM once execution is done.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_ExecuteRequest(
                            PPM_API_REQUEST_HANDLE              request_handle,
                            PPM_API_USER_TAG                   *user_tag,
                            PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener)
{
    PPM_EXECUTE_REQUEST_PAYLOAD request_payload = { 0 };
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    request_payload.request_handle = request_handle;
    request_payload.user_tag       = user_tag;
    request_payload.exe_listener   = exe_listener;

    int_status =
        PPM_PostEventToPPMTask(PPM_EVENT_EXECUTE_REQUEST,
                               (const void *) &request_payload,
                               sizeof(PPM_EXECUTE_REQUEST_PAYLOAD));

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}


/******************************************************************************
*  Function Name : PPM_ExecuteRequestHandler
******************************************************************************/
/*!
*  \brief         This function executes PPM request in PPM context, handler
*                 for PPM event - PPM_EVENT_EXECUTE_REQUEST
*
*  \param[in]     payload        - payload for event PPM_EVENT_EXECUTE_REQUEST.
*  \param[in]     payload_length - payload length.
*
*  \return        None
*
******************************************************************************/
void PPM_ExecuteRequestHandler(void*       payload,
                               uint32_t    payload_length)
{
    PPM_EXECUTE_REQUEST_PAYLOAD *req_payload =
        (PPM_EXECUTE_REQUEST_PAYLOAD *) payload;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *session = NULL;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_ExecuteRequestHandler"));
    PPM_LOG_FN_ENTRY();

    /* get request session */
    for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if ((f_ppm_request_session[l_indx].ppm_req_handle ==
             req_payload->request_handle)
            && (f_ppm_request_session[l_indx].in_use))
        {
            session = &f_ppm_request_session[l_indx];
            break;
        }
    }

    if (NULL != session)
    {
        session->user_tag = req_payload->user_tag;
        session->exe_listener = req_payload->exe_listener;

        /* 01. Run param checks, and some param mods */
        if (PPM_INT_STATUS_OK !=
            (int_status = PPM_UTIL_RunExecPrerequisits(session->int_param_list)))
        {
            PPM_LOG_ERROR(("Error with PPM params int_status = [%d]",
                           int_status));
        }
        /* 02. Get Targets / Agents involved in the request */
        else if (PPM_INT_STATUS_OK !=
                 (int_status = PPM_Agent_GetAgentMask(session->int_param_list,
                                                      &(session->agent_request_mask))))
        {
            PPM_LOG_ERROR(("Error retrieving agent mask int_status = [%d]",
                           int_status));
        }
        else
        {
            PPM_LOG_INFO(("Start EXECUTION agent_mask = 0x%X",
                          session->agent_request_mask));

            /* 03. Execute request */
            (void) PPM_Agent_ExecuteRequest(session->agent_request_mask,
                                            req_payload->request_handle);
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            /* If request could not be executed because of some failure in
               param check / error in retrieving agent masks, post railure
               response */
            PPM_Agent_RequestExecResponse(session->ppm_req_handle,
                                          PPM_AGENT_ERROR_MASK,
                                          PPM_INT_STATUS_NOT_OK,
                                          NULL);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
}

/******************************************************************************
*  Function Name : PPM_DestroyRequest
******************************************************************************/
/*!
*  \brief         1) Destroys created/executed request.
*                 2) Client can not destroy the request During the execution
*                 3) Releases all the resources associated with the
*                    request_handle internally by PPM.
*                 4) Destroying the request_handle will not do anything with
*                    conflict handle.
*
*  \param[in]     request_handle - request handle which client got in
*                                  #PPM_API_CreateRequest
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if ((f_ppm_request_session[l_indx].in_use) &&
            (f_ppm_request_session[l_indx].ppm_req_handle == request_handle))
        {
            break;
        }
    }

    if (PPM_MAX_REQUEST_SESSIONS > l_indx)
    {
        int_status = PPM_INT_STATUS_OK;

        /* If request execution has already started, and response is not received from all agents */
        if ((true == f_ppm_request_session[l_indx].execute_started) &&
             (f_ppm_request_session[l_indx].agent_request_mask !=
                    f_ppm_request_session[l_indx].agent_response_mask) &&
                (f_ppm_request_session[l_indx].agent_response_mask != PPM_AGENT_ERROR_MASK))
        {
            PPM_LOG_INFO(("request_handle = [0x%X] is in progress, req_mask = [0x%X], resp_mask = [0x%X]",
                          f_ppm_request_session[l_indx].ppm_req_handle,
                          f_ppm_request_session[l_indx].agent_request_mask,
                          f_ppm_request_session[l_indx].agent_response_mask));

            int_status = PPM_INT_STATUS_NOT_ALLOWED_DURING_EXECUTION;
        }
        else
        {
            PPM_LOG_INFO(("agent_mask = 0x%X", f_ppm_request_session[l_indx].agent_request_mask));

            if (true == f_ppm_request_session[l_indx].execute_started)
            {
                int_status =
                    PPM_Agent_DestroyRequest(f_ppm_request_session[l_indx].agent_request_mask,
                                             request_handle);
            }

            if ((PPM_INT_STATUS_OK == int_status) &&
                (NULL != f_ppm_request_session[l_indx].int_param_list))
            {
                int_status =
                    PPM_PARAM_LIST_Destroy(f_ppm_request_session[l_indx].int_param_list);

                f_ppm_request_session[l_indx].int_param_list = NULL;
            }

            if (PPM_INT_STATUS_OK == int_status)
            {
                PPM_UTIL_LockMutex();
                memset(&f_ppm_request_session[l_indx], 0x00U,
                       sizeof(PPM_REQUEST_SESSION));
                f_ppm_request_session[l_indx].in_use = false;
                PPM_UTIL_UnlockMutex();
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_GetRequestSession
******************************************************************************/
/*!
*  \brief         Get request session given the request handle.
*
*  \param[in]     request_handle  - request handle which client got in
*                                   #PPM_API_CreateRequest
*  \param[out]    request_session - request session corresponding to request
*                                   handle
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_GetRequestSession(PPM_API_REQUEST_HANDLE request_handle,
                                     PPM_REQUEST_SESSION  **request_session)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_GetRequestSession"));
    PPM_LOG_FN_ENTRY();

    *request_session = NULL;

    if(PPM_API_INVALID_HANDLE != request_handle)
    {
        for (l_indx = 0U; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
        {
            if ((f_ppm_request_session[l_indx].in_use) &&
                (f_ppm_request_session[l_indx].ppm_req_handle == request_handle))
            {
                break;
            }
        }

        if (PPM_MAX_REQUEST_SESSIONS > l_indx)
        {
            int_status = PPM_INT_STATUS_OK;
            *request_session = &f_ppm_request_session[l_indx];
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_GetOperationType
******************************************************************************/
/*!
*  \brief         Get request type / operation type given the request handle.
*
*  \param[in]     request_handle  - request handle which client got in
*                                   #PPM_API_CreateRequest
*  \param[out]    operation_type  - operation type corresponding to request
*                                   handle
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_GetOperationType(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_REQUEST_OPERATION_TYPE *operation_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;

    PPM_DECLARE_FUNCTION(("PPM_GetRequestSession"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == operation_type) || (request_handle == PPM_API_INVALID_HANDLE))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Invalid args"));
    }
    else
    {
        int_status = PPM_GetRequestSession(request_handle, &request_session);

        if (int_status == PPM_INT_STATUS_OK)
        {
            *operation_type = request_session->operation_type;
            PPM_LOG_INFO(("request_handle = [%d], operation_type = [%d]",
                          request_handle, *operation_type));
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_GetRequestParams
******************************************************************************/
/*!
*  \brief         Get request params given the request handle.
*
*  \param[in]     request_handle  - request handle which client got in
*                                   #PPM_API_CreateRequest
*  \param[in]     param_index     - For requests with single param set pass 0.
*                                   For multi request pass actual index of param list.
*  \param[out]    int_params      - PPM internal structure containing all params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_GetRequestParams(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        param_index,
                                PPM_INT_PARAMS                **int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;
    PPM_INT_PARAM_LIST *param_list = NULL;

    PPM_DECLARE_FUNCTION(("PPM_GetRequestParams"));
    PPM_LOG_FN_ENTRY();

    do {
        if (NULL == int_params)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid args"));
            break;
        }

        if (PPM_INT_STATUS_OK !=
            PPM_GetRequestSession(request_handle, &request_session))
        {
            PPM_LOG_ERROR(("Failed to get req session for request_handle = [%d]",
                           request_handle));
            break;
        }

        param_list = request_session->int_param_list;

        while (NULL != param_list)
        {
            if (param_index == param_list->item_id)
            {
               *int_params = param_list->int_params;
                PPM_LOG_INFO(("Got valid param node"));
                int_status = PPM_INT_STATUS_OK;
                break;
            }
            param_list = param_list->next;
        }

    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

