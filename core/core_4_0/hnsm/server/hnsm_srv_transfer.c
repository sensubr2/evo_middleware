/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdint.h>

#if (defined ENABLE_SYNC_AND_GO)
#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"

#include "parambagtypes.h"
#include "parambagapi.h"

/* MSP Headers */
//#include "list.h"
#include "mspif.h"

#include "navitypes.h"
#include "naviapi.h"

/* System common headers */
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_upnp.h"
#include "apicommon.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coredbg.h"
#include "ca_core.h"
#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "sac_support.h"

/* Component Includes */
#include "coredbg.h"
#include "content_util.h"

#include "svm_remote_device.h"
#include "svm_client.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_log.h"

#include "sac_support.h"
#include "api_upnp.h"
#ifndef ENABLE_VWS_SUPPORT
#include "ums_dm_mw_if.h"
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_session.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#include "hnsm_srv_transfer.h"

#define INVALID_SESSION_HANDLE          (0)

/* Masks for setting the MSP settings related structures for PDL/Transcode/transfer settings.*/
typedef enum _SETTINGS_COMMIT_MASK
{
    COMMIT_NONE_MASK                    = 0x0000,
    COMMIT_MAX_RETRIES_MASK             = 0x0001,
    COMMIT_MAX_SESSION_ALLOWED_MASK     = 0x0002,
    COMMIT_MODE_MASK                    = 0x0004,
    COMMIT_NOTIFY_FREQ_SIZE_MASK        = 0x0008,
    COMMIT_MIN_NOTIFY_FREQ_TIME_MASK    = 0x0010,
    COMMIT_MAX_NOTIFY_FREQ_TIME_MASK    = 0x0020,
    COMMIT_RETRY_FAILED_FLAG_MASK               = 0x0040,
    COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK   = 0x0080,
    COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS        = 0x0100,
    COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS        = 0x0200,
    COMMIT_UPDATE_LIST_POSITION_ON_START       = 0x0400
}SETTINGS_COMMIT_MASK;

/* enumeration of different session operations. */
typedef enum _E_HNSMS_TRANSFER_OPERATION
{
    E_HNSMS_TRANSFER_OPERATION_START,
    E_HNSMS_TRANSFER_OPERATION_PAUSE,
    E_HNSMS_TRANSFER_OPERATION_STOP
} E_HNSMS_TRANSFER_OPERATION;

/* The settings related to all the sessions */
typedef struct _HNSMS_TRANSFER_SETTINGS
{
    ULONG       max_retries;
    ULONG       max_sesions_allowed;
    MSP_MODE    mode;
    ULONG       notification_frequency_size;
    ULONG       min_notification_frequency_time;
    ULONG       max_notification_frequency_time;
    ULONG       commit_mask;
    ULONG       retry_delay_after_max_retries;
    ULONG       max_active_transfer_session;
    UBYTE       retry_failed_flag;
    UBYTE       list_position_on_start;
}HNSMS_TRANSFER_SETTINGS;


/* Transfer session config parameteres */
typedef struct _HNSMS_TRANSFER_CONFIG
{
    CONTEXT_ID  context_id;
    UBYTE       content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    ULONG       offset;
}HNSMS_TRANSFER_CONFIG;

/* Session config, used for session creation */
typedef struct _HNSMS_MEDIA_SESSION_CONFIG
{
    MEDIA_SESSION_TYPE session_type;

    union SESSION_CONFIG_UNION
    {
        HNSMS_TRANSFER_CONFIG transfer;
    }type;
}HNSMS_MEDIA_SESSION_CONFIG;

/*
    This structure is the collection of session properties that remain unchanged
    during the lifetime of the session.
*/
typedef struct _HNSMS_TRANSFER_INFO
{
    MEDIA_SESSION_HANDLE    session_id;
    XPROGRAM_ID         xprogram_id;
    ULONG                   session_type;
}HNSMS_TRANSFER_INFO;


/* Session filter */
typedef struct _HNSMS_SESSION_LIST_FILTER
{
    SESSION_FILTER  filter_type;
    SESSION_SORT_ORDER  sort_order;
    ULONG session_type;
}HNSMS_TRANSFER_LIST_FILTER;


/* Payload format of MSP Notification */
typedef struct _MSP_REASON_PAYLOAD {

    MSP_NOTIFY_REASON    reason; /* MSP Event */
    union
    {
        MSP_SESSION_PROGRESS_PAYLOAD progress_info; /* PDL payload info  */
        MSP_SESSION_ACTIVE_SUMMARY session_summary_info; /* Session Summary info*/
        MSP_REORDER_PAYLOAD reorder_info; /* Reorder transcode info*/
        ULONG status_info; /* Default info for all other events*/
    }info;

}MSP_REASON_PAYLOAD;

