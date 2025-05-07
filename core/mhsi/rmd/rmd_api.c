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
*  Project Name        :MHSI
*  Task/Module Name    :RMD
*  File Name           :rmd_api.c
*
*  Description         :This file will handle all functionality related IBSI RMD.
*
******************************************************************************/

#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "svmrmd.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "apiofs.h"
#include "diag_log.h"
#include "mhsi_log.h"
#include "ibsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "rmd_interface.h"
#include "rmd_internal.h"

#if 0
#define MHSI_DECLARE_FUNCTION(function) printf(function); printf("\n");
#define MHSI_LOG_PARAMS(message)  printf message; printf("\n");
#define MHSI_LOG_FN_ENTRY() printf("%s %d %d\n", __FILE__,__LINE__, OSGetTaskID());
#define MHSI_LOG_FN_EXIT(status) printf ("%s %d %d\n", __FILE__,__LINE__,status);
#define MHSI_LOG_EVENT(message)  printf message; printf("\n");
#define MHSI_LOG_INFO3(message) printf message; printf("\n");
#define MHSI_LOG_INFO2(message) printf message; printf("\n");
#define MHSI_LOG_INFO1(message) printf message; printf("\n");
#define MHSI_LOG_WARN(message) printf message; printf("\n");
#define MHSI_LOG_ERROR(message) printf message; printf("\n");
#define MHSI_LOG_MIL(message) printf message; printf("\n");
#define MHSI_LOG_FATAL(message) printf message; printf("\n");
#endif

#define SET_RMD_STATE(a)        f_rmd_complete_client_info.session_info.state = a; MHSI_LOG_INFO1(("SET_RMD_STATE: %d", a))
#define IS_SUSPEND_REQUIRED(a)  (((a == IBSI_RMD_STATE_SESSION_CREATED) || (a >=IBSI_RMD_STATE_SESSION_RESUME_IN_PROGRESS))? true: false)

/**** Static global variable Declarations ****/
static bool f_ibsi_rmd_init = false;
static IBSI_RMD_CLIENT_INFO f_rmd_complete_client_info;
IBSI_LANGUAGE_INFO f_lang_info={0};
/**** Static Function Declarations ****/
static void RMD_NotifySignalStatusChange(uint32_t xconn, SVM_RMD_SIGNAL_STATUS signal_status);
static void InitialiseClientData(void);
static IBSI_RMD_STATUS ReadRMDConfigFile(void);
static void RMD_NotifySignalStatusChange(uint32_t xconn, SVM_RMD_SIGNAL_STATUS signal_status);
static void RMD_NotifyConnectionChange(uint32_t xconn);
static IBSI_RMD_STATUS IBSI_RMD_Start(uint32_t xconn);
static void MHC_RMD_CallbackListener( uint32_t  user_context, MHC_API_HANDLE_TYPE handle_type, MHC_API_HANDLE handle,
                                                    MHC_API_EVENT event, MHC_API_TAG payload );
static void SuspendRMDSession( void );
static void SetDefaultSiLang(char *lang);
static void SetPreferredSiLang(char *lang);

