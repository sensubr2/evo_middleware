/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <string.h>
#include <systemutil_handle.h>
#include <memman_api.h>
#include <http_api.h>
#include <http_api_async.h>
#include <system_common.h>
#include <systemutil_dlist.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb.h"



#define CMDC_MAX_CLIENTS                10U
#define CMDC_MAX_CLIENT_REQUESTS        10U

extern MEMMAN_API_MemoryPoolHandle     *cmdcMemPoolHandle;


/* Client register */
uint32_t                            numRegisteredClients = 0U;
SYSTEMUTIL_DLIST_List_t             registeredClientList = NULL;
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern uint32_t                     g_randomize_min_val;
extern uint32_t                     g_randomize_max_val;

static SYSTEM_STATUS Cmdc_ClientHandleCreate(uint8_t *componentName, CMDC_ClientRegister_Handle *clientHdl);
static SYSTEM_STATUS Cmdc_ClientHandleDestroy(CMDC_ClientRegister_Handle clientHdl);
static int32_t Cmdc_CompareClientHdl(const void *node, const void * value);
SYSTEM_STATUS Cmdc_ClientRequestListCreate(SYSTEMUTIL_DLIST_List_t *requestList);
SYSTEM_STATUS Cmdc_ClientRequestListDestroy(SYSTEMUTIL_DLIST_List_t requestList);


