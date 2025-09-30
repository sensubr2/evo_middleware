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
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_http.h
*  Author            : Vasundhara kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/

#ifndef _VCPWSC_HTTP_H_
#define _VCPWSC_HTTP_H_

#define VCPWSC_HTTP_RESPONSE_MAX_NODES          (1U)
#define VCPWSC_HTTP_REQUEST_URL_MAX_LEN         (512)

typedef enum _vcpwsc_http_init_level_
{
    VCPWSC_HTTP_INIT_LEVEL_NONE,
    VCPWSC_HTTP_INIT_LEVEL_API,
    VCPWSC_HTTP_INIT_LEVEL_ASYNC_API
}VCPWSC_HTTP_INIT_LEVEL;

/*!
* @brief Http Response Node
*/
typedef struct _vcpwsc_http_response_
{
    HTTP_API_Handle_t *http_session_hdl;
    ULONG buffer_size;
    UBYTE *response_buffer;
}VCPWSC_HTTP_RESPONSE;

/*!
* @brief Http Response Chunk
*/
typedef struct _vcpwsc_http_response_chunk_
{
    ULONG buffer_size;
    UBYTE *response_buffer;
}VCPWSC_HTTP_RESPONSE_CHUNK;

typedef struct _vcpwsc_http_response_node_
{
    HTTP_API_Handle_t *http_session_hdl;  /* Used to identify the request */
    SYSTEMUTIL_DLIST_List_t chunk_list;   /* List to hold vcpws_HttpResponseChunk_t nodes */
    ULONG total_response_size;            /* Total size of the response (sum of all chunks)   */
}VCPWSC_HTTP_RESPONSE_NODE;

typedef struct _vcpwsc_http_async_response_
{
    VCPWSC_API_HANDLE request_handle;
    HTTP_API_Handle_t *http_session_hdl;
    SYSTEM_STATUS http_status;
    HTTP_API_ASYNC_Event_t http_event;
}VCPWSC_HTTP_ASYNC_RESPONSE;

SYSTEM_STATUS VCPWSC_InitialiseHTTP(void);
SYSTEM_STATUS VPWSC_TermHTTP(VCPWSC_HTTP_INIT_LEVEL vcpwsc_http_init_level);
SYSTEM_STATUS VCPWSC_ResponseDListInit(void);
SYSTEM_STATUS VCPWSC_ResponseDListTerm(void);

VCPWSC_API_STATUS VCPWSC_HTTPDataReceived(PL_VCPWSC_TASK_MSG *msg);
VCPWSC_API_STATUS VCPWSC_CreateRequestURL(VCPWSC_API_HANDLE request_handle, UBYTE *request_url);
VCPWSC_API_STATUS VCPWSC_HTTPAsyncCallback(PL_VCPWSC_TASK_MSG *msg);
VCPWSC_API_STATUS VCPWSC_SendHTTPRequest(VCPWSC_API_HANDLE request_handle);
VCPWSC_API_STATUS VCPWSC_CancelHTTPRequest(HTTP_API_Handle_t *http_session_handle);
VCPWSC_API_STATUS VCPWSC_DestroyHTTPRequest(HTTP_API_Handle_t *http_session_handle);


#endif /* !_VCPWSC_HTTP_H_ */

