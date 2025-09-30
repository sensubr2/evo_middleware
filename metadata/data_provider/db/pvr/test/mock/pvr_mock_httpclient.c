#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "type.h"
#include "apitype.h"

#include "http_api.h"
#include "http_api_async.h"

#include "httpclient.h"

const char* poster_data = "This is poster data";
static void *http_user_data = NULL;
static HTTP_API_Handle_t *http_session_handle = 0xdeadbeef;
static HTTP_API_ASYNC_Event_t download_status = HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED;

typedef size_t (*http_write_callback)(char *buffer, size_t size, size_t nitems, void *outstream);

http_write_callback write_callback = NULL;
HTTP_API_ASYNC_NotificationCB_t http_download_complete;

void * HTTPCLIENT_API_GetUserData(void)
{
    return (http_user_data);
}

STATUS HTTPCLIENT_API_SendData(void *user_data)
{
    if (write_callback != NULL)
    {
        write_callback(poster_data, strlen(poster_data), 1, user_data);
    }
    return OK;
}

STATUS HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_Event_t status)
{
    download_status = status;
    return OK;
}


STATUS HTTPCLIENT_API_NotifyDownloadComplete(void *user_data)
{
    if (http_download_complete != NULL)
    {
        http_download_complete(http_session_handle,  download_status, OK, user_data);
    }

    return OK;
}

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
    write_callback = write_cb;
    http_download_complete = httpAsyncCB;
    http_user_data = (void*)user_data;

    *session_handle = http_session_handle;

    return OK;
}

STATUS HTTPCLIENT_API_CancelDownload(HTTP_API_Handle_t *http_session_handle)
{
    return OK;
}

void HTTPCLIENT_API_Terminate(void)
{
    return;
}
