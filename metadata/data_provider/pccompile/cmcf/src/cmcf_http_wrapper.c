/* ANSI Includes */
#include "string.h"

/* CMCF Includes */
#include "diag.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "http_api.h"
#include "http_api_async.h"

SYSTEM_STATUS HTTP_API_Init(void)
{
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS HTTP_API_Term(void)
{
    return SYSTEM_STATUS_OK;
}

HTTP_API_Handle_t * HTTP_API_SessionCreate(void)
{
    return NULL;
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
}

SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Init(void)
{
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Term(void)
{
    return SYSTEM_STATUS_OK;
}

HTTP_API_ASYNC_Handle_t * HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
    return NULL;
}

SYSTEM_STATUS HTTP_API_ASYNC_DestroyQueue( HTTP_API_ASYNC_Handle_t *queueHandle)
{
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                        HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *userData)
{
    return SYSTEM_STATUS_OK;
}