/* pdl */
/* Payload for session status event */
typedef struct _HNSMS_PL_SESSION_STATUS
{
    ULONG   xtv_program_id;
    ULONG   session_type;
    MEDIA_SESSION_HANDLE identifier;    /* Session handle */
    MSP_REASON_PAYLOAD reason_payload;  /* Reason payload */
}HNSMS_PL_SESSION_STATUS;


/* Session status handler */
typedef void
    (*HNSMS_TransferSessionStatusHandler)(ULONG session_id, ULONG reason, ULONG xtv_program_id, ULONG data_param1, ULONG data_param2,
                            ULONG data_param3, ULONG data_param4);
/* Session status calback */
typedef void (*HNSMS_TransferSessionStatusCB)(void);

/**************************************************************************************
                                    GLOBALS
 **************************************************************************************/
static List                 f_session_handle_list   = NULL;
static HNSMS_TRANSFER_LIST_FILTER   f_session_list_filter       = {0};
static MSP_VIEW_HANDLE  f_view_handle           = 0;
static BOOLEAN f_hnsms_is_registered_to_msp = FALSE;
static HNSMS_TransferSessionStatusHandler f_hnsms_notify_session_status_handler = NULL;
static HNSMS_TransferSessionStatusCB f_hnsms_session_status_cb = NULL;


/**************************************************************************************
                                STATIC FUNCTIONS DECLARATION
 **************************************************************************************/
static void
    HNSMS_Transfer_HandleSessionNotification( MSP_NOTIFY_PAYLOAD *payload);

static HNSM_INT_STATUS
    CreateSessionList(HNSMS_TRANSFER_LIST_FILTER* list_filter, List* list);

static BOOLEAN
    isEqualSessionFilter( HNSMS_TRANSFER_LIST_FILTER* filter1,  HNSMS_TRANSFER_LIST_FILTER* filter2);

static ULONG HNSMS_Transfer_CreateViewHandle ( HNSMS_TRANSFER_LIST_FILTER* list_filter,
     MSP_VIEW_HANDLE *view_handle, BOOL* reording_allowed);
/*Registering the Callback function with MSP to get session notifications*/
static HNSM_INT_STATUS HNSMS_Transfer_RegisterCallback(void);
static ULONG HNSMS_Transfer_CreateViewHandle ( HNSMS_TRANSFER_LIST_FILTER* list_filter,
     MSP_VIEW_HANDLE *view_handle, BOOL* reording_allowed);


HNSM_INT_STATUS HNSMS_Transfer_GetSettings(HNSMS_TRANSFER_SETTINGS* pdl_settings);
HNSM_INT_STATUS HNSMS_Transfer_SetSettings( HNSMS_TRANSFER_SETTINGS* pdl_settings);
HNSM_INT_STATUS HNSMS_Transfer_CreateSession( HNSMS_MEDIA_SESSION_CONFIG*   session_config, MEDIA_SESSION_HANDLE*   session_handle);
HNSM_INT_STATUS
    HNSMS_Transfer_PerformSessionOperation( MEDIA_SESSION_HANDLE    session_handle,
                                          E_HNSMS_TRANSFER_OPERATION        session_operation,
                                          ULONG                 operation_option);
HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionProperty( MEDIA_SESSION_HANDLE session_handle,
                                     SESSION_PROPERTY       property,
                                     ULONG*             property_value);
HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionInfo(HNSMS_TRANSFER_INFO* session_info);
HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionList( HNSMS_TRANSFER_LIST_FILTER*  list_filter,
                                  List*             list);
HNSM_INT_STATUS
    HNSMS_Transfer_DestroySessionList( HNSMS_TRANSFER_LIST_FILTER* list_filter);
HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionID(  LOCATOR*              xtv_event_locator,
                               MEDIA_SESSION_HANDLE*    session_handle,
                                MEDIA_SESSION_QUERY_TYPE session_query_type);

HNSM_INT_STATUS HNSMS_Transfer_Handler( void* payload);
static HNSM_INT_STATUS HNSMS_Transfer_ProcessTransferSessionEvent( MSP_REASON_PAYLOAD* transfer_payload);

void HNSMS_Transfer_SetStatusCallback( HNSMS_TransferSessionStatusCB callback);
void HNSMS_Transfer_GetSessionHandleFromXProgId( XPROGRAM_ID xprog_id,
                               MEDIA_SESSION_HANDLE *media_session_handle);
void HNSMS_Transfer_DestroyAllSession( MEDIA_SESSION_TYPE session_type, MEDIA_SESSION_DESTROY_OPTION destroy_option);
void HNSMS_Transfer_RegisterSessionStatusHandler( HNSMS_TransferSessionStatusHandler handler);

BOOLEAN HNSMS_Transfer_IsRegisteredToMsp(void);
/**************************************************************************************
                                EXTERNAL FUNCTIONS
 **************************************************************************************/
/* Function used to register and de-register the handler for Session events */
void HNSMS_Transfer_RegisterSessionStatusHandler( HNSMS_TransferSessionStatusHandler handler)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_RegisterSessionStatusHandler"));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_RegisterSessionStatusHandler: Input: Handler - Address = 0x%x", handler));
    f_hnsms_notify_session_status_handler = handler;
}

