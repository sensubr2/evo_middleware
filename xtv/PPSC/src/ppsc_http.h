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
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_http.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the declaration of functions for HTTP
*                      communication with PPS server
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/

#define PPSC_INVALID_USER_TAG             (0)       /* Invalid Value of PPSC user tag. */

/* Payload for PPSC HTTP async response. */
typedef struct ppsc_http_async_response
{
    HTTP_API_ASYNC_Event_t     event;               /* Async event type of HTTP response. */
    SYSTEM_STATUS              status;              /* Status of HTTP response. */
    HTTP_API_Handle_t          *http_session_hdl;   /* Session handle of HTTP. */
    PPSC_API_REQUEST_HANDLE    request_handle;      /* Handle of PPSC request. */
}PPSC_HTTP_ASYNC_RESPONSE;

PPSC_INT_STATUS PPSC_SendHTTPRequest(PPS_CLIENT_REQUEST_NODE *request_node);

SYSTEM_STATUS PPSC_InitialiseHTTP(void);

PPSC_INT_STATUS PPSC_HTTPDataReceived(void *payload);

PPSC_INT_STATUS PPSC_HTTPAsyncCallback(void *payload);

void PPSC_FreeHTTPResponse(PPSC_API_REQUEST_HANDLE req_handle);

PPSC_INT_STATUS PPSC_HandleResponse(PPSC_HTTP_ASYNC_RESPONSE *async_resp,PPS_CLIENT_REQUEST_NODE *request_node,
                                    uint8_t **resp_body,uint32_t response_size,uint8_t *resp_header);

