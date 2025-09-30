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
*  File Name            : ref_client_http_comm.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          : 
*
******************************************************************************/

#ifndef _REF_CLIENT_HTTP_COMM_H_
#define _REF_CLIENT_HTTP_COMM_H_

#define REF_HTTP_USERDATA_V1   (1U)
#define REF_HTTP_USERDATA_V2   (2U)

/* ITC event tags */
#define REF_ITC_INVALID_EVENT                      0U
#define REF_ITC_HTTP_WRITE_CB                      1U
#define REF_ITC_HTTP_ASYNC_NOTIFICATION_CB         2U

#define REF_ITC_EVENT_EXECUTE 0U
#define REF_ITC_EVENT_CLOSE   1U

typedef union
{
    REF_API_Request_Handle tRequestHdl;
    REF_ClientRegister_Handle tClientHdl;
}REF_UserData_t;

typedef struct
{
    uint8_t *payload;
    uint32_t payloadSize;
}REF_Post_Payload_t;

typedef struct
{
    uint32_t                   uiUserDataType;
    REF_UserData_t            tUserData;
    uint8_t                    *lRequestURL;
    uint8_t                    remainingAttempts;
    REF_Http_Request_Method_t httpRequestMethod;
    REF_Post_Payload_t        *postBodyData;
}REF_Http_UserData_t;

typedef struct
{
    HTTP_API_ASYNC_Event_t     event;
    SYSTEM_STATUS              status;
    HTTP_API_Handle_t          *httpSessionHdl;
    REF_Http_UserData_t       *pUserData;
    ref_Client_Version        version;
}REF_HttpAsync_t;

typedef struct
{
    uint8_t *responseBuffer;
    uint32_t bufferSize;
    HTTP_API_Handle_t *httpSessionHdl;
}REF_HttpResponse_t;

SYSTEM_STATUS REF_CommunicationInit(void);
SYSTEM_STATUS REF_CommunicationTerm(void);
SYSTEM_STATUS REF_SendRequestToHttp(REF_Http_UserData_t       tUserData,
                                     HTTP_API_Handle_t          *httpSessionHdl,
                                     REF_Http_Request_Method_t requestMethod,
                                     uint8_t                     *url,
                                     SYSTEM_STATUS               *httpOutStatus,
                                     HTTP_API_Slist_t            *httpPrivHeaderList,
                                     ref_Client_Version         version);

SYSTEM_STATUS REF_CancelDownload(HTTP_API_Handle_t *sessionHandle);
void REF_GetHttpRequestMethod(REF_API_Retrieval_Type_t requestType,
                               REF_Http_Request_Method_t *httpRequestMethod);
SYSTEM_STATUS REF_GenerateRequestURL(char *query, REF_API_Retrieval_Type_t requestType, uint8_t **pUrl);

#endif /* _REF_CLIENT_HTTP_COMM_H_ */

