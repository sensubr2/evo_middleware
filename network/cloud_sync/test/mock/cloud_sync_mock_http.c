#include <stdarg.h>
#include "type.h"
#include "apitype.h"

#include "httpserver_types.h"
#include "http_api.h"
#include "http_api_async.h"

#include "httpclient.h"

typedef void (*HttpAsyncNotificationCallback)(HTTP_API_Handle_t * http_handle, HTTP_API_ASYNC_Event_t async_event, SYSTEM_STATUS status, void *user_data);
typedef size_t (*HttpHeaderCallback)(const char *buffer, size_t size, size_t nitems, void *outstream);
typedef size_t (*HttpWriteCallback)(const char *buffer, size_t size, size_t nitems, void *outstream);

static HttpHeaderCallback f_pHdrCallback = NULL;
static HttpWriteCallback f_pWriteCallback = NULL;
static HttpAsyncNotificationCallback f_pReqCompCallback = NULL;
static void *f_user_data;
static HTTP_API_Handle_t * f_session_handle = 0xdeafbeef;

STATUS HTTPCLIENT_API_Initialise(void)
{
    return OK;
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
    f_pHdrCallback = header_cb;
    f_pWriteCallback = write_cb;
    f_pReqCompCallback = httpAsyncCB;
    f_user_data = user_data;
    *session_handle = f_session_handle;
    return OK;
}

void HTTPCLIENT_API_Terminate(void)
{
    return;
}

HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
{
    if(list == NULL)
        list = (HTTP_API_Slist_t *)malloc(sizeof(HTTP_API_Slist_t));
    return list;
}

void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    free(list);
    return;
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    va_list arg;
    void *paramp;
    uint32_t *http_code = NULL;

    va_start(arg, info);
    paramp = va_arg(arg, void *);
    va_end(arg);

    http_code = (uint32_t*)paramp;

   *http_code = 200U;
    return HTTP_API_E_OK;
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    if (handle != f_session_handle)
    {
        printf("\n HTTP_API_SessionDestroy failed, invalid session handle \n");
    }
    return;
}

SYSTEM_STATUS HTTP_API_MOCK_RequestHeaderCallback()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    char buffer [10];

    if (NULL != f_pHdrCallback)
    {
        if (10 != f_pHdrCallback(buffer, 10, 1, NULL))
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return (status);
}
SYSTEM_STATUS HTTP_API_MOCK_RequestWriteCallback()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    char buffer [10];

    if (NULL != f_pWriteCallback)
    {
        if (10 != f_pWriteCallback(buffer, 10, 1, NULL))
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return (status);
}
SYSTEM_STATUS HTTP_API_MOCK_RequestDldCompCallback()
{

    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if (NULL != f_pReqCompCallback)
    {
        f_pReqCompCallback(f_session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK, f_user_data);
    }

    return (status);
}
