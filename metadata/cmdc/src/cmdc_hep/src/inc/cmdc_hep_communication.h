#ifndef _CMDC_HEP_COMMUNICATION_H_
#define _CMDC_HEP_COMMUNICATION_H_

#include <system_common.h>
#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_hep_api_common.h"

typedef struct
{
    HTTP_API_ASYNC_Event_t     event;
    SYSTEM_STATUS              status;
    HTTP_API_Handle_t          *httpSessionHdl;
    void                       *pUserData;
}CMDC_HEP_HttpAsync_t;

typedef struct {
    uint8_t *readData;
    uint32_t bufferSize;
    uint32_t offset;
}CMDC_HEP_ReadData_t;

typedef struct {
    CMDC_HEP_ReadData_t          *postBodyData;
    CMDC_HEP_API_RequestHandle_t requestHandle;
    HTTP_API_Handle_t            *httpSessionHdl;
}CMDC_HEP_UserData;

typedef enum
{
    CMDC_HEP_HTTP_REQUEST_METHOD_UNDEFINED = -1,
    CMDC_HEP_HTTP_REQUEST_METHOD_GET,
    CMDC_HEP_HTTP_REQUEST_METHOD_POST,
    CMDC_HEP_HTTP_REQUEST_METHOD_LAST_VALUE
}CMDC_HEP_Http_Request_Method_t;

SYSTEM_STATUS CMDC_HEP_CommunicationInit(void);
SYSTEM_STATUS CMDC_HEP_CommunicationTerm(void);

SYSTEM_STATUS CMDC_HEP_SendRequestToHttp(    const void                     *userData,
                                        HTTP_API_Handle_t         *httpSessionHdl,
                                        CMDC_HEP_Http_Request_Method_t requestMethod,
                                        uint8_t                   *url,
                                        CMDC_HEP_UserData               *httpUserData);

SYSTEM_STATUS CMDC_HEP_CancelDownload(HTTP_API_Handle_t *sessionHandle);



#endif

