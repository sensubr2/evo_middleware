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
*                         for asynchronous requests made from AppTask         *
*                      :                                                      *
*******************************************************************************/

#ifndef _APPCACHE_UTIL_H_
    #define _APPCACHE_UTIL_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/***********Defines************************************************************/
/* Invalid/Default user tag */
#define INVALID_USER_TAG 0


/***********Structures  *******************************************************/

/* Common structure defined to notify the asynchronous responses to application.
 *
 * 1.user_tag -> to uniquely identify the asynchronous request made by application
 * 2 payload_handle -> actual payload from MW component(who processed the request),
 *                     based on the event type 'payload_handle' should be typecasted
 *                     in the handler functions
 */
typedef struct _APP_ASYNC_RESPONSE_PL
{
    void *payload_handle;
    ULONG user_tag;
} APP_ASYNC_RESPONSE_PL;

/* The list structure which maintains the request tags for the async requests made
 * by application and associates the corresponding response payload once received
 * to 'apptask' from the Service tasks.
 *
 * So application has to ensure to free up the payload cache and detaching request
 * tag from the list once data copied to application buffer(Java Objects in case
 * of JEPG) or usage is over.
 *
 * Also AppEngine has to ensure to free up the payload if the application already
 * detached the user_tag from the list.
 */
typedef struct _APP_CACHEUTIL_NODE
{
    ULONG user_tag;
    void *payload_handle;
    struct _APP_CACHEUTIL_NODE *next_node;
} APP_CACHEUTIL_NODE;

/***********API Prototypes  ****************************************************/

/*****************************************************************************
*
* Function Name :   CACHEUTIL_AddNodeInList
* Description   :
*
* Parameters    :   *head
*                   user_tag
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS CACHEUTIL_AddNodeInList(
    _in_out_ APP_CACHEUTIL_NODE **head, _in_ ULONG user_tag);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_RemoveNodeFromList
* Description   :
*
* Parameters    :   *head
*                   user_tag
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS CACHEUTIL_RemoveNodeFromList(
    _in_out_ APP_CACHEUTIL_NODE **head, _in_ ULONG user_tag);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_IsValidUserTag
* Description   :
*
* Parameters    :   *head
*                   user_tag
*
* Returns       :   STATUS.
*
*****************************************************************************/
BOOLEAN CACHEUTIL_IsValidUserTag(_in_ APP_CACHEUTIL_NODE **head,
    _in_ ULONG user_tag);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_GetPayloadHandle
* Description   :
*
* Parameters    :   *head
*                   user_tag
*                   **payload_handle
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS CACHEUTIL_GetPayloadHandle(_in_ APP_CACHEUTIL_NODE *head,
    _in_ ULONG user_tag, _out_ void **payload_handle);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_GetUserTag
* Description   :
*
* Parameters    :   *head
*                   *payload_handle
*                   user_tag
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS CACHEUTIL_GetUserTag(_in_ APP_CACHEUTIL_NODE **head,
    _in_ void *payload_handle, _out_ ULONG *user_tag);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_GenerateUserTag
* Description   :
*
* Parameters    :   void
*
* Returns       :   ULONG - user tag.
*
*****************************************************************************/
ULONG CACHEUTIL_GenerateUserTag(void);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_SelfPostResponsePayload
* Description   :
*
* Parameters    :   event
*                   *payload
*                   user_tag
*                   payload_size
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS CACHEUTIL_SelfPostResponsePayload(_in_ ULONG event,
    _in_ void *payload, _in_ ULONG user_tag, _in_ USHORT payload_size);

/*****************************************************************************
*
* Function Name :   CACHEUTIL_GetNodeByUserTag
* Description   :
*
* Parameters    :   head
*                   user_tag
*
* Returns       :   STATUS.
*
*****************************************************************************/
APP_CACHEUTIL_NODE * CACHEUTIL_GetNodeByUserTag(
    _in_ APP_CACHEUTIL_NODE **head, _in_ ULONG user_tag);

#endif /* _APPCACHE_UTIL_H_ */

