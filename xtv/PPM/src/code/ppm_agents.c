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
*  Project Name        : PPM
*  Task/Module Name    : PPS Agent Implementation
*  File Name           : ppm_agents.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of Agent.
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apippm.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_task.h"
#include "ppm_event.h"
#include "ppm_agents.h"
#include "ppm_local_agent.h"
#include "ppm_conflict.h"
#include "ppm_log.h"
#ifdef ENABLE_NPVR_SUPPORT
#include "ppm_npvr_agent.h"
#endif /* ENABLE_NPVR_SUPPORT */

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define IS_VALID_AGENT_MASK(mask)           \
            (mask & (PPM_AGENT_LOCAL_MASK | PPM_AGENT_NPVR_MASK | PPM_AGENT_MRDVR_MASK))

/*-------------------------------S T A T I C---------------------------------*/
static PPM_INT_STATUS ValidateAgent(PPM_AGENT_MASK agent_mask);

static PPM_INT_STATUS PPM_Agent_INT_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle);

PPM_AGENT_BASE_INTERFACE_HANDLER_INFO f_ppm_agent_interface_handler_info[] =
                            {
                                { PPM_AGENT_LOCAL_MASK,     {NULL}},
                                { PPM_AGENT_NPVR_MASK,      {NULL}},
                                { PPM_AGENT_MRDVR_MASK,     {NULL}}
                            };

/******************************************************************************
*  Function Name : PPM_RegisterEventBaseHandlers
******************************************************************************/
/*!
*  \brief         All PPM agents (LOCAL / NPVR / MRDVR) need to register
*                 interfaces. Interfaces to execute, and destroy request.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_RegisterBaseInterfaces(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_AGENT_BASE_INTERFACES      *agent_functions)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_Agent_RegisterBaseInterfaces"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((agent_mask < PPM_AGENT_LOCAL_MASK)
            || (agent_mask > PPM_AGENT_MRDVR_MASK)
            || (NULL == agent_functions))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("INVALID Params"));
            break;
        }

        for (indx = 0; indx < NELEMENTS(f_ppm_agent_interface_handler_info); indx++)
        {
            if (f_ppm_agent_interface_handler_info[indx].agent_mask == agent_mask)
            {
                f_ppm_agent_interface_handler_info[indx].agent_if.execute_request =
                                    agent_functions->execute_request;

                f_ppm_agent_interface_handler_info[indx].agent_if.destroy_request =
                                    agent_functions->destroy_request;

                f_ppm_agent_interface_handler_info[indx].agent_if.sec_expiry =
                                    agent_functions->sec_expiry;

                int_status = PPM_INT_STATUS_OK;
                break;
            }
        }
    } while (0);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* Function Definitions */
/******************************************************************************
*  Function Name : PPM_InitialiseAgents
******************************************************************************/
/*!
*  \brief         Initialse all available PPM agents.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_InitialiseAgents(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_InitialiseAgents"));
    PPM_LOG_FN_ENTRY();

    do
    {
        int_status = PPM_LocalAgent_Initialise();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Local Agent initialize failed"));
            break;
        }

#ifdef ENABLE_NPVR_SUPPORT
        int_status = PPM_nPVRAgentInitialise();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("nPVR Agent initialize failed"));
            break;
        }
#endif /* ENABLE_NPVR_SUPPORT */

#if 0
        int_status = PPM_MrdvrAgentInitialise();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Reset clients failed"));
            break;
        }
#endif
    } while(false);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_TerminateAgents
******************************************************************************/
/*!
*  \brief         Terminate all available PPM agents, that were already
*                 initialized.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_TerminateAgents(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_TerminateAgents"));
    PPM_LOG_FN_ENTRY();

    do
    {
        int_status = PPM_LocalAgent_Terminate();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Local Agent terminate failed"));
            break;
        }

#ifdef ENABLE_NPVR_SUPPORT
        int_status = PPM_nPVRAgentTerminate();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("nPVR Agent terminate failed"));
            break;
        }
#endif /* ENABLE_NPVR_SUPPORT */