static HNSM_INT_STATUS HNSMS_Transfer_ProcessTransferSessionEvent( MSP_REASON_PAYLOAD* transfer_payload)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_ProcessTransferSessionEvent"));

    if (transfer_payload != NULL )
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_ProcessTransferSessionEvent reason:%d ", transfer_payload->reason));
    }

    return HNSM_INT_STATUS_OK;
}


HNSM_INT_STATUS HNSMS_Transfer_GetSettings(HNSMS_TRANSFER_SETTINGS* settings)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    CDL_PROGRESS_PARAMS progress_params = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSettings"));

    if (settings != NULL)
    {
        status = MSP_GetProperty(E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS, &(settings->max_sesions_allowed));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS status = %d "
            "Output: Max Sessions Allowed = %ld", status, settings->max_sesions_allowed));

        status |= MSP_GetProperty(E_MSP_PROP_RETRY_COUNT, &(settings->max_retries));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_RETRY_COUNT  status = %d "
            "Output: Max retries = %ld", status, settings->max_retries));

        status |= MSP_GetProperty(E_MSP_PROP_DLD_PRG_PARAMS, &(progress_params));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_DLD_PRG_PARAMS status = %d "
            "Output: Progress Params: Byte Granularity = %ld Min Notify Interval = %ld Max Notify Interval = %ld",
            status, progress_params.byte_granularity, progress_params.min_notify_time_interval,
            progress_params.max_notify_time_interval));

        settings->notification_frequency_size = progress_params.byte_granularity;
        settings->min_notification_frequency_time = progress_params.min_notify_time_interval;
        settings->max_notification_frequency_time = progress_params.max_notify_time_interval;

        status |= MSP_GetProperty(E_MSP_PROP_MODE, &(settings->mode));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_MODE status = %d. Output: Mode = %ld",
            status, settings->mode));

        status |= MSP_GetProperty(E_MSP_PROP_INC_RETRY_FAILED, &(settings->retry_failed_flag));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_INC_RETRY_FAILED "
            "status = %d. Output: flag = %ld", status, settings->retry_failed_flag));

        status |= MSP_GetProperty(E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,
                        &(settings->retry_delay_after_max_retries));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings: MSP_GetProperty E_MSP_PROP_DELAY_AFTER_MAX_RETRIES "
            "status = %d. Output: delay = %ld", status, settings->retry_delay_after_max_retries));
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"GetSettings:. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GetSettings:, return status = %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

