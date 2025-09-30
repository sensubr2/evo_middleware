#ifndef _CMDC_COMMUNICATION_H_
#define _CMDC_COMMUNICATION_H_

#include <system_common.h>
#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_request.h"


#define CMDC_HTTP_USERDATA_V1   (1U)
#define CMDC_HTTP_USERDATA_V2   (2U)

/* ITC event tags */
#define CMDC_ITC_INVALID_EVENT                      0U
#define CMDC_ITC_HTTP_WRITE_CB                      1U
#define CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB         2U
#define CMDC_ITC_AVAILABILITY_STATUS_NOTIFICATION   3U
#define CMDC_ITC_CACHE_SEND_RESPONSE                4U
#define CMDC_ITC_HTTP_COOKIE_NOTIFICATION         5U
#define CMDC_ITC_CACHE_SEND_AND_DELETE_RESPONSE     6U


#define CMDC_ITC_EVENT_EXECUTE 0U
#define CMDC_ITC_EVENT_CLOSE   1U

typedef union
{
    CMDC_API_Request_Handle tRequestHdl;
    CMDC_ClientRegister_Handle tClientHdl;
}Cmdc_UserData_t;

typedef struct
{
    uint8_t *payload;
    uint32_t payloadSize;
}Cmdc_Post_Payload_t;

typedef struct
{
    uint32_t                   uiUserDataType;
    Cmdc_UserData_t            tUserData;
    uint8_t                    *lRequestURL;
    uint8_t                    remainingAttempts;
    Cmdc_Http_Request_Method_t httpRequestMethod;
    Cmdc_Post_Payload_t        *postBodyData;
}Cmdc_Http_UserData_t;

typedef struct
{
    HTTP_API_ASYNC_Event_t     event;
    SYSTEM_STATUS              status;
    HTTP_API_Handle_t          *httpSessionHdl;
    Cmdc_Http_UserData_t       *pUserData;
    cmdc_Client_Version        version;
}Cmdc_HttpAsync_t;

typedef struct
{
    uint8_t *responseBuffer;
    uint32_t bufferSize;
    HTTP_API_Handle_t *httpSessionHdl;
}Cmdc_HttpResponse_t;
/*For retrieving different type of cookie we can pass
  cookie type as field, datarequestinstance will be having cookie type
  with it.A Datainstance(struct CMDC_Request_Data_Instance) has cookie and session handle.*/
typedef struct
{
    HTTP_API_Handle_t *httpSessionHdl;
}Cmdc_HttpCookieHeader_t;

SYSTEM_STATUS Cmdc_CommunicationInit(void);
SYSTEM_STATUS Cmdc_CommunicationTerm(void);
SYSTEM_STATUS Cmdc_AddClientRequest(CMDC_API_Request_Handle             *handle,
                                    CMDC_ClientRegister_Handle          registeredClientHandle,
                                    CMDC_API_Retrieval_Type_t           requestType,
                                    const Cmdc_Request_Params_t         *requestParams,
                                    const void                          *request,
                                    CMDC_API_RetrievalListenerCb        callback,
                                    CMDC_API_UserTag                    userTag,
                                    bool useRandom,
                                    uint32_t randomPeriod);

void Cmdc_UpdateSecurityHeader(void);

SYSTEM_STATUS Cmdc_SendRequestToHttp(Cmdc_Http_UserData_t       tUserData,
                                     HTTP_API_Handle_t          *httpSessionHdl,
                                     Cmdc_Http_Request_Method_t requestMethod,
                                     uint8_t                     *url,
                                     SYSTEM_STATUS               *httpOutStatus,
                                     HTTP_API_Slist_t            *httpPrivHeaderList,
                                     cmdc_Client_Version         version);

SYSTEM_STATUS Cmdc_CancelDownload(HTTP_API_Handle_t *sessionHandle);

void Cmdc_CacheSendResponse(CMDC_API_Request_Handle         *requestHandle,
                            CMDC_API_Response_t             *response,
                            CMDC_API_RetrievalListenerCb    callback,
                            CMDC_API_UserTag                user_tag);

SYSTEM_STATUS Cmdc_SetCookieHeaderToHTTPRequest(HTTP_API_Handle_t *httpSessionHandle,
                                                             CMDC_CookieType_t cookieType);
void Cmdc_CacheSendAndDeleteResponse(CMDC_API_Request_Handle         *requestHandle,
                                     CMDC_API_Response_t             *response,
                                     CMDC_API_RetrievalListenerCb    callback,
                                     CMDC_API_UserTag                user_tag);


SYSTEM_STATUS Cmdc_SetHttpHostEntityHeader(const uint8_t *hostHdrStr);
#endif