SYSTEM_STATUS Cmdc_ClientHandleInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientHandleInit");

    if(Cmdc_HandleInit() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleInit failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client handle successfully initialized"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ClientHandleTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientHandleTerm");

    if(Cmdc_HandleTerm() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleTerm failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client handle successfully terminated"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Cmdc_ClientHandleCreate(uint8_t *componentName, CMDC_ClientRegister_Handle *clientHdl)
{
    SYSTEM_STATUS               status = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     handle = SYSTEMUTIL_INVALID_HANDLE;

    CMDC_FN_ENTRY("Cmdc_ClientHandleCreate");

    if(Cmdc_HandleCreate(componentName, &handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client handle 0x%x successfully created", handle));
        *clientHdl = handle;
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Cmdc_ClientHandleDestroy(CMDC_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS               status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientHandleDestroy");

    if(Cmdc_HandleDestroy(clientHdl) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client handle 0x%x successfully destroyed", clientHdl));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ClientListCreate(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientListCreate");

    if (Cmdc_ListCreate(&registeredClientList, CMDC_MAX_CLIENTS) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client list successfully created"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ClientListDestroy(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientListDestroy");

    if (Cmdc_ListDestroy(registeredClientList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client list successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_AddClient(uint8_t *component_name, CMDC_ClientRegister_Handle *clientHandle, uint32_t client_handle_shared)
{
    SYSTEM_STATUS               status              = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        listFull            = false;
    CMDC_RegisteredClient_t     *lRegisterClient    = NULL;
    SYSTEMUTIL_HDL_Handle_t     handle              = SYSTEMUTIL_INVALID_HANDLE;
    SYSTEMUTIL_DLIST_List_t     lClientRequestList  = NULL;
    SYSTEMUTIL_DLIST_List_t     lClientDelayedRequestList  = NULL;
    uint32_t lCompoNameLen = 0U;

    CMDC_FN_ENTRY("Cmdc_AddClient");

    /* Create a node and add it to the list */
    if (SYSTEMUTIL_DLIST_IsFull(registeredClientList, &listFull) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
    }
    else
    {
        if (listFull == true)
        {
            CMDC_LOG_ERROR(("List is full"));
        }
        else
        {
            lCompoNameLen = strlen((const char *)component_name);
            if ((lRegisterClient = (CMDC_RegisteredClient_t *)CMDC_MALLOC(sizeof(CMDC_RegisteredClient_t))) == NULL)
            {
                status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %d", sizeof(CMDC_RegisteredClient_t)));
            }
            else if ((lRegisterClient->componentName = (uint8_t *)CMDC_MALLOC((size_t)(lCompoNameLen + 1U))) == NULL)
            {
                status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_FREE(lRegisterClient);
                lRegisterClient = NULL;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %d", sizeof(component_name)));
            }
            else
            {
                strcpy((char *)lRegisterClient->componentName, (const char *)component_name);

                if (Cmdc_ClientHandleCreate(component_name, &handle) != CMDC_API_STATUS_OK)
                {
                    CMDC_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    CMDC_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    CMDC_LOG_ERROR(("Cmdc_ClientHandleCreate failed"));
                }
                else if (Cmdc_ClientRequestListCreate(&lClientRequestList) != CMDC_API_STATUS_OK)
                {
                    (void)Cmdc_ClientHandleDestroy(handle);
                    CMDC_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    CMDC_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    CMDC_LOG_ERROR(("Cmdc_ClientRequestListCreate failed"));
                }
                else if (Cmdc_ClientRequestListCreate(&lClientDelayedRequestList) != CMDC_API_STATUS_OK)
                {
                    (void)Cmdc_ClientHandleDestroy(handle);
                    CMDC_FREE(lRegisterClient->componentName);
                    lRegisterClient->componentName = NULL;
                    CMDC_FREE(lRegisterClient);
                    lRegisterClient = NULL;
                    (void)Cmdc_ClientRequestListDestroy(lClientRequestList);
                    CMDC_LOG_ERROR(("Cmdc_ClientRequestListCreate failed"));
                }
                else
                {
                    lRegisterClient->clientHandle = handle;
                    lRegisterClient->requestList = lClientRequestList;
                    lRegisterClient->delayedRequestList = lClientDelayedRequestList;
                    lRegisterClient->availabilityStatusNotifyCb = NULL;
                    lRegisterClient->userTag = 0U;
                    lRegisterClient->timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
                    /* Initialize random periods with default values
                     * TODO : should be 0 and 0. Values to restore when config API is implemented
                     */
                    lRegisterClient->minRandomPeriod = g_randomize_min_val;
                    lRegisterClient->maxRandomPeriod = g_randomize_max_val;

                    if (SYSTEMUTIL_DLIST_NodeCreate(&node, cmdcSysUtilCtx, lRegisterClient) != SYSTEMUTIL_STATUS_OK)
                    {
                        (void)Cmdc_ClientRequestListDestroy(lClientRequestList);
                        (void)Cmdc_ClientRequestListDestroy(lClientDelayedRequestList);
                        (void)Cmdc_ClientHandleDestroy(handle);
                        CMDC_FREE(lRegisterClient->componentName);
                        lRegisterClient->componentName = NULL;
                        CMDC_FREE(lRegisterClient);
                        lRegisterClient = NULL;
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_Append(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                        (void)Cmdc_ClientRequestListDestroy(lClientRequestList);
                        (void)Cmdc_ClientRequestListDestroy(lClientDelayedRequestList);
                        (void)Cmdc_ClientHandleDestroy(handle);
                        CMDC_FREE(lRegisterClient->componentName);
                        lRegisterClient->componentName = NULL;
                        CMDC_FREE(lRegisterClient);
                        lRegisterClient = NULL;
                    }
                    else
                    {
                        CMDC_LOG_INFO(("Client successfully added: handle = 0x%x", handle));
                        *clientHandle = handle;
                        status = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_RemoveClient(CMDC_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS                   status              = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_RegisteredClient_t         *lRegisterClient    = NULL;

    CMDC_FN_ENTRY("Cmdc_RemoveClient");

    /* Remove the node from the list */
    if((node = SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, Cmdc_CompareClientHdl)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed; clientHdl = 0x%x", clientHdl));
    }
    else
    {
        if((lRegisterClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if(CMDC_RCM_ClientRequestList_Destroy(clientHdl) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_RCM_ClientRequestList_Destroy failed"));
            }
            else if(CMDC_PCM_DestroyClientsPropertyCollection(clientHdl) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_PCM_DestroyClientsPropertyCollection failed"));
            }
            else if(CMDC_ResponseMgr_ClientResponseList_Destroy(clientHdl) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ResponseMgr_ClientResponseList_Destroy failed"));
            }
            else if(SYSTEMUTIL_DLIST_Remove(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
            }
            else if(Cmdc_ClientRequestListDestroy(lRegisterClient->requestList) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ClientRequestListCreate failed"));
            }
            else if(Cmdc_ClientRequestListDestroy(lRegisterClient->delayedRequestList) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ClientRequestListCreate failed"));
            }
            else if(Cmdc_ClientHandleDestroy(clientHdl) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ClientHandleDestroy failed"));
            }
            else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
            else
            {
                CMDC_LOG_INFO(("Client successfully removed"));
                status = CMDC_API_STATUS_OK;
            }
            if(NULL != lRegisterClient->componentName)
            {
                CMDC_FREE(lRegisterClient->componentName);
                lRegisterClient->componentName = NULL;

            }

            CMDC_FREE(lRegisterClient);
            lRegisterClient = NULL;
         }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_GetClient(CMDC_ClientRegister_Handle clientHdl, CMDC_RegisteredClient_t *registeredClient)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_RegisteredClient_t         *lRegisteredClient  = NULL;

    CMDC_FN_ENTRY("Cmdc_GetClient");

    if ((lNode = SYSTEMUTIL_DLIST_Find(registeredClientList, (void *)&clientHdl, Cmdc_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRegisteredClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Client of handle 0x%x successfully retrieved", clientHdl));
            (void)memcpy(registeredClient, lRegisteredClient, sizeof(CMDC_RegisteredClient_t));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#if CMDC_REQ_RESP_DBG
uint8_t * Cmdc_GetClientName(CMDC_ClientRegister_Handle clientHdl)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_RegisteredClient_t         *lRegisteredClient  = NULL;
    uint8_t                         *lComponentName = NULL;

    CMDC_FN_ENTRY("Cmdc_GetClientName");

    if ((lNode = SYSTEMUTIL_DLIST_Find(registeredClientList, (void *)&clientHdl, Cmdc_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRegisteredClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lComponentName = lRegisteredClient->componentName;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    if(lStatus == CMDC_API_STATUS_OK)
    {
        return lComponentName;
    }
    else
    {
        return (uint8_t *)"";
    }
}
#endif

#if 0
SYSTEM_STATUS Cmdc_SetClient(CMDC_ClientRegister_Handle clientHdl, CMDC_RegisteredClient_t *registerClient)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_RegisteredClient_t *lRegisterClient;

    CMDC_FN_ENTRY("Cmdc_SetClient");

    if ((node = SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, Cmdc_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
#if 0
        if (SYSTEMUTIL_DLIST_Remove(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
        }
        else if ((lRegisterClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
#else
        if ((lRegisterClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
#endif
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Client of handle 0x%x successfully retrieved", clientHdl));
            (void)memcpy(lRegisterClient, registerClient, sizeof(CMDC_RegisteredClient_t));
#if 0
            if (SYSTEMUTIL_DLIST_Append(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
            }
            else
#endif
            {
                status = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}
#endif

static int32_t Cmdc_CompareClientHdl(const void *node, const void * value)
{
    int32_t                     returnVal           = 1;
    CMDC_RegisteredClient_t     *lRegisterClient    = NULL;
    CMDC_ClientRegister_Handle  *clientHdl          = NULL;

    CMDC_FN_ENTRY("Cmdc_CompareClientHdl");

    lRegisterClient = (CMDC_RegisteredClient_t *)node;
    clientHdl = (CMDC_ClientRegister_Handle *)value;
    if (lRegisterClient->clientHandle == *clientHdl)
    {
        returnVal = 0;
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}


SYSTEM_STATUS Cmdc_ClientRequestListCreate(SYSTEMUTIL_DLIST_List_t *requestList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientRequestListCreate");

    if (Cmdc_ListCreate(requestList, CMDC_MAX_CLIENT_REQUESTS) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client request list successfully created"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ClientRequestListDestroy(SYSTEMUTIL_DLIST_List_t requestList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientRequestListDestroy");

    if (Cmdc_ListDestroy(requestList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client request list successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

bool Cmdc_IsClientRegistered(CMDC_ClientRegister_Handle clientHdl)
{
    bool    lListEmpty          = false;
    bool    lClientRegistered   = false;

    CMDC_FN_ENTRY("Cmdc_IsClientRegistered");

    if (SYSTEMUTIL_DLIST_IsEmpty(registeredClientList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            CMDC_LOG_ERROR(("Registered clients list is empty"));
        }
        else if (SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, Cmdc_CompareClientHdl) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_ERROR(("Client 0x%x is not registered", clientHdl));
        }
        else
        {
            CMDC_LOG_INFO(("Client 0x%x is registered", clientHdl));
            lClientRegistered = true;
        }
    }

    CMDC_FN_EXIT(0);
    return lClientRegistered;
}

SYSTEM_STATUS CMDC_Notify_Clients(CMDC_API_AvailabilityStatus_t availableStatus)
{
    SYSTEM_STATUS                   status = CMDC_API_STATUS_FAILED;
    CMDC_RegisteredClient_t         *lClient = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_FN_ENTRY("CMDC_Notify_Clients");

    if((lNode = SYSTEMUTIL_DLIST_First(registeredClientList)) == NULL)
    {
        CMDC_LOG_ERROR(("Client list is empty"));
    }
    else if ((lClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) != NULL)
    {
        while(NULL != lClient)
        {
            if(NULL == lClient->availabilityStatusNotifyCb)
            {
                CMDC_LOG_ERROR(("availability callback is not registered for 0x%x client", lClient->clientHandle));
            }
            else
            {
                (lClient->availabilityStatusNotifyCb)(availableStatus, lClient->userTag);
            }
            lClient = NULL;

            if((lNode = SYSTEMUTIL_DLIST_Next(registeredClientList, lNode)) == NULL)
            {
                CMDC_LOG_INFO(("All clients are notified"));
                status = CMDC_API_STATUS_OK;
            }
            else
            {
                lClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode);
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Client is NULL"));
    }

    CMDC_FN_EXIT(0);
    return status;
}

SYSTEM_STATUS Cmdc_UpdateAvailabilityCallback(CMDC_ClientRegister_Handle clientHdl, CMDC_API_AvailabilityChangeCb availStatusNotifyCb, uint32_t userTag)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_RegisteredClient_t         *lRegisteredClient  = NULL;

    CMDC_FN_ENTRY("Cmdc_UpdateAvailabilityCallback");

    if ((lNode = SYSTEMUTIL_DLIST_Find(registeredClientList, (void *)&clientHdl, Cmdc_CompareClientHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRegisteredClient = (CMDC_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lRegisteredClient->availabilityStatusNotifyCb = availStatusNotifyCb;
            lRegisteredClient->userTag = userTag;
            CMDC_LOG_INFO(("Client of handle 0x%x successfully updated", clientHdl));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

