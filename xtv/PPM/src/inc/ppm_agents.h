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
*  Task/Module Name    : PPS Agent header
*  File Name           : ppm_agents.h
*  Author              : Shrinivas Kamath M
*  Originated          :
*
*  Description         : Declaration of Agent.
*
******************************************************************************/
#ifndef _PPM_AGENTS_H_
#define _PPM_AGENTS_H_

/* PPM agent request execute interface */
typedef PPM_INT_STATUS(*PPM_AGENT_EXECUTE_REQUEST) (PPM_API_REQUEST_HANDLE request_handle);

/* PPM agent request destroy interface */
typedef PPM_INT_STATUS(*PPM_AGENT_DESTROY_REQUEST) (PPM_API_REQUEST_HANDLE request_handle);
typedef PPM_INT_STATUS(*PPM_AGENT_SEC_EXPIRY) (void);

/* PPM agent interfaces all clubbed together */
typedef struct _PPM_AGENT_BASE_INTERFACES
{
    PPM_AGENT_EXECUTE_REQUEST                   execute_request;        /* PPM agents extending execute request, for target specific implementation */
    PPM_AGENT_DESTROY_REQUEST                   destroy_request;        /* PPM agents extending destroy request, for target specific implementation */
    PPM_AGENT_SEC_EXPIRY                        sec_expiry;             /* 1 sec expiry notification to agents (This interface is not mandatory, and can be set NULL) */
} PPM_AGENT_BASE_INTERFACES;

/* PPM target / agents as mask */
typedef enum
{
    PPM_AGENT_LOCAL_MASK            = 0x01U,
    PPM_AGENT_NPVR_MASK             = 0x02U,
    PPM_AGENT_MRDVR_MASK            = 0x04U,
    PPM_AGENT_ERROR_MASK            = 0xFFU
} PPM_AGENT_MASK;

/* PPM agent data type to hold agent interfaces     */
typedef struct _PPM_AGENT_BASE_INTERFACE_HANDLER_INFO
{
    PPM_AGENT_MASK                              agent_mask;
    PPM_AGENT_BASE_INTERFACES                   agent_if;
} PPM_AGENT_BASE_INTERFACE_HANDLER_INFO;

/* @brief : Initialse all available PPM agents. */
PPM_INT_STATUS PPM_InitialiseAgents(void);

/* @brief : Terminate all available PPM agents, that were already initialized.  */
PPM_INT_STATUS PPM_TerminateAgents(void);

/* @brief : All PPM agents (LOCAL / NPVR / MRDVR) need to register interfaces.  */
/*          Interfaces to execute, and destroy request.                         */
PPM_INT_STATUS PPM_Agent_RegisterBaseInterfaces(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_AGENT_BASE_INTERFACES      *agent_functions);

/* @brief : PPM high level agent execute request. It's only job is to deligate      */
/*          execute request to an already registered agent (LOCAL / NPVR / MRDVR)   */
/*          depending on agent_mask. If there are multiple masks set, execute       */
/*          request with each agent one after another.                              */
PPM_INT_STATUS PPM_Agent_ExecuteRequest(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_API_REQUEST_HANDLE          request_handle);

/* @brief : From PPM param list, get all the agents involved as mask.               */
PPM_INT_STATUS PPM_Agent_GetAgentMask(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                void                           *agent_mask);

/* @brief : PPM agents (LOCAL / NPVR / MRDVR) notify the response to PPM high level */
/*          agent about the status of the request that was previously executed.     */
void PPM_Agent_RequestExecResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_INT_STATUS                  int_status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

/* @brief : Notify PPM agent (LOCAL / NPVR / MRDVR) 1 sec time expiry, if it has    */
/*          registered (i,e not NULL).                                              */
PPM_INT_STATUS PPM_Agent_NotifySecExpiry(void);

/* @brief : PPM high level agent destroy request. It's only job is to deligate      */
/*          destroy request to an already registered agent (LOCAL / NPVR / MRDVR)   */
/*          depending on agent_mask. If there are multiple masks set, destroy       */
/*          request with each agent one after another.                              */
PPM_INT_STATUS PPM_Agent_DestroyRequest(
                                PPM_AGENT_MASK                  agent_mask,
                                PPM_API_REQUEST_HANDLE          request_handle);

/******************************************************************************
*  Function Name : PPM_Agent_ExecuteRequestPostConflictCheck
******************************************************************************/
/*!
*  \brief        Execute request post conflict check with URCM
*
*  \param[in]    payload -Payload associated with the event
*  \param[in]     payload_length     - Length of the payload
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Agent_ExecuteRequestPostConflictCheck(
                                        void*       payload,
                                        uint32_t    payload_length);

#endif /* _PPM_AGENTS_H_ */
