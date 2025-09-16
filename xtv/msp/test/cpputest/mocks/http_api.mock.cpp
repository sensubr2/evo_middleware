#include "CppUTestExt/MockSupport.h"
extern "C"
{
#include "type.h"
#include "http_api.h"
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t *session_handle)
{
    mock().actualCall("HTTP_API_SessionDestroy")
        .withParameter("session_handle", session_handle);
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{

    va_list arg;
    void *paramp;
    ULONG *http_code = NULL;

    va_start(arg, info);
    paramp = va_arg(arg, void *);
    va_end(arg);

    http_code = (ULONG*)paramp;

    if (handle != (HTTP_API_Handle_t *)0xaaaaaaaa)
    {
       *http_code = 200U;
    }
    else
    {
       *http_code = 400U;
    }

    return mock().actualCall("HTTP_API_GetInfo")
        .withParameter("handle", handle)
        .withParameter("info", info)
        .returnUnsignedIntValueOrDefault(HTTP_API_E_OK);
}

