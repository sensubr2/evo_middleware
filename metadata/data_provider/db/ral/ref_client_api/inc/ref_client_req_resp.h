/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : CORE
*  Task/Module Name     : RAL
*  File Name            : ref_client_req_resp.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          :
*
******************************************************************************/

#ifndef _REF_CLIENT_REQ_RESP_H_
#define _REF_CLIENT_REQ_RESP_H_

#define REF_API_JSON_FIELD_CHANNELS "channels"

#define REF_API_JSON_FIELD_ID                    "id"
#define REF_API_JSON_FIELD_NAME                  "name"
#define REF_API_JSON_FIELD_LOGICALCHANNELNUMBER  "logicalChannelNumber"
#define REF_API_JSON_FIELD_MEDIA                 "media"

#define REF_API_JSON_FIELD_MEDIA_TYPE     "type"
#define REF_API_JSON_FIELD_MEDIA_URI      "uri"
#define REF_API_JSON_FIELD_MEDIA_MIMETYPE "mimeType"
#define REF_API_JSON_FIELD_MEDIA_HEIGHT   "height"
#define REF_API_JSON_FIELD_MEDIA_WIDTH    "width"

#define REF_API_JSON_FIELD_TOTAL  "total"

#define REF_API_JSON_FIELD_ERROR        "errors"
#define REF_API_JSON_FIELD_ERROR_DESC   "description"
#define REF_API_JSON_FIELD_ERROR_ID     "id"

#define REF_API_MEDIA_TYPE_REGULAR_STR  "regular"
#define REF_API_MEDIA_TYPE_INVERTED_STR "inverted"

typedef enum
{
    REF_HTTP_REQUEST_METHOD_UNDEFINED = -1,
    REF_HTTP_REQUEST_METHOD_GET,
    REF_HTTP_REQUEST_METHOD_POST,
    REF_HTTP_REQUEST_METHOD_LAST_VALUE
}REF_Http_Request_Method_t;

typedef struct
{
    SYSTEMLANG_ISO639                   lang;
    SYSTEMLOCATOR_Type                  locatorType;
}REF_Request_Params_t;

typedef struct
{
    REF_API_Retrieval_Type_t       requestType;
    REF_API_RetrievalListenerCb    clientCB;
    REF_API_Request_Handle         requestHandle;
    HTTP_API_ASYNC_Handle_t         *queueHandle;
    HTTP_API_Handle_t               *sessionHandle;
    REF_Request_Params_t           requestParams;
    REF_Http_Request_Method_t      httpRequestMethod;
    REF_API_UserTag                userTag;
}REF_ClientRequest_t;

SYSTEM_STATUS REF_ClientRequestHandleDestroy(REF_API_Request_Handle requestHdl);
SYSTEM_STATUS REF_ClientRequestHandleDestroy(REF_API_Request_Handle requestHdl);
SYSTEM_STATUS REF_Perform_Request(REF_API_Request_Handle request_handle);
SYSTEM_STATUS REF_Request_Perfomer_Request_Perform(REF_API_Request_Handle request_handle);
SYSTEM_STATUS REF_Request_Perfomer_Request_Cancel(REF_API_Request_Handle request_handle);
SYSTEM_STATUS REF_HandleResponse(REF_API_Retrieval_Type_t     requestType,
                                  const REF_Request_Params_t   *requestParams,
                                  const uint8_t                 *buffer,
                                  REF_API_Response_t           *response,
                                  uint32_t                      responseCode);
SYSTEM_STATUS REF_HandleResponseV2(REF_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    REF_API_Notify_Response_t *pNotifyResponse,
                                    uint32_t                   http_code);
void REF_FreeResponse(REF_API_Response_t *refResponse);
void Free_ServiceListResponse(const REF_API_Service_List_Response_t *serviceList);
void initRefErrorResponse(REF_API_Error_Response_t *errorResponse);
void freeRefErrorResponse(const REF_API_Error_Response_t *error_response);
char *getMediaTypeString(REF_API_Media_Type_t media_type);

#endif /* _REF_CLIENT_REQ_RESP_H_ */

