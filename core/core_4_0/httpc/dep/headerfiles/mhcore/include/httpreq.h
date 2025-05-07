/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic
*  Task/Module Name    : SYSTEM
*  File Name           : httpreq.h
*  Author              : Madhusudhan N/Felix J
*  Originated          :
*
*  Description         : Header for HTTP helper module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef _HTTP_REQUESTOR_H
#define _HTTP_REQUESTOR_H

/* This is also under the assumption of a single client */
#define MAX_NUM_CONCURRENT_HTTP_SEND_REQUESTS (MAX_NUM_CONCURRENT_OFS_SESSIONS)

/* Support for multiple clients requires synchronization
   during the initialization - This is NOT IMPLEMENTED
   For immediate CORE internal usage, probably it is best to do the initialize
   only once common to all modules - may be as soon as return path is configured */

#define MAX_NUM_HTTP_REQUESTOR_CLIENTS (1)

#define HTTP_REQUESTOR_EV_INIT_STATUS (1) /* Event for HTTP requestor Initialization */
#define HTTP_REQUESTOR_EV_SENDREQUEST_STATUS (2) /*Event posted for HTTP requestor send request */

#define MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH (1024)

typedef enum _http_requestor_init_status
{
    HTTP_REQ_INIT_STATUS_OK_LINK_UP,  /*Status posted when the Link is UP*/
    HTTP_REQ_INIT_STATUS_OK_LINK_DOWN, /*Status posted when the link is down */
    HTTP_REQ_INIT_STATUS_NOT_OK        /* Status posted when failed to Init for some reason*/
}HTTP_REQUESTOR_INIT_STATUS;

/* Payload for Http Requestor Initialization status */
typedef struct _http_requestor_pl_init_status
{
    HTTP_REQUESTOR_INIT_STATUS status;
}HTTP_REQUESTOR_PL_INIT_STATUS;

typedef enum _http_requestor_request_status
{
    HTTP_REQ_SEND_REQUEST_STATUS_OK,        /* If Http response with the requested header field is present */
    HTTP_REQ_SEND_REQUEST_STATUS_NOT_OK,    /* If failed to get the response for the HTTP request */
    HTTP_REQ_SEND_REQUEST_STATUS_OK_PARTIAL /* If Http response received but the requested header not present in the response */
}HTTP_REQUESTOR_REQUEST_STATUS;

typedef OFS_HTTP_HEADER_ENTRY_PROPERTY HTTP_REQ_HEADER_FIELD;

typedef void (*HTTP_REQUESTOR_SENDREQUEST_CB)(ULONG event, void *payload, UBYTE payload_size);
typedef void (*HTTP_REQUESTOR_INIT_CB)(ULONG event, void *payload, UBYTE payload_size);

typedef struct _http_requestor_send_req_params
{
    ULONG *req_handle; /* Req handle for the request */
    UBYTE *http_url; /* Http url for which the req is sent */
    ULONG timeout_in_ms; /* Timeout for the HTTP req in milliseconds */
    UBYTE retries; /* NO of retries */
    HTTP_REQ_HEADER_FIELD *to_set; /* HTTP header to be set in the Request */
    UBYTE num_of_header_fields_to_set; /* No of HTTP headers to be set */
    HTTP_REQ_HEADER_FIELD *to_get; /* Pointer to the HTTP header to get from the Response */
    UBYTE num_of_header_fields_to_get; /* No of HTTP headers to be obtained  */
    HTTP_REQUESTOR_SENDREQUEST_CB callback; /* Callback function to notify the Request status */
}HTTP_REQUESTOR_SEND_REQ_PARAMS;

typedef struct _http_requestor_pl_send_request_status
{
    ULONG req_handle;
    HTTP_REQUESTOR_REQUEST_STATUS status;
    HTTP_REQ_HEADER_FIELD *from_response;
    ULONG num_of_header_fields_obtained;
    UBYTE *response;
    ULONG response_length;
}HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS;


STATUS HTTPREQUESTOR_Initialize(IP_IF_TYPE if_type, HTTP_REQUESTOR_INIT_CB callback);

STATUS HTTPREQUESTOR_SendRequest(HTTP_REQUESTOR_SEND_REQ_PARAMS *params);
#endif