HNSM_INT_STATUS HNSMS_Transfer_SetSettings(
                                HNSMS_TRANSFER_SETTINGS* settings)
{
    HNSM_INT_STATUS              status          = HNSM_INT_STATUS_OK;
    CDL_PROGRESS_PARAMS progress_params = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_SetSettings"));

    if (settings != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: Input: commit_mask = 0x%x ", settings->commit_mask));

        if (settings->commit_mask & COMMIT_RETRY_FAILED_FLAG_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_INC_RETRY_FAILED, &(settings->retry_failed_flag));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_INC_RETRY_FAILED"
                "retry_failed_flag = %d status = %d", settings->retry_failed_flag, status));
        }

        if (settings->commit_mask & COMMIT_MAX_SESSION_ALLOWED_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS, &(settings->max_sesions_allowed));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS "
                "max_sesions_allowed = %ld status = %d", settings->max_sesions_allowed, status));
        }

        if (settings->commit_mask & COMMIT_MAX_RETRIES_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &(settings->max_retries));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_RETRY_COUNT "
                "max_retries = %ld status = %d", settings->max_retries, status));
        }

        if ((settings->commit_mask & COMMIT_NOTIFY_FREQ_SIZE_MASK)
                || (settings->commit_mask & COMMIT_MIN_NOTIFY_FREQ_TIME_MASK)
                || (settings->commit_mask & COMMIT_MAX_NOTIFY_FREQ_TIME_MASK))
        {
            progress_params.byte_granularity = settings->notification_frequency_size;
            progress_params.min_notify_time_interval = settings->min_notification_frequency_time;
            progress_params.max_notify_time_interval = settings->max_notification_frequency_time;

            status |= MSP_SetProperty(E_MSP_PROP_DLD_PRG_PARAMS, &(progress_params));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_DLD_PRG_PARAMS "
                "byte_granularity = %ld min_notify_time_interval = %ld max_notify_time_interval = %ld status = %d",
                progress_params.byte_granularity, progress_params.min_notify_time_interval,
                progress_params.max_notify_time_interval, status));
        }

        if (settings->commit_mask & COMMIT_MODE_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MODE, &(settings->mode));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_MODE mode =%ld status = %d",
                settings->mode, status));
        }

        if (settings->commit_mask & COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,
                            &(settings->retry_delay_after_max_retries));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_PROP_DELAY_AFTER_MAX_RETRIES "
                "delay = %ld status = %d", settings->retry_delay_after_max_retries, status));
        }

        if (settings->commit_mask & COMMIT_UPDATE_LIST_POSITION_ON_START)
        {
            status |= MSP_SetProperty(E_MSP_UPDATE_LIST_POSITION_ON_START,
                            &(settings->list_position_on_start));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty E_MSP_UPDATE_LIST_POSITION_ON_START "
                "list_position_on_start = %ld status = %d", settings->list_position_on_start, status));
        }

        if (settings->commit_mask & COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS,
                            &(settings->max_active_transfer_session));
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: MSP_SetProperty COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS "
                "max_active_transfer_session = %ld status = %d", settings->max_active_transfer_session, status));
       }
    }
    else
    {
        status = HNSM_INT_STATUS_NOT_OK;
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SetSettings:. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SetSettings: return status = %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

HNSM_INT_STATUS HNSMS_Transfer_CreateSession(
                                    HNSMS_MEDIA_SESSION_CONFIG*  session_config,
                                    MEDIA_SESSION_HANDLE* session_handle)
{
        HNSM_INT_STATUS  status  = HNSM_INT_STATUS_NOT_OK;
        SESSION_INIT_INFO   session_init_info = {0};

        HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_CreateSession"));

        if ((session_config != NULL) && (session_handle != NULL))
        {
            session_init_info.session_type  = (MEDIA_SESSION_TYPE)session_config->session_type;
            switch (session_init_info.session_type)
            {
                case E_TRANSFER_MEDIA_SESSION:
                    memcpy((UBYTE *)session_init_info.type.transfer.src_content_identifier,
                        (UBYTE *)session_config->type.transfer.content_id,
                        EPGE_MAX_LOCATOR_URI_LENGTH);
                    session_init_info.type.transfer.context_id = session_config->type.transfer.context_id;
                    session_init_info.type.transfer.offset = session_config->type.transfer.offset;
                    session_init_info.type.transfer.client_id = MSP_CLIENT_ID_HNSM_SRV_TRANSFER;
                    status = HNSM_INT_STATUS_OK;
                    break;

                case E_UNDEFINED_MEDIA_SESSION: /* No Break- Fall Through */
                default:
                    break;
            }

            if (status == HNSM_INT_STATUS_OK)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_CreateSession with Params: Session Init Info and context Handle = 0"));
                /* Second argument is Session context handle and is currently not supported, pass 0 */
                status = MSP_CreateSession(&session_init_info, 0, session_handle);

          // HNSMS_UpdateSessionState(session ,E_HNSMS_SESSION_STATE_STARTING) ;
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_CreateSession returned. Status = %d, Output: Session Handle = %ld", status, *session_handle));
            }
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"ERROR: Null Params Passed"));
        }

        if (status == MSP_STATUS_ASYNC)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP return status = MSP_STATUS_ASYNC"));
            status = HNSM_INT_STATUS_OK;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"return status = %d", status));
        HNSM_LOG_FN_EXIT();
        return status;
}

/* vedha : this is for suspend and resume */
HNSM_INT_STATUS HNSMS_Transfer_PerformSessionOperation(
                                        MEDIA_SESSION_HANDLE    session_handle,
                                        E_HNSMS_TRANSFER_OPERATION session_operation,
                                        ULONG  operation_option)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    ULONG session_type = E_UNDEFINED_MEDIA_SESSION;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_PerformSessionOperation"));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Input: Session Handle = %ld, \
        Session Operation = %ld, Operation Option = %ld", session_handle, \
        session_operation, operation_option));

    switch(session_operation)
    {
        case E_HNSMS_TRANSFER_OPERATION_START:
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_StartSession with Params: Handle = %ld and Option = %ld", \
                        session_handle, operation_option));

            status = MSP_StartSession(session_handle,
                                     (MEDIA_SESSION_START_OPTION)operation_option);

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_StartSession returned. Status = %d", status));
            break;

        case E_HNSMS_TRANSFER_OPERATION_PAUSE:
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_StopSession with Params: Handle = %ld and Option = %ld",
            session_handle, operation_option));

            if ((operation_option == E_SUSPEND_REASON_INSUFFICIENT_CREDIT) ||
            (operation_option == E_SUSPEND_REASON_IPPV_SLOT_FULL))
            {
                status = MSP_StopSessionEx(session_handle, operation_option);
            }
            else
            {
                status = MSP_StopSession(session_handle);
            }

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_StopSession returned. Status = %d", status));
            break;

        case E_HNSMS_TRANSFER_OPERATION_STOP:
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_DestroySession with Params: Handle = %ld and Option = %d" \
                "operation_option ", session_handle));

            status = MSP_GetMediaSessionProperty(session_handle, E_SESSION_PROP_TYPE, &session_type);

            switch (session_type)
            {
                case E_CDL_MEDIA_SESSION:
                    status = MSP_DestroySession(session_handle,E_SESSION_DESTROY_REMOVE_HISTORY);
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_DestroySession status [%ld]", status));
                    break;

                case E_TRANSFER_MEDIA_SESSION:  /* No break*/
                case E_UNDEFINED_MEDIA_SESSION: /* No break*/

                default:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_DestroySession not supported session_type [%ld]", session_type));
                    status = HNSM_INT_STATUS_NOT_OK;
                    break;
            }

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_DestroySession returned. Status = %d", status));
            break;

        default:
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"ERROR: Unkown Operation Type"));
            status = HNSM_INT_STATUS_NOT_OK;
        break;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"status = %d", status));

    if(status == MSP_STATUS_ASYNC)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP return status = MSP_STATUS_ASYNC"));
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"return status = %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}


HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionProperty( MEDIA_SESSION_HANDLE session_handle,
                                     SESSION_PROPERTY       property,
                                     ULONG*             property_value)
    {
        HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
        HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSessionProperty"));
        if (property_value != NULL)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_GetMediaSessionProperty with Params: Handle = %ld, Property = %ld", \
                        session_handle, property));

            status = MSP_GetMediaSessionProperty(session_handle,
                                                property,
                                                property_value);

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_GetMediaSessionProperty returned. Status = %d, Output: Property Value = %ld", \
                        status, *property_value));
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_GetSessionProperty. ERROR: Null Params Passed"));
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionProperty, return status = %d", status));
        HNSM_LOG_FN_EXIT();
        return status;
    }


HNSM_INT_STATUS HNSMS_Transfer_GetSessionInfo( HNSMS_TRANSFER_INFO* session_info)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    MEDIA_SESSION_HANDLE session_handle  = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSessionInfo"));

    if (session_info != NULL)
    {
        session_handle = session_info->session_id;

        status = MSP_GetMediaSessionProperty(session_handle,
                                            E_SESSION_PROP_TYPE,
                                            &(session_info->session_type));

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_GetMediaSessionProperty returned. Input: Session Handle = %ld "
            "status = %d, Output: Type = %ld", session_handle,status, session_info->session_type));

        status |= MSP_GetMediaSessionProperty(session_handle,
                                            E_SESSION_PROP_PROG_ID,
                                            &(session_info->xprogram_id));

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_GetMediaSessionProperty returned. status = %d, Output: Type = %ld",
                    status, session_info->xprogram_id));
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_GetSessionInfo. ERROR: Null Params Passed"));
    }

    HNSM_LOG_FN_EXIT();
    return status;
}


HNSM_INT_STATUS HNSMS_Transfer_GetSessionList( HNSMS_TRANSFER_LIST_FILTER*  list_filter, List*  list)
{
    HNSM_INT_STATUS status      = HNSM_INT_STATUS_NOT_OK;
    BOOLEAN is_equal    = FALSE;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSessionList"));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionList: Input: List Filter Address = 0x%x, O"
        "utParam: List - Address = 0x%x", list_filter, list));

    if ((list_filter != NULL) && (list != NULL))
    {
        is_equal = isEqualSessionFilter(list_filter,
                                        &f_session_list_filter);

        if((is_equal == TRUE) && (f_session_handle_list != NULL))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionList: Is Equal = TRUE and Session Handle"
                " List is Not NULL. Set the Existing List as Output"));
            *list   = f_session_handle_list;
            status  = HNSM_INT_STATUS_OK;
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionList: Is Equal = FALSE or Session "
                "Handle List is NULL.  Creating the List"));
            status = CreateSessionList(list_filter, list);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_GetSessionList. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionList, return status = %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}


HNSM_INT_STATUS HNSMS_Transfer_DestroySessionList( HNSMS_TRANSFER_LIST_FILTER* list_filter)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_DestroySessionList"));
    HNSM_LOG_FN_ENTRY();

    MSP_DestroySessionViewHandle(f_view_handle);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"returned MSP_DestroySessionViewHandle with Params: Handle = %ld", f_view_handle));

    memset(&f_session_list_filter, 0, sizeof(HNSMS_TRANSFER_LIST_FILTER));

    List_Delete(f_session_handle_list);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"List_Delete returned List_Delete with Param: List = 0x%x", f_session_handle_list));

    f_session_handle_list   = NULL;
    f_view_handle           = 0;
    HNSM_LOG_FN_EXIT();
    return HNSM_INT_STATUS_OK;
}


