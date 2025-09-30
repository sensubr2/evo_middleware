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

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"

#define CMDC_HEP_MAX_CLIENTS                10U
#define CMDC_HEP_MAX_CLIENT_REQUESTS        10U

/* Client register */
static SYSTEMUTIL_DLIST_List_t      registeredClientList = NULL;


SYSTEM_STATUS CMDC_HEP_ClientHandleCreate(uint8_t *componentName, CMDC_HEP_API_ClientHandle_t *clientHdl);
SYSTEM_STATUS CMDC_HEP_ClientHandleDestroy(CMDC_HEP_API_ClientHandle_t clientHdl);
static int32_t CMDC_HEP_CompareClientHdl(const void *node, const void * value);

SYSTEM_STATUS CMDC_HEP_ClientHandleInit(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientHandleInit");

    if(CMDC_HEP_HandleInit() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleInit failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client handle successfully initialized"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ClientHandleTerm(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientHandleTerm");

    if(CMDC_HEP_HandleTerm() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleTerm failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client handle successfully terminated"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ClientHandleCreate(uint8_t *componentName, CMDC_HEP_API_ClientHandle_t *clientHdl)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     handle = SYSTEMUTIL_INVALID_HANDLE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientHandleCreate");

    if(CMDC_HEP_HandleCreate(componentName, &handle) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client handle 0x%x successfully created", handle));
        *clientHdl = handle;
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ClientHandleDestroy(CMDC_HEP_API_ClientHandle_t clientHdl)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientHandleDestroy");

    if(CMDC_HEP_HandleDestroy(clientHdl) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client handle 0x%x successfully destroyed", clientHdl));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ClientListCreate(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientListCreate");

    if (CMDC_HEP_ListCreate(&registeredClientList, CMDC_HEP_MAX_CLIENTS) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ListCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client list successfully created"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ClientListDestroy(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ClientListDestroy");

    if (CMDC_HEP_ListDestroy(registeredClientList) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ListCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client list successfully destroyed"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_AddClient(uint8_t *component_name, CMDC_HEP_API_ClientHandle_t *clientHandle)
{
    SYSTEM_STATUS               status              = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        listFull            = false;
    CMDC_HEP_RegisteredClient_t     *lRegisterClient    = NULL;
    SYSTEMUTIL_HDL_Handle_t     handle              = SYSTEMUTIL_INVALID_HANDLE;
    uint32_t lCompoNameLen = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_AddClient");

    /* Create a node and add it to the list */
    if (SYSTEMUTIL_DLIST_IsFull(registeredClientList, &listFull) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
    }
    else
    {
        if (listFull == true)
        {
            CMDC_HEP_LOG_ERROR(("List is full"));
        }
        else
        {
            lCompoNameLen = strlen((const char *)component_name);
            if ((lRegisterClient = (CMDC_HEP_RegisteredClient_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_RegisteredClient_t))) == NULL)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed; size = %d", sizeof(CMDC_HEP_RegisteredClient_t)));
            }
            else if ((lRegisterClient->componentName = (uint8_t *)CMDC_HEP_MALLOC((size_t)(lCompoNameLen + 1U))) == NULL)
            {
                CMDC_HEP_FREE(lRegisterClient);
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed; size = %d", sizeof(component_name)));
            }
            else
            {
                memset(lRegisterClient->componentName, 0U, ((size_t)(lCompoNameLen + 1U)));
                strcpy((char *)lRegisterClient->componentName, (char *)component_name);

                if (CMDC_HEP_ClientHandleCreate(component_name, &handle) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_FREE(lRegisterClient->componentName);
                    CMDC_HEP_FREE(lRegisterClient);
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientHandleCreate failed"));
                }
                else
                {
                    lRegisterClient->clientHandle = handle;

                    if (SYSTEMUTIL_DLIST_NodeCreate(&node, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), lRegisterClient) != SYSTEMUTIL_STATUS_OK)
                    {
                        (void)CMDC_HEP_ClientHandleDestroy(handle);
                        CMDC_HEP_FREE(lRegisterClient->componentName);
                        CMDC_HEP_FREE(lRegisterClient);
                        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_Append(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                        (void)CMDC_HEP_ClientHandleDestroy(handle);
                        CMDC_HEP_FREE(lRegisterClient->componentName);
                        CMDC_HEP_FREE(lRegisterClient);
                    }
                    else
                    {
                        CMDC_HEP_LOG_INFO(("Client successfully added: handle = 0x%x", handle));
                        *clientHandle = handle;
                        status = CMDC_HEP_API_STATUS_OK;
                    }
                }
            }
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_RemoveClient(CMDC_HEP_API_ClientHandle_t clientHdl)
{
    SYSTEM_STATUS                   status              = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_RegisteredClient_t         *lRegisterClient    = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RemoveClient");

    /* Remove the node from the list */
    if((node = SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, CMDC_HEP_CompareClientHdl)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed; clientHdl = 0x%x", clientHdl));
    }
    else
    {
        if((lRegisterClient = (CMDC_HEP_RegisteredClient_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if(CMDC_HEP_RCM_ClientRequestList_Destroy(clientHdl) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_ClientRequestList_Destroy failed"));
            }
            else if(CMDC_HEP_ResponseMgr_ClientResponseList_Destroy(clientHdl) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_ResponseMgr_ClientResponseList_Destroy failed"));
            }
            else if(SYSTEMUTIL_DLIST_Remove(registeredClientList, node) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
            }
            else if(CMDC_HEP_ClientHandleDestroy(clientHdl) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientHandleDestroy failed"));
            }
            else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Client successfully removed"));
                status = CMDC_HEP_API_STATUS_OK;
            }
            CMDC_HEP_FREE(lRegisterClient->componentName);
            CMDC_HEP_FREE(lRegisterClient);
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static int32_t CMDC_HEP_CompareClientHdl(const void *node, const void * value)
{
    int32_t                     returnVal           = 1;
    CMDC_HEP_RegisteredClient_t     *lRegisterClient    = NULL;
    CMDC_HEP_API_ClientHandle_t  *clientHdl          = NULL;

    lRegisterClient = (CMDC_HEP_RegisteredClient_t *)node;
    clientHdl = (CMDC_HEP_API_ClientHandle_t *)value;
    if (lRegisterClient->clientHandle == *clientHdl)
    {
        returnVal = 0;
    }

    return returnVal;
}

bool CMDC_HEP_IsClientRegistered(CMDC_HEP_API_ClientHandle_t clientHdl)
{
    bool    lListEmpty          = false;
    bool    lClientRegistered   = false;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_IsClientRegistered");

    if (SYSTEMUTIL_DLIST_IsEmpty(registeredClientList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            CMDC_HEP_LOG_ERROR(("Registered clients list is empty"));
        }
        else if (SYSTEMUTIL_DLIST_Find(registeredClientList, &clientHdl, CMDC_HEP_CompareClientHdl) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_HEP_LOG_ERROR(("Client 0x%x is not registered", clientHdl));
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Client 0x%x is registered", clientHdl));
            lClientRegistered = true;
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return lClientRegistered;
}