#if 0
        int_status = PPM_MrdvrAgentTerminate();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Reset clients failed"));
            break;
        }
#endif
    } while(false);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_Agent_ExecuteRequest
******************************************************************************/
/*!
*  \brief         PPM high level agent execute request. It's job is to check
*                 if conflict check is required(for booking and update use case).
*                 If required, check for booking conflcit with URCM. If conflict
*                 check is not required, delegate execute request to an already
*                 registered agent (LOCAL / NPVR / MRDVR)
*                 depending on agent_mask. If there are multiple masks set,
*                 execute request with each agent one after another.
*
*  \param[in]     agent_mask     - target mask associated with the request.
*  \param[out]    request_handle - request handle from PPM_API_CreateRequest.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_ExecuteRequest(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_API_REQUEST_HANDLE          request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;
    bool triggered = false;

    PPM_DECLARE_FUNCTION(("PPM_Agent_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((PPM_API_INVALID_HANDLE == request_handle) ||
            (!IS_VALID_AGENT_MASK(agent_mask)))
        {
            PPM_LOG_ERROR(("INVALID Params"));
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if (PPM_INT_STATUS_OK !=
             PPM_GetRequestSession(request_handle,&request_session))
        {
            PPM_LOG_ERROR(("Unable to get request session"));
            break;
        }

        /* MARK request execute has started, anymore destroy has to be
           called only after request execution is complete */
        request_session->execute_started = true;

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        if (PPM_AGENT_LOCAL_MASK == agent_mask)
        {
            if (PPM_INT_STATUS_OK !=
                PPM_Conflict_ValidateAndTriggerConflictCheck(request_handle, &triggered))
            {
                break;
            }
        }
#endif

        if (true == triggered)
        {
            int_status = PPM_INT_STATUS_OK;
            break;
        }

        int_status = PPM_Agent_INT_ExecuteRequest(request_handle);

    } while (0);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_Agent_ExecuteRequestPostConflictCheck
