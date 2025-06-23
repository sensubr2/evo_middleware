/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Cache management for asynchronous responses         *
*  Task/Module Name    :  Cache mamangement                                   *
*  File Name           :  cacheutil.c                                         *
*  Author              :  ChinnuSamy                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  provides services to manage asychronous responses   *
*                         for requests made from AppTask                      *
*                      :                                                      *
*******************************************************************************/
#include "string.h"
#include "type.h"

#include "apitype.h"
#include "api_cmm.h"
#include "apiinit.h"

#include "appcacheutil.h"

/* For Logger */
#include "appenglog.h"

/******************************************************************************
 *
 * Cache utility for managing the data caching in appengine, which allows
 *
 * 1. to create, append the nodes to a cache list by associating a unique user tag
 *
 * 2. to fetch actual data pointer corresponding to a user tag
 *
 * 3. to remove node from list once the data pointer usage is over
 *
 ******************************************************************************/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CACHEUTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*Add the node in response list, list header is from user only*/
STATUS CACHEUTIL_AddNodeInList(_in_out_ APP_CACHEUTIL_NODE **head,
    _in_ ULONG user_tag)
{
    APP_CACHEUTIL_NODE *async_response = NULL;
    void *payload_handle = NULL;

    STATUS status = ERROR;

    if ((NULL == head) || (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_AddNodeInList :: Invalid parameter"));
        return ILLEGAL_PARAMETER;
    }

    if (NULL != *head)
    {
        status = CACHEUTIL_GetPayloadHandle(*head, user_tag, &payload_handle);
    }
    else
    {
        /* If the list is empty */
        status = OK;
    }

    /* Checking the node already available with same user_tag */
    if ((OK == status) && (NULL == payload_handle))
    {
        async_response = (APP_CACHEUTIL_NODE *)APIMalloc(sizeof(APP_CACHEUTIL_NODE));
        if (NULL != async_response)
        {
            memset(async_response, 0x00, sizeof(APP_CACHEUTIL_NODE));

            async_response->user_tag = user_tag;
                async_response->next_node = *head;
            async_response->payload_handle = NULL;
            *head = async_response;

            EPGE_DBG(("CACHEUTIL_AddNodeInList : head[%lu] async_response->next_node [%lu]"
                "user_tag[%lu]", *head, async_response->next_node, async_response->user_tag));
        }
        else
        {
                status = ERROR;
                EPGE_ERROR_DBG(("CACHEUTIL_AddNodeInList : Mem Alloc Failed!!!"));
        }
    }

    return status;
}

STATUS CACHEUTIL_RemoveNodeFromList(
    _in_out_ APP_CACHEUTIL_NODE **head, _in_ ULONG user_tag)
{
    APP_CACHEUTIL_NODE *free_node = NULL;
    APP_CACHEUTIL_NODE *prev_node = NULL;
    STATUS status = ERROR;

    if ((NULL == head) || (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_RemoveNodeFromList :: Invalid parameter"));
        return ILLEGAL_PARAMETER;
    }

    free_node = *head;
    while (NULL != free_node)
    {
        if (free_node->user_tag == user_tag)
        {
            if (free_node == *head)
            {
                *head = free_node->next_node;
            }
            else
            {
                prev_node->next_node = free_node->next_node;
            }
            APIFree(free_node);
            free_node = NULL;
            status = OK;
            break;
        }

        prev_node = free_node;
        free_node = free_node->next_node;
    }

    return status;
}

BOOLEAN CACHEUTIL_IsValidUserTag(_in_ APP_CACHEUTIL_NODE **head,
    _in_ ULONG user_tag)
{
    APP_CACHEUTIL_NODE *list_iterator = NULL;
    BOOLEAN is_valid = FALSE;

    if ((NULL == head) || (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_IsValidUserTag :: Invalid parameter"));
        return FALSE;
    }

    list_iterator = *head;
    while (NULL != list_iterator)
    {
        if (list_iterator->user_tag == user_tag)
        {
            is_valid = TRUE;
            break;
        }
        list_iterator = list_iterator->next_node;
    }

    return is_valid;
}

STATUS CACHEUTIL_GetPayloadHandle(_in_ APP_CACHEUTIL_NODE *head,
    _in_ ULONG user_tag, _out_ void **payload_handle)
{
    APP_CACHEUTIL_NODE *list_iterator = NULL;

    if ((NULL == payload_handle) || (NULL == head))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_GetPayloadHandle :: Invalid parameter"));
        return ILLEGAL_PARAMETER;
    }

    list_iterator = head;

    while (NULL != list_iterator)
    {
        if (list_iterator->user_tag == user_tag)
        {
            *payload_handle = list_iterator->payload_handle;
            break;
        }
        list_iterator = list_iterator->next_node;
    }

    return OK;
}

STATUS CACHEUTIL_GetUserTag(_in_ APP_CACHEUTIL_NODE **head,
    _in_ void *payload_handle, _out_ ULONG *user_tag)
{
    APP_CACHEUTIL_NODE *list_iterator = NULL;
    STATUS status = ERROR;

    if ((NULL == payload_handle) || (NULL == head) || (NULL == user_tag))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_GetUserTag :: Invalid parameter"));
        return ILLEGAL_PARAMETER;
    }

    list_iterator = *head;

    while (NULL != list_iterator)
    {
        if (list_iterator->payload_handle == payload_handle)
        {
            *user_tag = list_iterator->user_tag;
            status = OK;
            break;
        }
        list_iterator = list_iterator->next_node;
    }

    return status;
}

ULONG CACHEUTIL_GenerateUserTag(void)
{
    static ULONG user_tag = INVALID_USER_TAG;

    ++user_tag;
    /* To ensure user_tag should not wrap around to 'INVALID_USER_TAG' after max tries*/
    if (INVALID_USER_TAG == user_tag)
    {
        ++user_tag;
    }

    return user_tag;
}

APP_CACHEUTIL_NODE * CACHEUTIL_GetNodeByUserTag(
    _in_ APP_CACHEUTIL_NODE **head, _in_ ULONG user_tag)
{
    APP_CACHEUTIL_NODE *list_iterator = NULL;

    if ((NULL == head) || (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("CACHEUTIL_GetNodeByUserTag :: Invalid parameter"));
        return NULL;
    }

    list_iterator = *head;
    while (NULL != list_iterator)
    {
        if (list_iterator->user_tag == user_tag)
        {
            break;
        }
        list_iterator = list_iterator->next_node;
    }

    return list_iterator;
}

/* Makes common Async response payload with 'user_tag' and notifies to 'apptask' */
STATUS CACHEUTIL_SelfPostResponsePayload(_in_ ULONG event,
    _in_ void *payload, _in_ ULONG user_tag, _in_ USHORT payload_size)
{
    STATUS status = ERROR;
    APP_ASYNC_RESPONSE_PL pl_response = {0};

    if ((NULL == payload) || (0 == payload_size) || (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG((" CACHEUTIL_SelfPostResponsePayload : Invalid Parameter!! "));
        return ILLEGAL_PARAMETER;
    }

    EPGE_DBG(("CACHEUTIL_SelfPostResponsePayload user_tag[0x%X] event[%lu] "
        "payload_size[%d]", user_tag, event, payload_size));

    pl_response.payload_handle = APIMalloc (payload_size);

    EPGE_DBG(("CACHEUTIL_SelfPostResponsePayload pl_response.payload_handle[%lu]",
            pl_response.payload_handle));

    if (NULL != pl_response.payload_handle)
    {
        /* 'payload' - actual payload from MW component(who processed the request)
         * copied to 'payload_handle'.
         *
         * Based on the event type 'payload_handle' should be typecasted
         * in the handler functions
         */
        memcpy (pl_response.payload_handle, payload, payload_size);
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG((" CACHEUTIL_SelfPostResponsePayload : Memory Allocation failed!!!"));
    }

    if (OK == status)
    {
        pl_response.user_tag = user_tag;
        status = APISendSelfEvent (event, &pl_response, sizeof(APP_ASYNC_RESPONSE_PL));
        if (OK != status)
        {
            if (NULL != pl_response.payload_handle)
            {
                APIFree(pl_response.payload_handle);
                    pl_response.payload_handle = NULL;
            }
        }
    }

    return status;
}