/**** static Function Definitions ****/
static void MHC_RMD_CallbackListener(uint32_t user_context,
                                     MHC_API_HANDLE_TYPE handle_type,
                                     MHC_API_HANDLE      handle,
                                     MHC_API_EVENT       event,
                                     MHC_API_TAG         payload )
{
    MHSI_RMD_PL_MHC_CLIENT_EVENTS client_payload;
    MHSI_RMD_PL_MHC_SESSION_EVENTS session_payload;
    MHSI_RMD_PL_MHC_MODULE_EVENTS module_payload;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHC_RMD_CallbackListener");
    MHSI_LOG_FN_ENTRY();

    switch (handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
            client_payload.event = event;
            client_payload.handle = handle;
            status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_MHC_CLIENT_EVENTS, &client_payload, sizeof(client_payload));

            if ( status == MHSI_INT_STATUS_OK )
            {
                MHSI_LOG_INFO1(("MHSI_RMD_EV_MHC_CLIENT_EVENTS post successful"));
            }
            break;

        case MHC_API_HANDLE_TYPE_SESSION:
            session_payload.event = event;
            session_payload.handle = handle;
            session_payload.pl = (uint32_t)payload;
            status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_MHC_SESSION_EVENTS, &session_payload, sizeof(session_payload));

            if ( status == MHSI_INT_STATUS_OK )
            {
                MHSI_LOG_INFO1(("MHSI_RMD_EV_MHC_SESSION_EVENTS post successful"));
            }
            break;

        case MHC_API_HANDLE_TYPE_MODULE:
            module_payload.event = event;
            module_payload.handle = handle;
            status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_MHC_MODULE_EVENTS, &module_payload, sizeof(module_payload));

            if ( status == MHSI_INT_STATUS_OK )
            {
                MHSI_LOG_INFO1(("MHSI_RMD_EV_MHC_MODULE_EVENTS post successful"));
            }
            break;

        default:
            break;
    }

    MHSI_LOG_FN_EXIT(0);

    return;
}
void Action_RMD_MHC_Client_Events(int8_t* payload )
{
    MHSI_RMD_PL_MHC_CLIENT_EVENTS* pld = (MHSI_RMD_PL_MHC_CLIENT_EVENTS*)payload;

    MHSI_DECLARE_FUNCTION("Action_RMD_MHC_Client_Events");
    MHSI_LOG_FN_ENTRY();

    RMD_HandleClientEvents(pld->handle,pld->event,0);

    MHSI_LOG_FN_EXIT(0);
}

void Action_RMD_MHC_Session_Events(int8_t* payload )
{
    MHSI_RMD_PL_MHC_SESSION_EVENTS* pld = (MHSI_RMD_PL_MHC_SESSION_EVENTS*)payload;

    MHSI_DECLARE_FUNCTION("Action_RMD_MHC_Session_Events");
    MHSI_LOG_FN_ENTRY();

    RMD_HandleSessionEvents(pld->handle,pld->event,(MHC_API_TAG)pld->pl);

    MHSI_LOG_FN_EXIT(0);
}

void Action_RMD_MHC_Module_Events(int8_t* payload )
{
    MHSI_RMD_PL_MHC_MODULE_EVENTS* pld = (MHSI_RMD_PL_MHC_MODULE_EVENTS*)payload;

    MHSI_DECLARE_FUNCTION("Action_RMD_MHC_Module_Events");
    MHSI_LOG_FN_ENTRY();

    RMD_HandleModuleEvents(pld->handle,pld->event,0);

    MHSI_LOG_FN_EXIT(0);
}

