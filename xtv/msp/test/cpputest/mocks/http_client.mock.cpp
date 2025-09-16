#include "CppUTestExt/MockSupport.h"
typedef unsigned int STATUS;
typedef unsigned long long ULONG;
typedef unsigned short USHORT;
typedef unsigned char UBYTE;

extern "C"
{
#include <stdio.h>
#include <string.h>
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
  
}


STATUS HTTPCLIENT_API_Initialise(void)
{
    return mock().actualCall("HTTPCLIENT_API_Initialise")
        .returnUnsignedIntValueOrDefault(0);
}

STATUS HTTPCLIENT_API_CancelDownload(HTTP_API_Handle_t *http_session_handle)
{
    return mock().actualCall("HTTPCLIENT_API_CancelDownload")
        .withParameter("http_session_handle", http_session_handle)
        .returnUnsignedIntValueOrDefault(0);
}

STATUS HTTPCLIENT_API_SendAsyncRequest(
                    UBYTE *url,
                    HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                    void *write_cb,
                    void *header_cb,
                    HTTP_REQUEST_METHOD requestMethod,
                    ULONG user_data,
                    HTTP_OPTION_VALUES *req_header_options,
                    const USHORT req_header_options_len,
                    HTTP_API_Handle_t **session_handle)
{

    if (strcmp((const char*)url, "http://localhost:8080/ctap/r1.3.0/devices/me/downloads/123456~7891011/drmProperties") != 0)
    {
        return (1);
    }

    return mock().actualCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", requestMethod)
        .withParameter("user_data", user_data)
        .withParameter("req_header_options", req_header_options)
        .withParameter("req_header_options_len", 0)
        .withOutputParameter("session_handle", session_handle)
        .returnUnsignedIntValueOrDefault(0);
}


