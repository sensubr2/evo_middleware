
#include "type.h"
#include "apitype.h"

#include "httpserver_types.h"
#include "http_api.h"
#include "http_api_async.h"

#include "httpclient.h"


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
    return OK;
}

void HTTPCLIENT_API_Terminate(void)
{
    return;
}

HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
{
    HTTP_API_Slist_t *slist = {0};
    return slist;
}

void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    return;
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    return HTTP_API_E_OK;
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    return;
}