static IBSI_RMD_STATUS IBSI_RMD_Start(uint32_t xconn)
{
    IBSI_RMD_STATUS status = IBSI_RMD_STATUS_OK;
    MHC_API_STATUS mhc_status;
    MHC_API_CLIENT_INFO client_info = {{0}};
    MHC_API_SESSION_INFO session_info = {0};
    MHC_API_SESSION_EXTRA_DATA session_extra_data[2];
    MHC_API_HANDLE client_handle = 0;

    MHSI_DECLARE_FUNCTION("IBSI_RMD_Start");
    MHSI_LOG_FN_ENTRY();

    memcpy(client_info.app_name, f_rmd_complete_client_info.client_info.client_name,
        MHC_API_MAX_APPLICATION_NAME_LENGTH);
    client_info.listener = MHC_RMD_CallbackListener;
    client_info.user_context = 0;

    MHSI_LOG_INFO1(("client_info.app_name:%s", client_info.app_name ));

    mhc_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
    f_rmd_complete_client_info.client_info.client_handle = (uint32_t)client_handle;

    MHSI_LOG_INFO1(("MHC_API_CLIENT_CreateClient returns:0x%X", mhc_status));
    if (mhc_status != MHC_API_STATUS_OK)
    {
        status = IBSI_RMD_STATUS_INIT_FAILED;
        return (status);
    }

    memset(&session_info, 0x00, sizeof(session_info));
    session_info.app_id = f_rmd_complete_client_info.cfg_info.app_id;
    session_info.app_pid = f_rmd_complete_client_info.cfg_info.app_pid;
    session_info.flags = (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC;
    session_info.max_open_files = f_rmd_complete_client_info.cfg_info.max_open_files;
    session_info.media_connection = xconn; /* Valid media connection obtained from MW */
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    session_info.flags |= MHC_API_SESSION_FLAG_OPEN_FILTER;
#endif

    session_info.extra_data_count   = 2U;
    session_extra_data[0].data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
    session_extra_data[0].data      = 0;
    session_extra_data[1].data_type = MHC_API_SESSION_DATA_TYPE_APP_BLOCK_SIZE;
    session_extra_data[1].data      = &f_rmd_complete_client_info.cfg_info.app_block_size;
    session_info.extra_data         = session_extra_data;

    mhc_status = MHC_API_SESSION_CreateSession(f_rmd_complete_client_info.client_info.client_handle,
        &(f_rmd_complete_client_info.session_info.session_handle), &session_info);

    MHSI_LOG_INFO1(("MHC_API_SESSION_CreateSession returns:0x%X", mhc_status));

    if (mhc_status != MHC_API_STATUS_OK)
    {
        status = IBSI_RMD_STATUS_INIT_FAILED;
        SET_RMD_STATE(IBSI_RMD_STATE_CLIENT_CREATED);
    }
     else
    {
        SET_RMD_STATE(IBSI_RMD_STATE_SESSION_CREATED);
        status = IBSI_RMD_STATUS_OK;
    }

	 MHSI_LOG_FN_EXIT(0);

     return status;
}

static void InitialiseClientData(void)
{
    MHSI_DECLARE_FUNCTION("InitialiseClientData");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("InitialiseClientData Entry"));

    SET_RMD_STATE(IBSI_RMD_STATE_NOT_INITIALISED);
    f_rmd_complete_client_info.curr_connection_value = XCONNECTION_HANDLE_INVALID;
    memset(&(f_rmd_complete_client_info.cfg_info), 0x00, sizeof(f_rmd_complete_client_info.cfg_info));
    memset(&(f_rmd_complete_client_info.session_info), 0x00, sizeof(f_rmd_complete_client_info.session_info));
    memset(&(f_rmd_complete_client_info.client_info), 0x00, sizeof(f_rmd_complete_client_info.client_info));
}

static IBSI_RMD_STATUS ReadRMDConfigFile(void)
{
    SYSTEMCONFIG_HANDLE config_handle;
    IBSI_RMD_STATUS rmd_status = IBSI_RMD_STATUS_OK;
    uint32_t name_len = MAX_CLIENT_NAME_LENGTH;
    uint32_t path_len = MAX_STORAGE_PATH_LENGTH;

    MHSI_DECLARE_FUNCTION("ReadRMDConfigFile");
    MHSI_LOG_FN_ENTRY();

    if (SYSTEMCONFIG_OpenFile( (char*)IBSI_RMD_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read rmd config file"));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto error;
    }

    if (SYSTEMCONFIG_GetStringValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                    IBSI_RMD_CLIENT_NAME, &name_len, &(f_rmd_complete_client_info.client_info.client_name[0])) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_CLIENT_NAME));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_APP_PID, &(f_rmd_complete_client_info.cfg_info.app_pid)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_APP_PID));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_APP_ID, &(f_rmd_complete_client_info.cfg_info.app_id)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_APP_ID));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                            IBSI_RMD_APP_BLOCK_SIZE, &(f_rmd_complete_client_info.cfg_info.app_block_size)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_APP_BLOCK_SIZE));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_MAX_OPEN_FILES, &(f_rmd_complete_client_info.cfg_info.max_open_files)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_MAX_OPEN_FILES));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetStringValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_STORAGE_PATH, &path_len, &(f_rmd_complete_client_info.cfg_info.storage_path[0])) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_STORAGE_PATH));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetStringValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_ACCESS_PATH, &path_len, &(f_rmd_complete_client_info.cfg_info.dcmp_path[0])) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_ACCESS_PATH));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_ALLOCATED_MEMORY, &(f_rmd_complete_client_info.cfg_info.max_memory_allocated)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_ALLOCATED_MEMORY));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_MAX_SCHEDULE_DEPTH_IN_HOURS, &(f_rmd_complete_client_info.cfg_info.max_schedule_depth)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_MAX_SCHEDULE_DEPTH_IN_HOURS));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

    if (SYSTEMCONFIG_GetIntegerValue( config_handle, IBSI_RMD_SUBFEATURE_CONFIG,
                                        IBSI_RMD_MIN_PRIORITY_SEGMENT_NUM, &(f_rmd_complete_client_info.cfg_info.min_priority_segment_num)) != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to read %s", IBSI_RMD_MIN_PRIORITY_SEGMENT_NUM));
        rmd_status = IBSI_RMD_STATUS_NOT_OK;
        goto exit;
    }

