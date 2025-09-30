/*****************************************************************************
*  Copyright (c) 2017       : Cisco (CVTIPL)
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :ENC
*  Task/Module Name    :Core
*  File Name           :enc_handler.c
*
*  Description         :This file will handle all the events notified from MHC
*
******************************************************************************/

#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>

/* API includes */
#include "apitype.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "xtvtypes.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "apiofs.h"
#include "x37_common.h"
#include "sam.h"
#include "diag_log.h"

#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_log.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "enc_internal.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(msg)        printf("\n");printf msg ;printf("\n");
#endif

extern ENC_SESSION_INFO f_enc_session_info[MAX_ENC_SESSIONS];

void HandleClientEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MDM_DECLARE_FUNCTION("HandleClientEvents");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("HandleClientEvents: event:0x%X", event));

    switch(event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            break;
        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            break;
        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            break;
        default:
            break;

    }

    MDM_LOG_FN_EXIT(0);
}

void HandleSessionEvents(MHC_API_HANDLE session_handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MDM_DECLARE_FUNCTION("HandleSessionEvents");
    MDM_LOG_FN_ENTRY();
    uint8_t session_index = 0;

    MDM_LOG_INFO1(("event:0x%X session_handle: 0x%x", event,session_handle ));

    switch(event)
    {
        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
            break;

        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            if ((((MHC_API_STATUS )payload == MHC_API_STATUS_OK) ||
                ((MHC_API_STATUS )payload == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE))
                && (MHC_API_STATUS_OK == MDM_ENC_GetIndxFromSessionHandle (session_handle, &session_index)))
            {
                f_enc_session_info[session_index].state = MDM_ENC_STATE_SESSION_SUSPENDED;
                ENC_ResumeSession( session_index);
            }
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            if (MHC_API_STATUS_OK == MDM_ENC_GetIndxFromSessionHandle (session_handle, &session_index))
            {
                if ((MHC_API_STATUS )payload == MHC_API_STATUS_OK)
                {
                    f_enc_session_info[session_index].state = MDM_ENC_STATE_SESSION_RUNNING;
                }
                else
                {
                    f_enc_session_info[session_index].state = MDM_ENC_STATE_SESSION_SUSPENDED;
                }
            }
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            break;

        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
            if(MHC_API_STATUS_OK == MDM_ENC_GetIndxFromSessionHandle (session_handle, &session_index))
            {
                f_enc_session_info[session_index].state = MDM_ENC_STATE_SESSION_SUSPENDED;
            }
            break;

        default:
            break;
    }

    MDM_LOG_FN_EXIT(0);
}

void HandleModuleEvents(MHC_API_HANDLE module_handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MDM_DECLARE_FUNCTION("HandleModuleEvents");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("HandleModuleEvents: event:0x%X handle:0x%X", event,module_handle));

    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            break;
        case MHC_API_EVENT_MODULE_TIMED_OUT:
            break;
        case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
            break;
        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
            break;
        case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
            break;
        case MHC_API_EVENT_MODULE_VERSION_CHANGED:
            break;
        case MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS:
        case MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS:
            break;
        case MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS:
            break;
        case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
            break;
        case MHC_API_EVENT_MODULE_MONITOR_NOTIFY_STATUS:
            break;
        case MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC:
            break;
        case MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND:
            break;
        case MHC_API_EVENT_MODULE_UPDATE_IN_PROGRESS:
            break;
        default:
            break;
    }

    MDM_LOG_FN_EXIT(0);
}

void HandleSectionEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MDM_DECLARE_FUNCTION("HandleSectionEvents");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("HandleSectionEvents: event:0x%X", event));

    switch(event)
    {
        case MHC_API_EVENT_SECTION_ACQUIRED:
            MDM_ENC_Handle_Section_Acquired(handle, payload);
            break;
    }

    MDM_LOG_FN_EXIT(0);
}

