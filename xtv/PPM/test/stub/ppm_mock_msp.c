/*
 * =====================================================================================
 *
 *       Filename:  ppm_mock_msp.c
 *
 *    Description:  MSP mocks to tests PPM
 *
 *        Version:  1.0
 *        Created:  02/05/2014 02:43:43 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  shrinivas k
 *   Organization:  Cisco Video Technologies
 *
 * =====================================================================================
 */

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#define MW_CORE
/* MSP Headers */
#include "mspif.h"

#include "Basic.h"

static MSP_NOTIFY_FUNC f_msp_notify_func = NULL;

MSP_STATUS MSP_RegNotifyFunc(IN MSP_CLIENT_ID client_id, IN List sess_type_list, IN List sess_handle_list, IN MSP_NOTIFY_FUNC notify_func)
{
    f_msp_notify_func = notify_func;

    return MSP_STATUS_OK;
}

MSP_STATUS MSP_SetProperty(IN MSP_PROPERTY msp_prop, IN PVOID value)
{
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_GetProperty(IN MSP_PROPERTY msp_prop, OUT PVOID value)
{
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_CreateSession(IN const SESSION_INIT_INFO * session_init_info, IN SESSION_CONTEXT_HANDLE session_context_handle, OUT MEDIA_SESSION_HANDLE * session_handle)
{
    *session_handle = 1;
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_GetMediaSessionProperty(IN MEDIA_SESSION_HANDLE session_handle, IN SESSION_PROPERTY sess_prop, OUT PVOID value)
{
    CU_ASSERT_EQUAL(1, session_handle);
    if (E_SESSION_PROP_PROG_ID == sess_prop)
    {
        *((int *)value) = (int)session_handle;
    }
    else if (E_SESSION_PROP_TYPE == sess_prop)
    {
        /* enums are int data type */
        *((int *)value) = (int)E_CDL_MEDIA_SESSION;
    }
    else
    {
        /* do nothing */
    }

    return MSP_STATUS_OK;
}

void MSP_Mock_Notification(MSP_NOTIFY_REASON reason)
{
    MSP_NOTIFY_PAYLOAD payload = { 0 };
    MSP_SESSION_PROGRESS_PAYLOAD progress = { 0 };

    if (NULL != f_msp_notify_func)
    {
        switch (reason)
        {
         case E_MSP_NOTIFY_SESSION_STARTED:
            payload.reason = E_MSP_NOTIFY_SESSION_STARTED;
            payload.identifier = 1;
            payload.data = 1;
            break;

         case E_MSP_NOTIFY_SESSION_STOPPED:
            payload.reason = E_MSP_NOTIFY_SESSION_STOPPED;
            payload.identifier = 1;
            payload.data = 131;
            break;

         case E_MSP_NOTIFY_SESSION_PROGRESS:
            payload.reason = E_MSP_NOTIFY_SESSION_PROGRESS;
            payload.identifier = 1;
            progress.xfer_size_kb = 19;
            progress.xfer_rate_kbps = 65;
            payload.data = &progress;
            break;
         case E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_DISABLED:
            payload.reason = E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_DISABLED;
            payload.data = 131;
            break;
        case E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_ENABLED:
           payload.reason = E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_ENABLED;
           payload.data = 131;
           break;
         default:
            break;
        }
        f_msp_notify_func(&payload);
    }
}

List List_New(void)
{
    return 1000;
}

MSP_STATUS MSP_CreateSessionViewHandle(IN MSP_VIEW_CREATE_PARAMS view_params,OUT MSP_VIEW_HANDLE * view_handle,OUT BOOL * is_reordering_allowed)
{
    return 0;
}

MSP_STATUS  MSP_GetSessionList (IN MSP_VIEW_HANDLE view_handle,
                                OUT List sessions_list)
{
    return 0;

}

ULONG List_GetNumberOfItems (List list)
{
    return 5;
}

void List_Delete (List list)
{

}

MSP_STATUS MSP_DestroySessionViewHandle(IN MSP_VIEW_HANDLE view_handle)
{
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_StartSession(IN MEDIA_SESSION_HANDLE session_handle, IN MEDIA_SESSION_START_OPTION start_option)
{
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_StopSessionEx(IN MEDIA_SESSION_HANDLE session_handle, IN MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_DestroySession(IN MEDIA_SESSION_HANDLE session_handle, IN MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    return MSP_STATUS_OK;
}

void MSP_FindSession(IN MEDIA_SESSION_QUERY_INFO query_info, OUT MEDIA_SESSION_HANDLE * session_handle)
{
    *session_handle = 1;
    return MSP_STATUS_OK;
}

MSP_STATUS MSP_StopSession(IN MEDIA_SESSION_HANDLE session_handle)
{
    return MSP_STATUS_OK;
}