/* RMD is used only for IVP DTH */
#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
        f_rmd_complete_client_info.cfg_info.file_type = MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ;
#else /* Evo IBSI */
        f_rmd_complete_client_info.cfg_info.file_type = MHSI_INT_DECOMPRESSION_MANAGER_TYPE_ZLIB;
#endif

    SET_RMD_STATE(IBSI_RMD_STATE_INITIALISED);

    MHSI_LOG_INFO1(("app_pid=%d app_id=%d max_open_files=%d storage_path=%s access_path=%s total_memory(bytes):%d; schedule_depth=%d",
            f_rmd_complete_client_info.cfg_info.app_pid,
            f_rmd_complete_client_info.cfg_info.app_id,
            f_rmd_complete_client_info.cfg_info.max_open_files,
            f_rmd_complete_client_info.cfg_info.storage_path,
            f_rmd_complete_client_info.cfg_info.dcmp_path,
            f_rmd_complete_client_info.cfg_info.max_memory_allocated,
            f_rmd_complete_client_info.cfg_info.max_schedule_depth));

exit:
    SYSTEMCONFIG_CloseFile(config_handle);

error:
     MHSI_LOG_FN_EXIT(rmd_status);

    return rmd_status;
}

static void RMD_NotifySignalStatusChange(uint32_t xconn, SVM_RMD_SIGNAL_STATUS signal_status)
{
    MHSI_RMD_PL_SIGNAL_CHANGE payload;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("RMD_NotifySignalStatusChange");
    MHSI_LOG_FN_ENTRY();

    payload.signal_status = signal_status;
    payload.xconn = xconn;

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_SIGNAL_CHANGE, &payload, sizeof(payload));

    if ( status == MHSI_INT_STATUS_OK )
    {
        MHSI_LOG_INFO1(("MHSI_RMD_EV_SIGNAL_CHANGE post successful"));
    }

    MHSI_LOG_FN_EXIT(0);

    return;
}

void Action_RMD_SignalStatusChange(int8_t* payload )
{
    MHSI_RMD_PL_SIGNAL_CHANGE* pld = (MHSI_RMD_PL_SIGNAL_CHANGE*)payload;

    MHSI_DECLARE_FUNCTION("Action_RMD_SignalStatusChange");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Entry, in: %d %d curr_conn:%d" , pld->xconn,pld->signal_status,
        f_rmd_complete_client_info.curr_connection_value ));

    if (pld->xconn == f_rmd_complete_client_info.curr_connection_value)
    {
        switch (pld->signal_status)
        {
            case SVM_RMD_SIGNAL_STATUS_NOT_LOCKED:
                SuspendRMDSession();
                break;

            case SVM_RMD_SIGNAL_STATUS_LOCKED:
                RMD_ResumeSession(false);
                break;

            default:
                break;
        }
    }
}

static void RMD_NotifyConnectionChange(uint32_t xconn)
{
    MHSI_RMD_PL_CONNECTION_CHANGE payload;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("RMD_NotifyConnectionChange");
    MHSI_LOG_FN_ENTRY();

    payload.xconn = xconn;

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_CONNECTION_CHANGE, &payload, sizeof(payload));

    if ( status == MHSI_INT_STATUS_OK )
    {
        MHSI_LOG_INFO1(("MHSI_RMD_EV_SIGNAL_CHANGE post successful"));
    }

    MHSI_LOG_FN_EXIT(0);

    return;
}

