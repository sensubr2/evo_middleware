#include <pthread.h>
#include "CppUTest/TestHarness_c.h"
#include "CppUTestExt/MockSupport_c.h"
#include "avcu_api.c"

static AVCU_FRAME_INJECTION_CONTEXT * f_frame_injection_context;
static SYSTEM_STATUS f_err_status;

static AVCU_API_ERROR_STATUS f_err_status_ex;

static void error_notify_func_ex(void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_ERROR_STATUS *error_status)
{
    f_err_status_ex = *error_status;
}

static void error_notify_func(void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status)
{
    f_err_status = status;
}

void CallPrivate_get_next_url_param(char          *p_url,
                                    const char    *var,
                                    const char   **p_val,
                                    uint32_t      *p_val_len)
{
    get_next_url_param(p_url, var, p_val, p_val_len);
}


static AVCU_API_ERROR_STATUS call_AVCU_API_ABRContentRetrievalErrorNotifyEx(bool valid_avcu_context, uint32_t avcu_session_handle, AVCU_API_PARAM_ERROR_NOTIFY_FUNC err_notify_func, AVCU_API_ERROR_STATUS *error_status)
{
    AVCU_CONTEXT avcu_context;
    SYSTEM_STATUS status;
    f_err_status_ex.status = AVCU_API_STATUS_FAILURE;

    memset(&g_avcu_session_array[0], 0, sizeof(AVCU_SESSION));
    g_avcu_session_array[0].self_handle = 1u;
    g_avcu_session_array[0].is_in_use = true;
    if (valid_avcu_context == true)
    {
        avcu_context.error_notify_func_ex = err_notify_func;
        g_avcu_session_array[0].ctx = &avcu_context;
    }
    else
    {
        g_avcu_session_array[0].ctx = NULL;
    }

    AVCU_API_ABRContentRetrievalErrorNotifyEx(avcu_session_handle, error_status);
    return f_err_status_ex;
}


static SYSTEM_STATUS call_AVCU_API_ABRContentRetrievalErrorNotify(bool valid_avcu_context, uint32_t avcu_session_handle, AVCU_API_PARAM_ERROR_NOTIFY_FUNC err_notify_func, SYSTEM_STATUS error_status)
{
    AVCU_CONTEXT avcu_context;
    SYSTEM_STATUS status;
    f_err_status = AVCU_API_STATUS_FAILURE;

    memset(&g_avcu_session_array[0], 0, sizeof(AVCU_SESSION));
    g_avcu_session_array[0].self_handle = 1u;
    g_avcu_session_array[0].is_in_use = true;
    if (valid_avcu_context == true)
    {
        avcu_context.error_notify_func = err_notify_func;
         g_avcu_session_array[0].ctx = &avcu_context;
    }
    else
    {
        g_avcu_session_array[0].ctx = NULL;
    }

    AVCU_API_ABRContentRetrievalErrorNotify(avcu_session_handle, error_status);
    return f_err_status;
}

void CallPrivate_parse_drm_query_strings_from_url(char * url_path, uint32_t url_length)
{
    parse_drm_query_strings_from_url(url_path, url_length);
}

SYSTEM_STATUS Call_AVCU_CreateFrameInjectionContext(uint32_t handle)
{
    AVCU_API_CONTEXT_HANDLE context_handle;
    AVCU_CONTEXT * avcu_context;
    SYSTEM_STATUS status;

    uint32_t i;
    for(i=0U; i< MAX_NUM_AVCU_CONTEXTS; ++i)
    {
        reset_context(&g_avcu_context_array[i]);
    }

    for(i=0U; i< MAX_NUM_AVCU_SESSIONS; ++i)
    {
        reset_session(&g_avcu_session_array[i]);
    }


    // Link context and session
    strcpy(g_avcu_session_array[0].url, "avcu://1000");

    g_avcu_session_array[0].type = AVCU_API_SESSION_TYPE_ABR_STREAMING;
    g_avcu_session_array[0].is_in_use = AVCU_BOOL_TRUE;
    g_avcu_session_array[0].self_handle = handle;
    g_avcu_session_array[0].stream_status = AVCU_API_STREAM_STATUS_OK;

    generate_context_handle(&context_handle, &avcu_context);

    avcu_context->source_url = g_avcu_session_array[0].url;
    avcu_context->type = AVCU_CONTEXT_TYPE_FRAME_INJECTION;
    f_frame_injection_context = &avcu_context->ctx.frameInjectionContext;

    status =  AVCU_CreateFrameInjectionContext(NULL,
                                            NULL,
                                            avcu_context,
                                            f_frame_injection_context);

    CHECK_EQUAL_C_POINTER(&g_avcu_session_array[0], f_frame_injection_context->session);
    return status;
 }

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyEx(AVCU_API_ERROR_STATUS *error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotifyEx(true, avcu_session_handle, error_notify_func_ex, error_status);
}


SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify(SYSTEM_STATUS error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotify(true, avcu_session_handle, error_notify_func, error_status);
}

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFuncEx(AVCU_API_ERROR_STATUS *error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotifyEx(true, avcu_session_handle, NULL, error_status);
}

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFunc(SYSTEM_STATUS error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotify(true, avcu_session_handle, NULL, error_status);
}

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandleEx(AVCU_API_ERROR_STATUS *error_status)
{
    uint32_t avcu_session_handle = 0u;

    return call_AVCU_API_ABRContentRetrievalErrorNotifyEx(true, avcu_session_handle, error_notify_func_ex, error_status);
}

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandle(SYSTEM_STATUS error_status)
{
    uint32_t avcu_session_handle = 0u;

    return call_AVCU_API_ABRContentRetrievalErrorNotify(true, avcu_session_handle, error_notify_func, error_status);
}

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_contextEx(AVCU_API_ERROR_STATUS *error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotifyEx(false, avcu_session_handle, error_notify_func_ex, error_status);
}

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_context(SYSTEM_STATUS error_status)
{
    uint32_t avcu_session_handle = 1u;

    return call_AVCU_API_ABRContentRetrievalErrorNotify(false, avcu_session_handle, error_notify_func, error_status);
}

SYSTEM_STATUS Call_AVCU_DestroyFrameInjectionContext()
{
    return AVCU_DestroyFrameInjectionContext(f_frame_injection_context);
}


void CallPrivate_AVCU_ABRDownloadEofNotify(uint32_t avcu_session_handle)
{
    AVCU_ABRDownloadEofNotify(avcu_session_handle);
}
