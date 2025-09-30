/*
 * =====================================================================================
 *
 *       Filename:  ppm_mock_core.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  10/21/2013 03:41:19 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include <stdarg.h>

#include <http_api.h>
#include <http_api_async.h>
#include "httpserver_api.h"
#include "httpserver_types.h"

SYSTEM_STATUS HTTP_API_Init(void)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Init(void)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_Term(void)
{
	return HTTP_API_E_OK;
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
    return;
}

HTTP_API_ASYNC_Handle_t *HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
	HTTP_API_ASYNC_Handle_t *httpQueueHdl = 0x1;
	return httpQueueHdl;
}

SYSTEM_STATUS HTTP_API_ASYNC_DestroyQueue( HTTP_API_ASYNC_Handle_t *queueHandle)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Term(void)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_CancelDownload( HTTP_API_ASYNC_Handle_t *queueHandle,
                               HTTP_API_Handle_t *sessionHandle)
{
	return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                        HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *userData)
{
	return HTTP_API_E_OK;
}

HTTP_API_Handle_t *HTTP_API_SessionCreate(void)
{
	HTTP_API_Handle_t *handle = 0x1;
	return handle;

}

SYSTEM_STATUS HTTPSERVER_API_Init(void)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_Term(void)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBag_t pbag,
                                                 char * alias)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBag_t pbag,
                                                         char * path_to_alias)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
                                                  char * ipaddr)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
                                                uint16_t port)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag)
{
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    return HTTPSERVER_API_STATUS_OK;
}