void Action_RMD_Connection_Change(int8_t* payload )
{
    MHSI_RMD_PL_CONNECTION_CHANGE *pld = (MHSI_RMD_PL_CONNECTION_CHANGE*)payload;
    IBSI_RMD_STATUS status = IBSI_RMD_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("Action_RMD_Connection_Change");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Entry, in: %d curr_conn:%d " , pld->xconn, f_rmd_complete_client_info.curr_connection_value));

    if ((pld->xconn != f_rmd_complete_client_info.curr_connection_value) && (f_rmd_complete_client_info.curr_connection_value != XCONNECTION_HANDLE_INVALID ))
    {
        MHSI_LOG_INFO1(("Change in valid xconnection"));
        SuspendRMDSession();
        f_rmd_complete_client_info.curr_connection_value = pld->xconn;
    }
    else if ((pld->xconn != XCONNECTION_HANDLE_INVALID) && (f_rmd_complete_client_info.curr_connection_value == XCONNECTION_HANDLE_INVALID))
    {
        MHSI_LOG_INFO1(("Current xconnection is invalid"));
        f_rmd_complete_client_info.curr_connection_value = pld->xconn;
        if ((f_rmd_complete_client_info.client_info.client_handle == MHC_API_INVALID_HANDLE) &&
            (pld->xconn != XCONNECTION_HANDLE_INVALID))
        {
            status = IBSI_RMD_Start(pld->xconn);

            if (status != IBSI_RMD_STATUS_OK)
            {
                MHSI_LOG_ERROR(("RMD_NotifyConnectionChange Failed to start RMD collection" ));
            }
        }
        else
        {
            MHSI_LOG_INFO1(("Resume Session"));
            RMD_ResumeSession(true);
        }
    }
    else
    {
        /* Something wrong if we reach here. */
    }
}

static void SuspendRMDSession(void)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    MHSI_DECLARE_FUNCTION("SuspendRMDSession");
    MHSI_LOG_FN_ENTRY();

    if (IS_SUSPEND_REQUIRED(f_rmd_complete_client_info.session_info.state))
    {
        MHSI_LOG_INFO1(("Suspend Required; curr_state:%d", f_rmd_complete_client_info.session_info.state));
        if ((status = MHC_API_SESSION_SuspendSession(f_rmd_complete_client_info.session_info.session_handle)) == MHC_API_STATUS_OK)
        {
            MHSI_LOG_INFO1(("Suspend Request Success" ));
            SET_RMD_STATE(IBSI_RMD_STATE_SESSION_SUSPEND_IN_PROGRESS);
        }
        else
        {
            MHSI_LOG_INFO1(("Suspend Request Fails with status:0X%x",status ));
        }
    }
    else
    {
        MHSI_LOG_INFO1(("Suspend Not Required; curr_state:%d", f_rmd_complete_client_info.session_info.state));
    }

    MHSI_LOG_FN_EXIT(status);
}

/**** Extern Function Definitions ****/

IBSI_RMD_STATUS IBSI_RMD_API_Init(void)
{
    int32_t payload = 0;
    IBSI_RMD_STATUS ret_status = IBSI_RMD_STATUS_NOT_OK;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("IBSI_RMD_API_Init");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_INITIALISE, &payload, sizeof(payload));

    if ( status == MHSI_INT_STATUS_OK )
    {
        ret_status = IBSI_RMD_STATUS_OK;
        MHSI_LOG_INFO1(("MHSI_RMD_EV_INITIALISE post successful"));
    }

    MHSI_LOG_FN_EXIT(ret_status);

    return ( ret_status);
}