******************************************************************************/
/*!
*  \brief         Execute the request post conflict check. For booking/update
*                 usecase, if URCM check conflict API is called, then an event
*                 is posted to PPM task. The same event is processed here,
*                 whether to go ahead with booking/update if there is no
*                 conflict, else notify application that conflict exists.
*
*  \param[in]     payload -Payload associated with the event
*  \param[in]     payload_length     - Length of the payload
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_ExecuteRequestPostConflictCheck(
                                        void*       payload,
                                        uint32_t    payload_length)
{
    PPM_CONFLCIT_DATA *conflict_payload = NULL;

    if (NULL != payload)
    {
        conflict_payload = (PPM_CONFLCIT_DATA*)payload;

        if (false == conflict_payload->conflict_exists)
        {
            PPM_Agent_INT_ExecuteRequest(conflict_payload->request_handle);
        }
        else
        {
            PPM_Agent_RequestExecResponse(
                            conflict_payload->request_handle,
                            conflict_payload->ppm_agent_mask,
                            PPM_INT_STATUS_RESOURCE_CONFLICT,
                            &(conflict_payload->extra_info));
        }
    }

    return PPM_INT_STATUS_OK;
}

/******************************************************************************
*  Function Name : ValidateAgent
******************************************************************************/
/*!
*  \brief         Validate if agent set in agent_mask is initialized and is
*                 already registered with PPM.
*
*  \param[in]     agent_mask     - target mask for which agents registeration
*                                  has to be validated.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS ValidateAgent(PPM_AGENT_MASK agent_mask)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("ValidateAgent"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0; l_indx < NELEMENTS(f_ppm_agent_interface_handler_info);
         l_indx++)
    {
        /* Execute request interface should not be NULL for target */
        if ((f_ppm_agent_interface_handler_info[l_indx].agent_mask == agent_mask)
            && (NULL != f_ppm_agent_interface_handler_info[l_indx].agent_if.execute_request))
        {
            int_status = PPM_INT_STATUS_OK;
            break;
        }
    }

    PPM_LOG_RETURN(("agent_mask = 0x%X, status = [%d]", agent_mask,
                    int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_Agent_GetAgentMask
******************************************************************************/
/*!
*  \brief         Given the PPM param list, get all the targets /agents
*                 involved as mask.
*
*  \param[in]     int_param_list - List of PPM param sets set by PPM client
*                                  for request.
*  \param[out]    agent_mask     - all the targets /agents involved as mask.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_GetAgentMask(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                void                           *agent_mask)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_INT_PARAM_LIST *temp_param_list = int_param_list;
    PPM_AGENT_MASK *mask = (PPM_AGENT_MASK *) agent_mask;

    PPM_DECLARE_FUNCTION(("PPM_Agent_GetAgentMask"));
    PPM_LOG_FN_ENTRY();

    while (temp_param_list != NULL)
    {
        if (NULL == temp_param_list->int_params)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        switch (temp_param_list->int_params->target_type)
        {
         case PPM_API_TARGET_TYPE_LOCAL_PVR:
            *mask |= PPM_AGENT_LOCAL_MASK;
            int_status |= ValidateAgent(PPM_AGENT_LOCAL_MASK);
            break;
         case PPM_API_TARGET_TYPE_NPVR:
            *mask |= PPM_AGENT_NPVR_MASK;
            int_status |= ValidateAgent(PPM_AGENT_NPVR_MASK);
            break;
         case PPM_API_TARGET_TYPE_HOMENETWORK_PVR:
            *mask |= PPM_AGENT_MRDVR_MASK;
            int_status |= ValidateAgent(PPM_AGENT_MRDVR_MASK);
            break;
         default:
            int_status |= PPM_INT_STATUS_NOT_OK;
            break;
        }

        temp_param_list = temp_param_list->next;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_Agent_RequestExecResponse
******************************************************************************/
/*!
*  \brief         Notify request exec status (response) to PPM level agent.
*
*  \param[in]     request_handle - Request handle for which response is being
*                                  notified
*  \param[in]     agent_mask     - Mask repsesenting agent, that has notified
*                                  response
*  \param[in]     int_status     - Status of the response
*  \param[out]    extra_info     - Destination content identifier
*
*  \return        None / void
*
******************************************************************************/
void PPM_Agent_RequestExecResponse(PPM_API_REQUEST_HANDLE     request_handle,
                                   PPM_AGENT_MASK             agent_mask,
                                   PPM_INT_STATUS             int_status,
                                   PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *session = NULL;

    PPM_DECLARE_FUNCTION(("PPM_Agent_RequestExecResponse"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("request_handle = 0x%X, agent_mask= 0x%X, status = [%d]",
                  request_handle, agent_mask, int_status));

    PPM_GetRequestSession(request_handle, &session);

    if (NULL != session)
    {
        if (PPM_INT_STATUS_RESOURCE_CONFLICT == int_status)
        {
            session->agent_response_mask = agent_mask;
            session->int_status =
                PPM_INT_STATUS_RESOURCE_CONFLICT;
        }
        else if (PPM_AGENT_ERROR_MASK == agent_mask)
        {
            session->agent_response_mask = PPM_AGENT_ERROR_MASK;

            if(int_status == PPM_INT_STATUS_METADATA_MISSING)
            {
                /* assign the proper error code which will be used to send exact error info to caller (dCTAP ) */
                session->int_status = PPM_INT_STATUS_METADATA_MISSING;
            }
            else
            {
                session->int_status = PPM_INT_STATUS_UNINTIALIZED;
            }
        }
        else
        {
            session->agent_response_mask |= agent_mask;
            session->int_status |= int_status;
        }

        /* If response is received from all agents */
        if ((session->agent_request_mask == session->agent_response_mask) ||
            (PPM_AGENT_ERROR_MASK == session->agent_response_mask))
        {
            if (NULL != session->exe_listener)
            {
                api_status = PPM_GetAPIStatus(session->int_status);

                (void) session->exe_listener(request_handle, session->user_tag,
                                             api_status, extra_info);
            }
            else
            {
                PPM_LOG_FATAL(("Listener was already validated befrore request execute, CORRUPTION"));
            }
        }
    }
    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_Agent_NotifySecExpiry
******************************************************************************/
/*!
*  \brief         One sec time notification required to notify LPS
*                 Required for auto tune reminders.
*
*  \param[in]     None
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_NotifySecExpiry(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    bool found = false;
    uint32_t iter = 0;
    PPM_AGENT_MASK agent_mask =
        (PPM_AGENT_LOCAL_MASK | PPM_AGENT_NPVR_MASK |
         PPM_AGENT_MRDVR_MASK);
    PPM_AGENT_BASE_INTERFACES *agent_if = NULL;


/* Below logs are very repititive, so commenting them out
    PPM_DECLARE_FUNCTION(("PPM_Agent_NotifySecExpiry"));
    PPM_LOG_FN_ENTRY();
*/

    do
    {
        for (iter = 0; iter < NELEMENTS(f_ppm_agent_interface_handler_info); iter++)
        {
            if (agent_mask & f_ppm_agent_interface_handler_info[iter].agent_mask)
            {
                agent_if = &(f_ppm_agent_interface_handler_info[iter].agent_if);
                /* run agent sec expiry */
                if ((NULL != agent_if) && (NULL != agent_if->sec_expiry))
                {
                    int_status |= agent_if->sec_expiry();
                    found = true;
                }
            }
        }
    } while (0);

    if (true != found)
    {
        int_status = PPM_INT_STATUS_NOT_OK;
    }

    /* PPM_LOG_FN_EXIT(int_status); */
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_Agent_DestroyRequest
******************************************************************************/
/*!
*  \brief         Destroy the request with given request handle.
*
*  \param[in]     agent_mask     - Destroy request with all agents provided as
*                                  mask
*  \param[in]     request_handle - request handle for which planner request
*                                  has to be destroyed
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_DestroyRequest(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_API_REQUEST_HANDLE          request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    bool found = false;
    uint32_t iter = 0;
    PPM_AGENT_BASE_INTERFACES *agent_if = NULL;

    PPM_DECLARE_FUNCTION(("PPM_Agent_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((PPM_API_INVALID_HANDLE == request_handle) ||
            (!IS_VALID_AGENT_MASK(agent_mask)))
        {
            PPM_LOG_ERROR(("INVALID Params"));
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        int_status = PPM_INT_STATUS_OK;

        for (iter = 0; iter < NELEMENTS(f_ppm_agent_interface_handler_info); iter++)
        {
            if (agent_mask & f_ppm_agent_interface_handler_info[iter].agent_mask)
            {
                agent_if = &(f_ppm_agent_interface_handler_info[iter].agent_if);
                /* run agent Destroy */
                if ((NULL != agent_if) && (NULL != agent_if->destroy_request))
                {
                    int_status |= agent_if->destroy_request(request_handle);
                    found = true;
                }
            }
        }
    } while (0);

    if (true != found)
    {
        int_status = PPM_INT_STATUS_NOT_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

static PPM_INT_STATUS PPM_Agent_INT_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_REQUEST_SESSION  *session = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t iter = 0;

    PPM_DECLARE_FUNCTION(("PPM_Agent_INT_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK == PPM_GetRequestSession(request_handle, &session))
    {
        int_status = PPM_INT_STATUS_OK;
        for (iter = 0; iter < NELEMENTS(f_ppm_agent_interface_handler_info); iter++)
        {
            if (session->agent_request_mask & f_ppm_agent_interface_handler_info[iter].agent_mask)
            {
                /* run agent exec */
                if (f_ppm_agent_interface_handler_info[iter].agent_if.execute_request != NULL)
                {
                    int_status |=
                        f_ppm_agent_interface_handler_info[iter].agent_if.execute_request(request_handle);
                }
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