HNSM_INT_STATUS
    HNSMS_Transfer_GetSessionID(  LOCATOR*  xtv_event_locator,
                               MEDIA_SESSION_HANDLE*    session_handle,
                                MEDIA_SESSION_QUERY_TYPE session_query_type)
{
    MEDIA_SESSION_QUERY_INFO query   = {0};
    MEDIA_SESSION_HANDLE handle  = INVALID_HANDLE_VALUE;
    HNSM_INT_STATUS status  = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSessionID"));
    HNSM_LOG_FN_ENTRY();

    if(xtv_event_locator != NULL && session_handle != NULL)
    {
        if(xtv_event_locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,": Input: XTV Event Locator - Program Id = %ld", \
                        xtv_event_locator->loc.xtv_prog_id));

            query.query_type    = session_query_type;
            query.type.prog_id = xtv_event_locator->loc.xtv_prog_id;

            MSP_FindSession(query, &handle);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_FindSession returned. Output: Handle = %ld", handle));
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"NOTICE: Locator Type is Not XTV"));
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,".ERROR: Null Params Passed"));
    }

    if(handle != INVALID_HANDLE_VALUE)
    {
        *session_handle = handle;
        status = HNSM_INT_STATUS_OK;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session_handle = %d", *session_handle));
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO,"NOTICE: Session Not Found"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"return  status = %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

BOOLEAN HNSMS_Transfer_IsRegisteredToMsp(void)
{
    return f_hnsms_is_registered_to_msp;
}

/**************************************************************************************
                                 INTERNAL FUNCTIONS
 **************************************************************************************/
HNSM_INT_STATUS HNSMS_Transfer_Handler( void* payload)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_PL_SESSION_STATUS* session_payload  = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_Handler"));
    HNSM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        session_payload = (HNSMS_PL_SESSION_STATUS*)payload;

        if ((f_hnsms_session_status_cb != NULL) && (session_payload->reason_payload.reason == E_MSP_NOTIFY_SESSION_COMPLETED))
        {
            f_hnsms_session_status_cb();
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_Handler: Input: Payload -XTV Prog ID =%ld,"
                  "id = %d, reason = %d, session_type = %d",
                    session_payload->xtv_program_id,
                    session_payload->identifier,
                    session_payload->reason_payload.reason,
                    session_payload->session_type));

        switch (session_payload->session_type)
        {
            case E_TRANSFER_MEDIA_SESSION:
            {
                status = HNSMS_Transfer_ProcessTransferSessionEvent(&session_payload->reason_payload);
                break;
            }

            case E_UNDEFINED_MEDIA_SESSION: /* No Break */
            default:
                break;
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_Handler. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_Handler: Return status = [%d]",status));
    return HNSM_INT_STATUS_OK;
}


void HNSMS_Transfer_Initialize(void)
{
    MSP_STATUS  status  = MSP_STATUS_ERR;

    CLIENT_SESSION_SETTINGS client_session_settings = {0};
    HNSMS_TRANSFER_SETTINGS settings = {0};

    CLIENT_GetDefaultSessionSettings (&client_session_settings);
    settings.max_active_transfer_session = client_session_settings.max_active_transfer_session;
    settings.commit_mask |= COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS;
    settings.list_position_on_start = TRUE;
    settings.commit_mask |= COMMIT_UPDATE_LIST_POSITION_ON_START;
    settings.mode = E_MSP_MODE_AUTOMATIC;
    settings.commit_mask |= COMMIT_MODE_MASK;

    status = HNSMS_Transfer_SetSettings(&settings);
    status |= HNSMS_Transfer_RegisterCallback();    /* pdl */
}

void HNSMS_Transfer_UnInitialize(void)
{
    MSP_STATUS status = MSP_STATUS_ERR;

    status = MSP_RegNotifyFunc(MSP_CLIENT_ID_HNSM_SRV_TRANSFER,
                               NULL,
                               NULL,
                               NULL);

    if (status == MSP_STATUS_OK)
    {
        f_hnsms_is_registered_to_msp = FALSE;
    }
    else
    {
        f_hnsms_is_registered_to_msp = TRUE;
    }
}


void HNSMS_Transfer_SetStatusCallback( HNSMS_TransferSessionStatusCB callback)
{
    f_hnsms_session_status_cb = callback;
}

void HNSMS_Transfer_GetSessionHandleFromXProgId( XPROGRAM_ID xprog_id,  MEDIA_SESSION_HANDLE *media_session_handle)
{
    MEDIA_SESSION_QUERY_INFO media_session_query = {0};
    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_GetSessionHandleFromXProgId"));

    media_session_query.query_type = E_QUERY_BY_XPROGRAM_ID;
    media_session_query.type.prog_id = xprog_id;
    MSP_FindSession(media_session_query, media_session_handle);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_GetSessionHandleFromXProgId : xprog_id[%d]  media_session_handle[%d]",
        xprog_id, *media_session_handle));
}