IBSI_RMD_STATUS Action_RMD_Initialise(void)
{
    IBSI_RMD_STATUS status = IBSI_RMD_STATUS_NOT_OK;
    MHC_API_TAG data = NULL;

    MHSI_DECLARE_FUNCTION("Action_RMD_Initialise");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("f_ibsi_rmd_init:%d", f_ibsi_rmd_init));

    if (!f_ibsi_rmd_init)
    {
        InitialiseClientData();

        status = ReadRMDConfigFile();

        if (status == IBSI_RMD_STATUS_OK)
        {
            MHC_API_Init(data);

            /* If ENC is up & running, register for signal status change notification with Core */
            APIRegisterRMDCallback(RMD_NotifySignalStatusChange, RMD_NotifyConnectionChange);

            f_ibsi_rmd_init = true;
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

void RMD_ResumeSession(bool is_new_connection)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("RMD_ResumeSession");
    MHSI_LOG_FN_ENTRY();

    if (f_rmd_complete_client_info.session_info.state == IBSI_RMD_STATE_SESSION_SUSPENDED)
    {
        MHSI_LOG_INFO1(("Session is in IBSI_RMD_STATE_SESSION_SUSPENDED "));
        if ( (is_new_connection) && (f_rmd_complete_client_info.curr_connection_value!=0))
        {
            status = MHC_API_SESSION_AssignConnection(f_rmd_complete_client_info.session_info.session_handle,
                f_rmd_complete_client_info.curr_connection_value);
            MHSI_LOG_INFO1(("MHC_API_SESSION_AssignConnection returns 0X%x", status));
        }
        else if (is_new_connection == true)
        {
            MHSI_LOG_INFO1(("is_new_connection:%d; f_rmd_complete_client_info.curr_connection_value:%d",
            is_new_connection, f_rmd_complete_client_info.curr_connection_value));
            status = MHC_API_STATUS_NOT_OK;
        }

        if ((status == MHC_API_STATUS_OK) &&
            (MHC_API_SESSION_ResumeSession(f_rmd_complete_client_info.session_info.session_handle) == MHC_API_STATUS_OK))
        {
            MHSI_LOG_INFO1(("MHC_API_SESSION_ResumeSession request successful"));
            SET_RMD_STATE(IBSI_RMD_STATE_SESSION_RESUME_IN_PROGRESS);
        }
    }
    else if (f_rmd_complete_client_info.session_info.state == IBSI_RMD_STATE_SESSION_CREATED)
    {
        SuspendRMDSession();
    }
    else
    {
        MHSI_LOG_INFO1(("Resume not doing curr_state:%d", f_rmd_complete_client_info.session_info.state));
    }

    MHSI_LOG_FN_EXIT(status);
}

void RMD_SetSessionState(IBSI_RMD_STATE state)
{
    SET_RMD_STATE(state);
}

void IBSI_RMD_API_SetPrefferedSiLang(char *lang)
{
    MHSI_RMD_LANGUAGE_CHANGE pld;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("IBSI_RMD_API_SetPrefferedSiLang");
    MHSI_LOG_FN_ENTRY();

    pld.is_preferred = true;
    memcpy(pld.lang,lang,3);

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_LANGUAGE_CHANGE, &pld, sizeof(pld));

    if ( status == MHSI_INT_STATUS_OK )
    {
        MHSI_LOG_INFO1(("MHSI_RMD_EV_LANGUAGE_CHANGE post successful"));
    }

    MHSI_LOG_FN_EXIT(0);
}

void SetPreferredSiLang(char *lang)
{

    MHSI_DECLARE_FUNCTION("SetPreferredSiLang");
    MHSI_LOG_FN_ENTRY();

#ifndef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if (f_lang_info.is_preferred_lang_set == true)
    {
        RMD_Set_AcquisitionState(IBSI_RMD_FILE_ACQUISITION_STATE_RESTART_IN_PROGRESS);
        RMD_StopAll(NULL);
    }
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

    memcpy(f_lang_info.preferred_lang,lang,3);
    f_lang_info.is_preferred_lang_set = true;

    MHSI_LOG_INFO1(("Preferred Lang Set:%c%c%c",f_lang_info.preferred_lang[0],f_lang_info.preferred_lang[1],
                                    f_lang_info.preferred_lang[2] ));

    MHSI_LOG_FN_EXIT(0);
}

