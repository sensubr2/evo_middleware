/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : REF Client
*  File Name        : ref_client_registration.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

#define REF_MAX_CLIENTS                10U
#define REF_MAX_CLIENT_REQUESTS        10U

/* Client register */
static SYSTEMUTIL_DLIST_List_t             registeredClientList = NULL;

static SYSTEM_STATUS REF_ClientHandleCreate(uint8_t *componentName, REF_ClientRegister_Handle *clientHdl);
static SYSTEM_STATUS REF_ClientHandleDestroy(REF_ClientRegister_Handle clientHdl);
static int32_t REF_CompareClientHdl(const void *node, const void * value);
SYSTEM_STATUS REF_ClientRequestListCreate(SYSTEMUTIL_DLIST_List_t *requestList);
SYSTEM_STATUS REF_ClientRequestListDestroy(SYSTEMUTIL_DLIST_List_t requestList);


SYSTEM_STATUS REF_ClientHandleInit(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientHandleInit");

    if(REF_HandleInit() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HandleInit failed"));
    }
    else
    {
        REF_LOG_INFO(("Client handle successfully initialized"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ClientHandleTerm(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientHandleTerm");

    if(REF_HandleTerm() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HandleTerm failed"));
    }
    else
    {
        REF_LOG_INFO(("Client handle successfully terminated"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS REF_ClientHandleCreate(uint8_t *componentName, REF_ClientRegister_Handle *clientHdl)
{
    SYSTEM_STATUS               status = REF_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     handle = SYSTEMUTIL_INVALID_HANDLE;

    REF_FN_ENTRY("REF_ClientHandleCreate");

    if(REF_HandleCreate(componentName, &handle) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HandleCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client handle 0x%x successfully created", handle));
        *clientHdl = handle;
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS REF_ClientHandleDestroy(REF_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS               status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientHandleDestroy");

    if(REF_HandleDestroy(clientHdl) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HandleCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client handle 0x%x successfully destroyed", clientHdl));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ClientListCreate(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientListCreate");

    if (REF_ListCreate(&registeredClientList, REF_MAX_CLIENTS) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client list successfully created"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ClientListDestroy(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientListDestroy");

    if (REF_ListDestroy(registeredClientList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client list successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_AddClient(uint8_t *component_name, REF_ClientRegister_Handle *clientHandle, uint32_t client_handle_shared)
{
    SYSTEM_STATUS               status              = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        listFull            = false;
    REF_RegisteredClient_t     *lRegisterClient    = NULL;
    SYSTEMUTIL_HDL_Handle_t     handle              = SYSTEMUTIL_INVALID_HANDLE;
    SYSTEMUTIL_DLIST_List_t     lClientRequestList  = NULL;
    SYSTEMUTIL_DLIST_List_t     lClientDelayedRequestList  = NULL;
    uint32_t lCompoNameLen = 0U;

    REF_FN_ENTRY("REF_AddClient");

    /* Create a node and add it to the list */
    if (SYSTEMUTIL_DLIST_IsFull(registeredClientList, &listFull) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
    }
    else
    {
        if (listFull == true)
        {
            REF_LOG_ERROR(("List is full"));
        }
        else
        {
            lCompoNameLen = strlen((const char *)component_name);
            if ((lRegisterClient = (REF_RegisteredClient_t *)REF_MALLOC(sizeof(REF_RegisteredClient_t))) == NULL)
            {
                status = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF_MALLOC failed; size = %d", sizeof(REF_RegisteredClient_t)));
            }
            else if ((lRegisterClient->componentName = (uint8_t *)REF_MALLOC((size_t)(lCompoNameLen + 1U))) == NULL)
            {
                status = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_FREE(lRegisterClient);
                lRegisterClient = NULL;
                REF_LOG_ERROR(("REF_MALLOC failed; size = %d", sizeof(component_name)));
            }
            else
            {
                strcpy((char *)lRegisterClient->componentName, (const char *)component_name);

                if (REF_ClientHandleCreate(component_name, &handle) != REF_API_STATUS_OK)
                {
                    REF_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    REF_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    REF_LOG_ERROR(("REF_ClientHandleCreate failed"));
                }
                else if (REF_ClientRequestListCreate(&lClientRequestList) != REF_API_STATUS_OK)
                {
                    (void)REF_ClientHandleDestroy(handle);
                    REF_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    REF_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    REF_LOG_ERROR(("REF_ClientRequestListCreate failed"));
                }
                else if (REF_ClientRequestListCreate(&lClientDelayedRequestList) != REF_API_STATUS_OK)
                {
                    (void)REF_ClientHandleDestroy(handle);
                    REF_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    REF_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    (void)REF_ClientRequestListDestroy(lClientRequestList);
                    REF_LOG_ERROR(("REF_ClientRequestListCreate failed"));
                }
                else
                {
                    lRegisterClient->clientHandle = handle;
                    lRegisterClient->requestList = lClientRequestList;
                    lRegisterClient->delayedRequestList = lClientDelayedRequestList;
                    lRegisterClient->userTag = 0U;
                    lRegisterClient->timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;

                    if (SYSTEMUTIL_DLIST_NodeCreate(&node, refSysUtilCtx, lRegisterClient) != SYSTEMUTIL_STATUS_OK)
                    {
                        (void)REF_ClientRequestListDestroy(lClientRequestList);
                        (void)REF_ClientRequestListDestroy(lClientDelayedRequestList);
                        (void)REF_ClientHandleDestroy(handle);
                        REF_FREE(lRegisterClient->componentName);
                        lRegisterClient->componentName = NULL;
                        REF_FREE(lRegisterClient);
                        lRegisterClient = NULL;
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_Append(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                        (void)REF_ClientRequestListDestroy(lClientRequestList);
                        (void)REF_ClientRequestListDestroy(lClientDelayedRequestList);
                        (void)REF_ClientHandleDestroy(handle);
                        REF_FREE(lRegisterClient->componentName);
                        lRegisterClient->componentName = NULL;
                        REF_FREE(lRegisterClient);
                        lRegisterClient = NULL;
                    }
                    else
                    {
                        REF_LOG_INFO(("Client successfully added: handle = 0x%x", handle));
                        *clientHandle = handle;
                        status = REF_API_STATUS_OK;
                    }
                }
            }
        }
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_RemoveClient(REF_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS                   status              = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_RegisteredClient_t         *lRegisterClient    = NULL;

    REF_FN_ENTRY("REF_RemoveClient");

    /* Remove the node from the list */
    if((node = SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, REF_CompareClientHdl)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed; clientHdl = 0x%x", clientHdl));
    }
    else
    {
        if((lRegisterClient = (REF_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if(SYSTEMUTIL_DLIST_Remove(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
            }
            else if(REF_ClientRequestListDestroy(lRegisterClient->requestList) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_ClientRequestListCreate failed"));
            }
            else if(REF_ClientRequestListDestroy(lRegisterClient->delayedRequestList) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_ClientRequestListCreate failed"));
            }
            else if(REF_ClientHandleDestroy(clientHdl) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_ClientHandleDestroy failed"));
            }
            else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
            else
            {
                REF_LOG_INFO(("Client successfully removed"));
                status = REF_API_STATUS_OK;
            }
            if(NULL != lRegisterClient->componentName)
            {
                REF_FREE(lRegisterClient->componentName);
                lRegisterClient->componentName = NULL;

            }

            REF_FREE(lRegisterClient);
            lRegisterClient = NULL;
         }
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_GetClient(REF_ClientRegister_Handle clientHdl, REF_RegisteredClient_t *registeredClient)
{
    SYSTEM_STATUS                   lStatus             = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_RegisteredClient_t         *lRegisteredClient  = NULL;

    REF_FN_ENTRY("REF_GetClient");

    if ((lNode = SYSTEMUTIL_DLIST_Find(registeredClientList, (void *)&clientHdl, REF_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRegisteredClient = (REF_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            REF_LOG_INFO(("Client of handle 0x%x successfully retrieved", clientHdl));
            (void)memcpy(registeredClient, lRegisteredClient, sizeof(REF_RegisteredClient_t));
            lStatus = REF_API_STATUS_OK;
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

uint8_t * REF_GetClientName(REF_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS                   lStatus             = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_RegisteredClient_t         *lRegisteredClient  = NULL;
    uint8_t                         *lComponentName = NULL;

    REF_FN_ENTRY("REF_GetClientName");

    if ((lNode = SYSTEMUTIL_DLIST_Find(registeredClientList, (void *)&clientHdl, REF_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRegisteredClient = (REF_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lComponentName = lRegisteredClient->componentName;
            lStatus = REF_API_STATUS_OK;
        }
    }

    if(lStatus == REF_API_STATUS_OK)
    {
        return lComponentName;
    }
    else
    {
        return (uint8_t *)"";
    }
}

static int32_t REF_CompareClientHdl(const void *node, const void * value)
{
    int32_t                     returnVal           = 1;
    REF_RegisteredClient_t     *lRegisterClient    = NULL;
    REF_ClientRegister_Handle  *clientHdl          = NULL;

    REF_FN_ENTRY("REF_CompareClientHdl");

    lRegisterClient = (REF_RegisteredClient_t *)node;
    clientHdl = (REF_ClientRegister_Handle *)value;
    if (lRegisterClient->clientHandle == *clientHdl)
    {
        returnVal = 0;
    }

    REF_FN_EXIT(returnVal);
    return returnVal;
}


SYSTEM_STATUS REF_ClientRequestListCreate(SYSTEMUTIL_DLIST_List_t *requestList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientRequestListCreate");

    if (REF_ListCreate(requestList, REF_MAX_CLIENT_REQUESTS) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client request list successfully created"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ClientRequestListDestroy(SYSTEMUTIL_DLIST_List_t requestList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientRequestListDestroy");

    if (REF_ListDestroy(requestList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client request list successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

bool REF_IsClientRegistered(REF_ClientRegister_Handle clientHdl)
{
    bool    lListEmpty          = false;
    bool    lClientRegistered   = false;

    REF_FN_ENTRY("REF_IsClientRegistered");

    if (SYSTEMUTIL_DLIST_IsEmpty(registeredClientList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            REF_LOG_ERROR(("Registered clients list is empty"));
        }
        else if (SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, REF_CompareClientHdl) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            REF_LOG_ERROR(("Client 0x%x is not registered", clientHdl));
        }
        else
        {
            REF_LOG_INFO(("Client 0x%x is registered", clientHdl));
            lClientRegistered = true;
        }
    }

    REF_FN_EXIT(0);
    return lClientRegistered;
}

#endif /* IP_REF_SI_CLIENT */