void HNSMS_Transfer_DestroyAllSession( MEDIA_SESSION_TYPE session_type,
     MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    HNSMS_TRANSFER_LIST_FILTER session_list_filter = {0};
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    List session_list = 0;
    ULONG session_list_size = 0;
    ULONG session_index = 0;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_DestroyAllSession"));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_DestroyAllSession: session_type = %d, suspend_reason = %d",
        session_type, destroy_option));
    session_list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
    session_list_filter.session_type = session_type;

    status = HNSMS_Transfer_GetSessionList(&session_list_filter, &session_list);
    session_list_size = List_GetNumberOfItems(session_list);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_DestroyAllSession:  session_list_size = %d", session_list_size));
    if ((status == HNSM_INT_STATUS_OK) && (session_list_size > 0))
    {
        for (session_index = 0; session_index < session_list_size; session_index++)
        {
            session_handle = (MEDIA_SESSION_HANDLE)List_GetDataAtIndex(session_list,
                session_index);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_DestroyAllSession: session_handle = %ld", session_handle));
            if (session_handle != INVALID_HANDLE_VALUE)
            {
                MSP_DestroySession(session_handle, destroy_option);
            }
        }
        HNSMS_Transfer_DestroySessionList(&session_list_filter);
    }
}


/**************************************************************************************
                                    STATIC FUNCTIONS
 **************************************************************************************/
static void HNSMS_Transfer_HandleSessionNotification( MSP_NOTIFY_PAYLOAD *payload)
{
    HNSMS_PL_SESSION_STATUS   session_payload = {0};
    HNSMS_TRANSFER_INFO  session_info = {0};
    MSP_STATUS  msp_status  = MSP_STATUS_ERR;
    MSP_SESSION_PROGRESS_PAYLOAD* progress_payload = NULL;
    MSP_SESSION_ACTIVE_SUMMARY* summary_payload = NULL;
    MSP_REORDER_PAYLOAD* reorder_payload = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_HandleSessionNotification"));

    if(payload != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Input: Payload - Identifier = %ld, Reason = %ld, Data = %ld", \
            payload->identifier, payload->reason, payload->data));

        /* Session status common info and reason info are filled using msp payload,
        finally Session status is posted to apptask */

        /* Session status common datas are filled here */
        session_info.session_id = payload->identifier;
        msp_status = HNSMS_Transfer_GetSessionInfo(&session_info);

        if (msp_status == MSP_STATUS_OK)
        {
            session_payload.xtv_program_id = session_info.xprogram_id;
            session_payload.session_type = session_info.session_type;
        }
        session_payload.identifier = payload->identifier;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HandleSessionNotification Status = %d, xtv_program_id = %ld,"
            "session type =%ld ,session handle = %ld ",msp_status,
            session_info.xprogram_id, session_info.session_type, session_payload.identifier));

        /* Session status's event info is filled here*/
        session_payload.reason_payload.reason = payload->reason;

        switch(payload->reason)
        {
            case E_MSP_NOTIFY_SESSION_PROGRESS:
                if (NULL != ((void*)payload->data))
                {
                    progress_payload = (MSP_SESSION_PROGRESS_PAYLOAD*)payload->data;
                    session_payload.reason_payload.info.progress_info = *progress_payload;
                }
                break;


            case E_MSP_NOTIFY_REORDERING_COMPLETED:
            case E_MSP_NOTIFY_REORDERING_FAILED:
                if (NULL != ((void*)payload->data))
                {
                    reorder_payload = (MSP_REORDER_PAYLOAD*)payload->data;
                    session_payload.reason_payload.info.reorder_info = *reorder_payload;
                }
                break;


            case E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY:
                if (NULL != ((void*)payload->data))
                {
                    summary_payload = (MSP_SESSION_ACTIVE_SUMMARY*)payload->data;
                    session_payload.reason_payload.info.session_summary_info = *summary_payload;
                }
                break;

            default:
                session_payload.reason_payload.info.status_info = (ULONG) payload->data;
                break;
        }

        HNSMS_Transfer_Handler(&session_payload);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Params: Event ="
                  "Payload = Input payload plus XTV Program ID = %ld, Size = %ld", session_payload.xtv_program_id,
                   sizeof(HNSMS_PL_SESSION_STATUS)));
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HandleSessionNotification. ERROR: Null Params Passed"));
    }
}


static HNSM_INT_STATUS CreateSessionList( HNSMS_TRANSFER_LIST_FILTER* list_filter,  List* list)
{
    HNSM_INT_STATUS status  = HNSM_INT_STATUS_NOT_OK;
    BOOL reording_allowed = FALSE;
    MSP_STATUS  msp_status  = MSP_STATUS_ERR;
     HNSM_DECLARE_FUNCTION(("CreateSessionList"));


    f_session_handle_list = NULL;
    f_session_handle_list = List_New();

    if (f_session_handle_list != NULL && list_filter != NULL)
    {
        msp_status = HNSMS_Transfer_CreateViewHandle(list_filter,&f_view_handle,&reording_allowed);

        if (msp_status == MSP_STATUS_OK)
        {
            msp_status = MSP_GetSessionList(f_view_handle,f_session_handle_list);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_GetSessionList returned. Handle = %ld Status = %d. Output: "
                "Session List - Address = 0x%x",  f_view_handle ,msp_status, f_session_handle_list));

            if (msp_status == MSP_STATUS_OK)
            {
                *list = f_session_handle_list;
                f_session_list_filter = *list_filter;
                status = HNSM_INT_STATUS_OK;
            }
            else
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"CreateSessionList: ERROR: in MSP_GetSessionList"));
            }
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"CreateSessionList: ERROR: in MSP_CreateSessionViewHandle"));
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"CreateSessionList. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"CreateSessionList, return status = %d", status));
    return status;
}