void IBSI_RMD_API_SetDefaultSiLang(char *lang)
{
    MHSI_RMD_LANGUAGE_CHANGE pld;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("IBSI_RMD_API_SetDefaultSiLang");
    MHSI_LOG_FN_ENTRY();

    pld.is_preferred = false;
    memcpy(pld.lang,lang,3);

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_LANGUAGE_CHANGE, &pld, sizeof(pld));

    if ( status == MHSI_INT_STATUS_OK )
    {
        MHSI_LOG_INFO1(("MHSI_RMD_EV_LANGUAGE_CHANGE post successful"));
    }

    MHSI_LOG_FN_EXIT(0);
}

static void SetDefaultSiLang(char *lang)
{
    MHSI_DECLARE_FUNCTION("SetDefaultSiLang");
    MHSI_LOG_FN_ENTRY();

    if (f_lang_info.is_default_lang_set == true)
    {
        RMD_Set_AcquisitionState(IBSI_RMD_FILE_ACQUISITION_STATE_RESTART_IN_PROGRESS);
        RMD_StopAll(NULL);
    }

    memcpy(f_lang_info.default_lang,lang,3);
    f_lang_info.is_default_lang_set = true;

    MHSI_LOG_INFO1(("Default Lang Set:%c%c%c",f_lang_info.default_lang[0],f_lang_info.default_lang[1],
                                    f_lang_info.default_lang[2] ));

    MHSI_LOG_FN_EXIT(0);
}

void Action_RMD_ProcessLanguageChange(int8_t* payload )
{
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    char rmd_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    UBYTE isNotify = TRUE;
#endif

    MHSI_DECLARE_FUNCTION("Action_RMD_ProcessLanguageChange");
    MHSI_LOG_FN_ENTRY();

    MHSI_RMD_LANGUAGE_CHANGE* pld = (MHSI_RMD_LANGUAGE_CHANGE*) payload;

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if(f_lang_info.is_preferred_lang_set == 0)
    {
        isNotify = FALSE;
    }
#endif

    if (pld->is_preferred == true)
    {
        SetPreferredSiLang(pld->lang);
    }
    else
    {
        SetDefaultSiLang(pld->lang);
    }
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if(isNotify)
    {
        RMD_GetCurrentDirectoryDBName(rmd_db_name);
        RMD_NotifyNewDB(rmd_db_name, IBSI_DB_LANG_CHANGE);
    }
#endif

    MHSI_LOG_FN_EXIT(0);
}

void RMD_GetStoragePath(char* path)
{
    strcpy(path,f_rmd_complete_client_info.cfg_info.storage_path);
}

void RMD_GetAccessPath(char* path)
{
    strcpy(path,f_rmd_complete_client_info.cfg_info.storage_path);
    sprintf(path, "%s%s",path,f_rmd_complete_client_info.cfg_info.dcmp_path);
}

MHSI_INT_DECOMPRESSION_MANAGER_TYPE RMD_GetFileFormat(void)
{
    return f_rmd_complete_client_info.cfg_info.file_type;
}

MHC_API_HANDLE RMD_GetSessionHandle(void)
{
    return f_rmd_complete_client_info.session_info.session_handle;
}

int32_t RMD_GetMaxFilesOpen(void)
{
    return f_rmd_complete_client_info.cfg_info.max_open_files;
}

uint32_t RMD_GetTotalMemoryAllocated(void)
{
    return f_rmd_complete_client_info.cfg_info.max_memory_allocated;
}

uint32_t RMD_GetMaxScheduleDepth(void)
{
    return f_rmd_complete_client_info.cfg_info.max_schedule_depth;
}

void RMD_GetPreferredSiLang(char *lang)
{
    if (f_lang_info.is_preferred_lang_set == true)
    {
        memcpy(lang, f_lang_info.preferred_lang, 3);
    }
}

void RMD_GetDefaultSiLang(char *lang)
{
    if (f_lang_info.is_default_lang_set == true)
    {
        memcpy(lang, f_lang_info.default_lang,3);
    }
}

uint32_t RMD_GetMinPrioritySegmentNum(void)
{
    return f_rmd_complete_client_info.cfg_info.min_priority_segment_num;
}

