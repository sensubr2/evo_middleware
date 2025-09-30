#ifndef _CMDC_COMMUNICATION_H_
#define _CMDC_COMMUNICATION_H_

#include <system_common.h>
//#include <http_api.h>
//#include <http_api_async.h>

#include "cmdc_request.h"


#define CMDC_HTTP_USERDATA_V1   (1U)
#define CMDC_HTTP_USERDATA_V2   (2U)

typedef union
{
    CMDC_API_Request_Handle tRequestHdl;
    CMDC_ClientRegister_Handle tClientHdl;

}Cmdc_UserData_t;

typedef struct
{
    uint32_t uiUserDataType;
    Cmdc_UserData_t tUserData;

}Cmdc_Http_UserData_t;

typedef struct
{
//    HTTP_API_ASYNC_Event_t     event;
    SYSTEM_STATUS              status;
//    HTTP_API_Handle_t          *httpSessionHdl;
    Cmdc_Http_UserData_t        *pUserData;
}Cmdc_HttpAsync_t;


SYSTEM_STATUS Cmdc_CommunicationInit(void);
SYSTEM_STATUS Cmdc_CommunicationTerm(void);
SYSTEM_STATUS Cmdc_AddClientRequest(CMDC_API_Request_Handle             *handle,
                                    CMDC_ClientRegister_Handle          registeredClientHandle,
                                    CMDC_API_Retrieval_Type_t           requestType,
                                    const Cmdc_Request_Params_t         *requestParams,
                                    const void                          *request,
                                    CMDC_API_RetrievalListenerCb        callback,
                                    CMDC_API_UserTag                    userTag);

#if 0
SYSTEM_STATUS Cmdc_SendRequestToHttp(Cmdc_Http_UserData_t tUserData,
                                               HTTP_API_Handle_t          *httpSessionHdl,
                                               Cmdc_Http_Request_Method_t requestMethod,
                                               uint8_t                    *url);

SYSTEM_STATUS Cmdc_CancelDownload(HTTP_API_Handle_t *sessionHandle);
#endif


#endif