static BOOLEAN isEqualSessionFilter( HNSMS_TRANSFER_LIST_FILTER* filter1,  HNSMS_TRANSFER_LIST_FILTER* filter2)
{
    BOOLEAN is_equal = FALSE;
     HNSM_DECLARE_FUNCTION(("isEqualSessionFilter"));

    if ((filter1->filter_type == filter2->filter_type) &&
        (filter1->sort_order  == filter2->sort_order) &&
        (filter1->session_type  == filter2->session_type))
        {
            is_equal = TRUE;
        }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"isEqualSessionFilter: Input:Filter 1 -Type[%ld],SortOrder[%ld],SessionType[%d] "
        "Input:Filter 2 -Type[%ld],SortOrder[%ld],SessionType[%d] Is Equal = %d",
        filter1->filter_type, filter1->sort_order, filter1->session_type,
        filter2->filter_type, filter2->sort_order, filter2->session_type, is_equal));
    return is_equal;
}

//pdl
/* Registering the Callback function with MSP to get session notifications */
static HNSM_INT_STATUS HNSMS_Transfer_RegisterCallback(void)
{
    MSP_STATUS  status  = MSP_STATUS_ERR;
    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_RegisterCallback"));

    /* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
        Pass the client Id MSP_CLIENT_ID_ALL so that MSP gives all the sessions which belongs to LPS
        client ID [with LPS build] and AppEngine client ID [without LPS build] */

       status = MSP_RegNotifyFunc(MSP_CLIENT_ID_HNSM_SRV_TRANSFER,
                NULL, NULL, HNSMS_Transfer_HandleSessionNotification);

        /* If session is already initialized and if we again try to initialize it in that case
        session will be uninitialized and initialized again.*/
        if (status == MSP_STATUS_OK)
        {
           f_hnsms_is_registered_to_msp = TRUE;
        }
        else
        {
           f_hnsms_is_registered_to_msp = FALSE;
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_RegNotifyFunc returned. Status = %d", status));
    return status;
}

static ULONG HNSMS_Transfer_CreateViewHandle ( HNSMS_TRANSFER_LIST_FILTER* list_filter,
     MSP_VIEW_HANDLE *view_handle, BOOL* reording_allowed)
{
    MSP_VIEW_CREATE_PARAMS view_params = {0};
    ULONG  msp_status  = MSP_STATUS_ERR;

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_CreateViewHandle"));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_CreateViewHandle"));

    if (list_filter != NULL || view_handle != NULL)
    {
        view_params.client_id   = MSP_CLIENT_ID_ALL;
        view_params.sess_filter = list_filter->filter_type;
        view_params.sess_sort_order = list_filter->sort_order;
        view_params.session_type = list_filter->session_type;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Calling MSP_CreateViewHandle with params: View Params -" \
            "Client ID = %ld, Session Filter = %ld, Session Sort Order = %ld,"     \
            "Session Type = %ld",view_params.client_id, view_params.sess_filter,
            view_params.sess_sort_order,view_params.session_type));

        msp_status = MSP_CreateSessionViewHandle(view_params, view_handle,
            reording_allowed);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"MSP_CreateSessionViewHandle returned. Status = %d.Output: "     \
            "View Handle = %ld, Reording_allowed  = %d", msp_status, view_handle,
            *reording_allowed));
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_CreateViewHandle. ERROR: Null Params Passed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_CreateViewHandle msp_status[%d]", msp_status));
    return msp_status;
}


HNSM_INT_STATUS HNSMS_Transfer_ProcessTransferStartRequest( PL_REQUEST_START_CONTENT_TRANSFER *payload)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    MEDIA_SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    HNSMS_MEDIA_SESSION_CONFIG session_config = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_Transfer_ProcessTransferStartRequest"));

    if (0 == strcmp (payload->content_id, ""))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Transfer_ProcessTransferStartRequest: ERROR content_id is empty"));
        return status;
    }

    if ( (payload->context_id != CONTEXT_ID_INVALID) )
    {
        session_config.session_type = E_TRANSFER_MEDIA_SESSION;

        memcpy((UBYTE *)session_config.type.transfer.content_id,
            (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
        session_config.type.transfer.context_id = payload->context_id;
        session_config.type.transfer.offset = payload->offset;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_ProcessTransferStartRequest: content_id = %d offset:%d", payload->content_id,payload->offset));
        /* Todo: currently session handle is dummy. Need to revisit the code for supporting multiple CDs */
        status = HNSMS_Transfer_CreateSession(&session_config, &session_handle);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_Transfer_ProcessTransferStartRequest: returns status = %d", status));
    return status;
}


#endif /* ENABLE_SYNC_AND_GO */

