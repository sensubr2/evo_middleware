/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV
*  File Name         : prv_http.h
*  Author            : Amit Katyal
*  Originated        : 12/02/2015
*
*  Description       : Prototypes of PRV http interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PRV_HTTP_H_
#define _PRV_HTTP_H_


#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_REQUEST_PARAMETERS PRMC_API_REQUEST_PARAMETERS
#else
#define PRV_REQUEST_PARAMETERS MDRM_API_REQUEST_PARAMETERS
#endif

typedef enum _prv_http_response_data_type
{
    PRV_HTTP_RESPONSE_DATA_TYPE_BODY,
    PRV_HTTP_RESPONSE_DATA_TYPE_HEADER
} PRV_HTTP_RESPONSE_DATA_TYPE;

typedef struct _prv_http_response_chunk
{
    uint8_t *response_buffer;
    uint32_t buffer_size;
} PRV_HTTP_RESPONSE_CHUNK;

typedef struct _prv_http_response_payload
{
    PRV_HTTP_RESPONSE_DATA_TYPE response_data_type;
    HTTP_API_Handle_t           *http_session_handle;
    PRV_HTTP_RESPONSE_CHUNK     response_chunk;
} PRV_HTTP_RESPONSE_PAYLOAD;

PRV_STATUS PRV_TerminateHTTP(void);
PRV_STATUS PRV_InitialiseHTTP(void);
PRV_STATUS PRV_ReadConfigParams(void);
PRV_STATUS PRV_ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list);
PRV_STATUS PRV_CreateRequestURI(PRV_REQUEST_PARAMETERS *request_params, char* request_uri);
PRV_STATUS PRV_PerformHttpRequest(PRV_REQUEST_NODE *req_resp_node);
PRV_STATUS PRV_GetHttpRequestMethod(PRV_REQUEST_NODE *req_resp_node_data);
PRV_STATUS PRV_GetHttpRequestHeaders(PRV_REQUEST_NODE *req_resp_node_data);
PRV_STATUS PRV_DecodeResponseAndNotifyToClient(PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                             char *header_buffer, uint32_t http_code);
MDRM_API_STATUS MapHttpResponseCodeToApiStatus(uint32_t http_code);
#endif /* _PRV_HTTP_H_ */
