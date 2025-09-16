/*****************************************************************************
*  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
*  without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPS Local Agent Implementation
*  File Name           : ppm_local_agent_msp.c
*  Author              : Shrinivas Kamath M
*  Originated          :
*
*  Description         : Implementation of Local agent MSP interfaces.
*
******************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"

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
#include "api_upnp.h"
#include "service_common.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP Headers */
#include "mspif.h"

/* API includes */
#include "apippm.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"

/* PPM internal includes */
#include "ppm_internal.h"
#include "ppm_param.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_client.h"
#include "ppm_local_agent_booking.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_local_agent_msp.h"
#include "ppm_la_msp_param_util.h"
#include "ppm_la_cfg.h"

#define INVALID_VIEW_HANDLE     (0)

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/
/* Masks for setting the MSP settings related structures for
   PDL/Transcode/transfer settings.*/
typedef enum _SETTINGS_COMMIT_MASK
{
    COMMIT_NONE_MASK                            = 0x0000,       /*<! Lower limit */
    COMMIT_MAX_RETRIES_MASK                     = 0x0001,
    COMMIT_MAX_SESSION_ALLOWED_MASK             = 0x0002,
    COMMIT_MODE_MASK                            = 0x0004,
    COMMIT_NOTIFY_FREQ_SIZE_MASK                = 0x0008,
    COMMIT_MIN_NOTIFY_FREQ_TIME_MASK            = 0x0010,
    COMMIT_MAX_NOTIFY_FREQ_TIME_MASK            = 0x0020,
    COMMIT_RETRY_FAILED_FLAG_MASK               = 0x0040,
    COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK   = 0x0080,
    COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS        = 0x0100,
    COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS         = 0x0200,
    COMMIT_UPDATE_LIST_POSITION_ON_START        = 0x0400,
    COMMIT_LAST_MASK                            = 0x0800        /*<! Upper limit */
} SETTINGS_COMMIT_MASK;

/* The settings related to all the sessions */
typedef struct _PPM_LA_SESSION_SETTINGS
{
    ULONG       max_retries;
    ULONG       max_sesions_allowed;
    MSP_MODE    mode;
    ULONG       notification_frequency_size;
    ULONG       min_notification_frequency_time;
    ULONG       max_notification_frequency_time;
    ULONG       commit_mask;
    ULONG       retry_delay_after_max_retries;
    ULONG       max_active_transcode_session;
    ULONG       max_active_transfer_session;
    UBYTE       retry_failed_flag;
    UBYTE       list_position_on_start;
} PPM_LA_SESSION_SETTINGS;

/* Session filter */
typedef struct _SESSION_LIST_FILTER
{
    SESSION_FILTER  filter_type;
    SESSION_SORT_ORDER  sort_order;
    ULONG session_type;
}SESSION_LIST_FILTER;

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
/* @brief - Callback registration with MSP */
static PPM_INT_STATUS PPM_LocalAgent_MSPRegisterSessionCallBack( void );

/* @brief - Session notifications callback from MSP */
static void PPM_LocalAgent_SessionNotificationClBk(
                                MSP_NOTIFY_PAYLOAD             *payload);

/* @brief - Initialise MSP settings reading client configurations */
static PPM_INT_STATUS PPM_LocalAgent_MSPInit_Settings( void );

/* @brief - Set MSP settings */
static PPM_INT_STATUS PPM_LocalAgent_MSPSetProperty(
                                PPM_LA_SESSION_SETTINGS        *settings);

/* @brief - Get MSP session information / properties */
static PPM_INT_STATUS PPM_LocalAgent_MSPGetSessionInfo(
                                uint32_t                        sessionid,
                                MEDIA_SESSION_TYPE             *session_type,
                                unsigned char                  *content_identifier,
                                PPM_API_SESSION_ERROR          *session_error);

/* @brief - Map MSP data / reason to PPM_API_SESSION_EXTRA_DATA */
static void PPM_LocalAgent_MSPGetSessionExtraInfo(
                                MSP_NOTIFY_REASON               reason,
                                void                           *msp_data,
                                PPM_API_SESSION_EXTRA_DATA     *extra_info);

/* @brief - Enable / Disable all MSP sessions */
static PPM_INT_STATUS PPM_LocalAgent_EnableDownloadSessions(
                                bool                            enable);

/* @brief - Perform session control PAUSE / RESUME / STOP */
static PPM_INT_STATUS PPM_LocalAgent_PerformSessionControl(
                                unsigned char                  *content_identifier,
                                PPM_API_SESSION_CONTROL_DATA   *session_control);
/* @brief : Destroy session */
static PPM_INT_STATUS PPM_LocalAgent_DestroySession(
                                MEDIA_SESSION_HANDLE            session_handle,
                                MEDIA_SESSION_DESTROY_OPTION    destroy_option);

/* @brief : Process session event */
static void ProcessDownloadSessionEvent(MSP_NOTIFY_PAYLOAD *payload);

static MSP_STATUS SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data);

static MSP_STATUS CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed);

static PPM_INT_STATUS GetSessionIdFromProgramId(_in_ XULONG source_prog_id,
    _out_ MEDIA_SESSION_HANDLE* session_handle);

#ifdef ENABLE_SYNC_AND_GO
/* @brief : Destroy all transfer sessions */
static PPM_INT_STATUS PPM_LocalAgent_DestroyAllTransferSessions(
                        PPM_API_SESSION_CONTROL_DATA *session_control_data);

/* @brief : Process transcode event */
static void ProcessTranscodeSessionEvent(MSP_NOTIFY_PAYLOAD *payload);

#ifndef ENABLE_MEDIA_GATEWAY
/* @brief : Process transfer event */
static void ProcessTransferSessionEvent(MSP_NOTIFY_PAYLOAD *payload);
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* ENABLE_SYNC_AND_GO */
/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_MSPInit( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPInit"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK != PPM_LocalAgent_MSPInit_Settings())
    {
        PPM_LOG_ERROR(("Failed to set Client setings"));
    }
    else if (PPM_INT_STATUS_OK != PPM_LocalAgent_MSPRegisterSessionCallBack())
    {
        PPM_LOG_ERROR(("Failed to register session callback"));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

PPM_INT_STATUS PPM_LocalAgent_MSPTerminate(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPTerminate"));
    PPM_LOG_FN_ENTRY();

    /* deregister MSP session notification callback */
    if (MSP_STATUS_OK ==
        MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL_PLANNER, NULL, NULL, NULL))
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

PPM_INT_STATUS PPM_LocalAgent_MSPCreateSession(
                                PPM_INT_PARAMS                 *int_params,
                                XPROGRAM_ID                     xprogram_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    SESSION_INIT_INFO session_init_info = { 0 };
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPCreateSession"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK !=
        LocalAgent_GetSessionParams(int_params, xprogram_id, &session_init_info))
    {
        PPM_LOG_ERROR(("Session param creation failed"));
    }
    else
    {
        /* Second argument is Session context handle and is currently not
           supported, pass 0 */
        msp_status = MSP_CreateSession(&session_init_info, 0, &session_handle);

        PPM_LOG_INFO(("MSP_CreateSession status = %d, session Handle = %ld",
                      (int) msp_status, session_handle));

        int_status = PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS,
                                              msp_status);
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

PPM_INT_STATUS PPM_LocalAgent_MSPSessionControl(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    PPM_INT_PARAMS *int_params = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPSessionControl"));
    PPM_LOG_FN_ENTRY();

    do {
        /* Session control can have only one param set */
        if ((PPM_VALID_SESSION_CONTROL_REQUEST_COUNT != request_count)
            || (NULL == int_params_arr))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid Params"));
            break;
        }

        int_params = int_params_arr[0];

        if (PPM_INT_STATUS_OK !=
            (int_status =
                PPM_LA_MSP_UTIL_GetSessionControlParam(int_params,
                                                       &session_control)))
        {
            PPM_LOG_ERROR(("SessionControl Param GET Failed"));
            break;
        }

        switch (session_control.operation_type)
        {
         case PPM_API_SESSION_CONTROL_TYPE_START:
         case PPM_API_SESSION_CONTROL_TYPE_SUSPEND:
         case PPM_API_SESSION_CONTROL_TYPE_STOP:
            int_status |=
                PPM_LocalAgent_PerformSessionControl(int_params->content_identifier,
                                                     &session_control);
            break;
         case PPM_API_SESSION_CONTROL_TYPE_ENABLE_ALL:
            int_status = PPM_LocalAgent_EnableDownloadSessions(true);
            break;
         case PPM_API_SESSION_CONTROL_TYPE_DISABLE_ALL:
            int_status = PPM_LocalAgent_EnableDownloadSessions(false);
            break;
#ifdef ENABLE_SYNC_AND_GO
#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
         case PPM_API_SESSION_CONTROL_TYPE_DESTROY_ALL_TRANSFER_SESSIONS:
            int_status = PPM_LocalAgent_DestroyAllTransferSessions(&session_control);
            break;
#endif /* ENABLE_MEDIA_GATEWAY */
#endif
         default:
            PPM_LOG_ERROR(("Unknown SESSION_CONTROL_TYPE"));
            break;
        }

    } while(0);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

PPM_INT_STATUS PPM_LocalAgent_MSPChangeQueuePos(
                                          PPM_API_REQUEST_HANDLE request_handle,
                                          ULONG xtv_program_id,
                                          uint32_t queue_pos)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    ULONG msp_status = MSP_STATUS_ERR;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPChangeQueuePos"));
    PPM_LOG_FN_ENTRY();

    int_status = GetSessionIdFromProgramId(xtv_program_id, &session_handle);

    if ((int_status != PPM_INT_STATUS_OK) || (INVALID_HANDLE_VALUE == session_handle))
    {
        PPM_LOG_ERROR(("PPM_LocalAgent_MSPChangeQueuePos Failed!!!"));
    }
    else
    {
        msp_status = SetSessionPosition(session_handle,
            (ULONG)queue_pos, (ULONG)request_handle);
        PPM_LOG_INFO(("PPM_LocalAgent_MSPChangeQueuePos status[%lu], session_handle[%lu]",msp_status, session_handle));
        /* Maps the  status/error to corresponding PPM status*/
        int_status = PPM_LA_INT_MAP_MSPStatus(msp_status);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;

}

static MSP_STATUS SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data)
{
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    SESSION_LIST_FILTER  list_filter = {0};
    BOOL reording_allowed = FALSE;
    MSP_VIEW_HANDLE view_handle = 0;

    PPM_DECLARE_FUNCTION(("SetSessionPosition"));
    PPM_LOG_FN_ENTRY();


    list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
    list_filter.session_type = E_TRANSCODE_MEDIA_SESSION;
    list_filter.sort_order = E_SORT_LIST_POSN;

    msp_status = CreateSessionViewHandle(&list_filter, &view_handle, &reording_allowed);
    PPM_LOG_INFO(("SetSessionPosition : status[%lu],view_handle[%lu], reording_allowed[%d]",
        msp_status, view_handle, reording_allowed));

    if ((MSP_STATUS_OK == msp_status) && (INVALID_VIEW_HANDLE != view_handle))
    {
        msp_status = MSP_SetSessionPosition(view_handle, media_session_handle,
            new_position, user_data);
        PPM_LOG_INFO(("MSP_SetSessionPosition : new_position[%ld],msp_status[%lu]",
                 new_position, msp_status));
    }
    else
    {
        PPM_LOG_ERROR(("SetSessionPosition view_handle[%ld],reording_allowed[%d]",
            view_handle, reording_allowed));
    }

    PPM_LOG_RETURN(("status = [%ld]", msp_status));
    return msp_status;
}

static MSP_STATUS CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed)
{
    MSP_VIEW_CREATE_PARAMS view_params = {0};
    MSP_STATUS msp_status  = MSP_STATUS_ERR;

    PPM_DECLARE_FUNCTION(("CreateSessionViewHandle"));
    PPM_LOG_FN_ENTRY();

    if (list_filter != NULL || view_handle != NULL)
    {
        view_params.client_id   = MSP_CLIENT_ID_ALL;

        view_params.sess_filter = list_filter->filter_type;
        view_params.sess_sort_order = list_filter->sort_order;
        view_params.session_type = list_filter->session_type;

        msp_status = MSP_CreateSessionViewHandle(view_params, view_handle,
            reording_allowed);

        PPM_LOG_INFO(("MSP_CreateSessionViewHandle Status = %lu View Handle = %lu Reording_allowed  = %d",
            msp_status, *view_handle, *reording_allowed));
    }
    else
    {
        PPM_LOG_ERROR(("CreateSessionViewHandle ERROR: Null Params Passed"));
    }

    PPM_LOG_RETURN(("status = [%ld]", msp_status));
    return msp_status;
}

static PPM_INT_STATUS GetSessionIdFromProgramId(_in_ XULONG source_prog_id,
    _out_ MEDIA_SESSION_HANDLE* session_handle)
{
    MEDIA_SESSION_QUERY_INFO query = {0};
    MEDIA_SESSION_HANDLE handle = INVALID_HANDLE_VALUE;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("GetSessionIdFromProgramId"));
    PPM_LOG_FN_ENTRY();

    query.query_type = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
    query.type.prog_id = source_prog_id;

    MSP_FindSession(query, &handle);

    if(handle != INVALID_HANDLE_VALUE)
    {
        *session_handle = handle;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_INFO(("GetSessionIdFromProgramId status[%d],session_handle[%lu]", int_status, *session_handle));

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/*******************************************************************************
 *                  Static Function Definitions                                *
 ******************************************************************************/
/* @brief - Session notifications callback from MSP */
static void PPM_LocalAgent_SessionNotificationClBk(
                                MSP_NOTIFY_PAYLOAD             *payload)
{
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_SessionNotificationClBk"));
    PPM_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        PPM_LOG_FATAL(("Invalid MSP notification payload"));
        return;
    }

    PPM_LOG_INFO(("MSP notification reason = [%d], data = [%ld]",
                  payload->reason, payload->data));

    if (MSP_STATUS_OK !=
        MSP_GetMediaSessionProperty(payload->identifier, E_SESSION_PROP_TYPE,
                                    &session_type))
    {
        PPM_LOG_ERROR(("Unable to fetch session type"));
        return;
    }

    PPM_LOG_INFO(("MSP_GetMediaSessionProperty : session type : %d", session_type));

    switch (session_type)
    {
    case E_ABR_VOD_DLD_MEDIA_SESSION :
    case E_CDL_MEDIA_SESSION :
        ProcessDownloadSessionEvent(payload);
        break;

#ifdef ENABLE_SYNC_AND_GO
    case E_TRANSCODE_MEDIA_SESSION:
        ProcessTranscodeSessionEvent(payload);
        break;

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
    case E_TRANSFER_MEDIA_SESSION:
        ProcessTransferSessionEvent(payload);
        break;
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* ENABLE_SYNC_AND_GO*/

    default :
    break;
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/* @brief - Register session callback for session notifications from MSP */
static PPM_INT_STATUS PPM_LocalAgent_MSPRegisterSessionCallBack( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPRegisterSessionCallBack"));
    PPM_LOG_FN_ENTRY();

    if (MSP_STATUS_OK ==
        MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL_PLANNER, NULL, NULL,
                          PPM_LocalAgent_SessionNotificationClBk))
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

#ifdef FEATURE_IP_PDL
/* @brief - Initialise MSP settings by reading client configurations */
static PPM_INT_STATUS PPM_LocalAgent_MSPInit_PDLSettings( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CLIENT_PDL_SETTINGS pdl_settings = { 0 };
    PPM_LA_SESSION_SETTINGS settings = { 0 };
    CDL_PROGRESS_PARAMS progress_params = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPInit_PDLSettings"));
    PPM_LOG_FN_ENTRY();

    do {
        if (TRUE == CLIENT_IsListPostionUpdateRequireOnBootup())
        {
            settings.list_position_on_start = TRUE;
            settings.commit_mask |= COMMIT_UPDATE_LIST_POSITION_ON_START;
        }

        if (OK != CLIENT_GetDefaultPDLSettings(&pdl_settings))
        {
            PPM_LOG_ERROR(("CLIENT default PDL settings fetch failed"));
        }
        /* Property notification_frequency_size is not set by client, read default
            settings from MSP and set back the same value with MSP */
        else if (MSP_STATUS_OK !=
            MSP_GetProperty(E_MSP_PROP_DLD_PRG_PARAMS, &(progress_params)))
        {
            PPM_LOG_ERROR(("MSP DLD_PRG_PARAMS fetch failed"));
        }
        else
        {
            settings.notification_frequency_size = progress_params.byte_granularity;
            settings.min_notification_frequency_time =
                                pdl_settings.min_notification_frequency_time;
            settings.commit_mask |= COMMIT_MIN_NOTIFY_FREQ_TIME_MASK;

            settings.max_notification_frequency_time =
                                pdl_settings.max_notification_frequency_time;
            settings.commit_mask |= COMMIT_MAX_NOTIFY_FREQ_TIME_MASK;

            settings.mode = (MSP_MODE) pdl_settings.mode;
            settings.commit_mask |= COMMIT_MODE_MASK;

            settings.retry_failed_flag = pdl_settings.retry_failed_flag;
            settings.commit_mask |= COMMIT_RETRY_FAILED_FLAG_MASK;
        }
        if (settings.commit_mask)
        {
            int_status = PPM_LocalAgent_MSPSetProperty(&settings);
        }
    }while (FALSE);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}
#endif

#ifdef ENABLE_SYNC_AND_GO
/* @brief - Initialise MSP settings by reading client configurations */
static PPM_INT_STATUS PPM_LocalAgent_MSPInit_TranscodeSettings( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CLIENT_SESSION_SETTINGS client_session_settings = { 0 };
    PPM_LA_SESSION_SETTINGS settings = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPInit_PDLSettings"));
    PPM_LOG_FN_ENTRY();

    if (OK !=
        CLIENT_GetDefaultSessionSettings(&client_session_settings))
    {
        PPM_LOG_ERROR(("CLIENT default session settings fetch failed"));
    }
    else
    {
        settings.max_active_transcode_session =
                                client_session_settings.max_active_transcode_session;
        settings.commit_mask |= COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS;

        settings.max_active_transfer_session =
                                client_session_settings.max_active_transfer_session;
#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
        settings.commit_mask |= COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS;
#endif /* ENABLE_MEDIA_GATEWAY */
        settings.list_position_on_start = TRUE;
        settings.commit_mask |= COMMIT_UPDATE_LIST_POSITION_ON_START;

        int_status = PPM_LocalAgent_MSPSetProperty(&settings);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}
#endif

/* @brief - Initialise MSP settings reading client configurations */
static PPM_INT_STATUS PPM_LocalAgent_MSPInit_Settings( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPInit_Settings"));
    PPM_LOG_FN_ENTRY();

#ifdef FEATURE_IP_PDL
    int_status |= PPM_LocalAgent_MSPInit_PDLSettings();

    PPM_LOG_INFO(("PDL settings int_status = [%d]", int_status));
#endif

#ifdef ENABLE_SYNC_AND_GO
    int_status |= PPM_LocalAgent_MSPInit_TranscodeSettings();

    PPM_LOG_INFO(("Transcode settings int_status = [%d]", int_status));
#endif

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/* @brief - Set MSP settings */
static PPM_INT_STATUS PPM_LocalAgent_MSPSetProperty(
                                PPM_LA_SESSION_SETTINGS        *settings)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_STATUS msp_status = PPM_INT_STATUS_OK;
    CDL_PROGRESS_PARAMS progress_params = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPSetProperty"));
    PPM_LOG_FN_ENTRY();

    if (NULL == settings)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("ERROR: Null Params Passed"));
    }
    else
    {
        PPM_LOG_INFO(("Input: commit_mask = 0x%X ", (int)settings->commit_mask));

        if (settings->commit_mask & COMMIT_RETRY_FAILED_FLAG_MASK)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_INC_RETRY_FAILED,
                                &(settings->retry_failed_flag));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_INC_RETRY_FAILED "
                          "retry_failed_flag = %d msp_status = %d",
                          settings->retry_failed_flag, (int)msp_status));
        }

        if (settings->commit_mask & COMMIT_MAX_SESSION_ALLOWED_MASK)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS,
                                &(settings->max_sesions_allowed));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS "
                          "max_sesions_allowed = %ld status = %d",
                          settings->max_sesions_allowed, (int)msp_status));
        }

        if (settings->commit_mask & COMMIT_MAX_RETRIES_MASK)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_RETRY_COUNT,
                                &(settings->max_retries));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_RETRY_COUNT "
                          "max_retries = %ld status = %d",
                          settings->max_retries, (int)msp_status));
        }

        if ((settings->commit_mask & COMMIT_NOTIFY_FREQ_SIZE_MASK)
            || (settings->commit_mask & COMMIT_MIN_NOTIFY_FREQ_TIME_MASK)
            || (settings->commit_mask & COMMIT_MAX_NOTIFY_FREQ_TIME_MASK))
        {
            progress_params.byte_granularity =
                settings->notification_frequency_size;
            progress_params.min_notify_time_interval =
                settings->min_notification_frequency_time;
            progress_params.max_notify_time_interval =
                settings->max_notification_frequency_time;

            msp_status |=
                MSP_SetProperty(E_MSP_PROP_DLD_PRG_PARAMS, &(progress_params));

            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_DLD_PRG_PARAMS "
                          "byte_granularity = %ld min_notify_time_interval = %ld "
                          "max_notify_time_interval = %ld status = %d",
                          progress_params.byte_granularity,
                          progress_params.min_notify_time_interval,
                          progress_params.max_notify_time_interval, (int)msp_status));
        }

        if (settings->commit_mask & COMMIT_MODE_MASK)
        {
            msp_status |= MSP_SetProperty(E_MSP_PROP_MODE, &(settings->mode));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_MODE mode =%d status = %d",
                          settings->mode, (int)msp_status));
        }

        if (settings->commit_mask & COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,
                                &(settings->retry_delay_after_max_retries));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_DELAY_AFTER_MAX_RETRIES "
                          "delay = %ld status = %d",
                          settings->retry_delay_after_max_retries, (int)msp_status));
        }

        if (settings->commit_mask & COMMIT_UPDATE_LIST_POSITION_ON_START)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_UPDATE_LIST_POSITION_ON_START,
                                &(settings->list_position_on_start));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_UPDATE_LIST_POSITION_ON_START "
                          "list_position_on_start = %d status = %d",
                          settings->list_position_on_start, (int)msp_status));
        }
#ifdef ENABLE_SYNC_AND_GO
        if (settings->commit_mask & COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS,
                                &(settings->max_active_transcode_session));
            PPM_LOG_INFO(("MSP_SetProperty E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS "
                          "max_active_transcode_session = %ld status = %d",
                          settings->max_active_transcode_session, (int)msp_status));
        }

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
        if (settings->commit_mask & COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS)
        {
            msp_status |=
                MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS,
                                &(settings->max_active_transfer_session));
            PPM_LOG_INFO(("MSP_SetProperty COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS "
                          "max_active_transfer_session = %ld status = %d",
                          settings->max_active_transfer_session, (int)msp_status));
       }
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* ENABLE_SYNC_AND_GO */
    }

    int_status =
        PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, msp_status);

    PPM_LOG_FN_EXIT(int_status);
    return (msp_status);
}

/* @brief - Get MSP session information / properties */
static PPM_INT_STATUS PPM_LocalAgent_MSPGetSessionInfo(
                                uint32_t                        session_id,
                                MEDIA_SESSION_TYPE             *session_type,
                                unsigned char                  *content_identifier,
                                PPM_API_SESSION_ERROR          *session_error)
{
    LOCATOR xtv_loc = { 0 };
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XPROGRAM_ID xprog_id = 0;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MSPGetSessionInfo"));
    PPM_LOG_FN_ENTRY();

    if (MSP_STATUS_OK !=
        MSP_GetMediaSessionProperty(session_id, E_SESSION_PROP_TYPE,
                                    session_type))
    {
        PPM_LOG_ERROR(("Unable to fetch session type"));
    }

    else if (MSP_STATUS_OK !=
             MSP_GetMediaSessionProperty(session_id, E_SESSION_PROP_PROG_ID,
                                         &xprog_id))
    {
        PPM_LOG_ERROR(("Unable to fetch xprogram_id"));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;

        xtv_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_loc.loc.xtv_prog_id = xprog_id;

        if (OK !=
            LPS_API_UTIL_GetContentIdentifierFromLocator(&xtv_loc,
                                                         content_identifier))
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_FATAL(("Content identifier fetch failed"));
        }
    }

    if (MSP_STATUS_OK !=
             MSP_GetMediaSessionProperty(session_id, E_SESSION_PROP_LAST_ERROR,
                                         session_error))
    {
        PPM_LOG_ERROR(("Unable to fetch session error"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* @brief - Map MSP data / reason to PPM_API_SESSION_EXTRA_DATA                                           */
/*          for notify E_MSP_NOTIFY_SESSION_PROGRESS msp_data is pointer to  MSP_SESSION_PROGRESS_PAYLOAD */
/*          for all other notification reason msp_data is a uint32_t value                                */
static void PPM_LocalAgent_MSPGetSessionExtraInfo(
                                MSP_NOTIFY_REASON               reason,
                                void                           *msp_data,
                                PPM_API_SESSION_EXTRA_DATA     *extra_info)
{
    MSP_SESSION_PROGRESS_PAYLOAD *progress_payload = NULL;

    switch (reason)
    {
     case E_MSP_NOTIFY_SESSION_PROGRESS:
        progress_payload = (MSP_SESSION_PROGRESS_PAYLOAD*)msp_data;
        /* Net xferred content size in KB */
        extra_info->data1 = progress_payload->xfer_size_kb;
        /* Average trnasfer rate in kbps calculated b/w last two progress reports */
        extra_info->data2 = progress_payload->xfer_rate_kbps;
        break;

     default:
        extra_info->data1 = (uint32_t)(ULONG)msp_data;
        break;
    }
}

/* @brief - Enable / Disable all MSP sessions */
static PPM_INT_STATUS PPM_LocalAgent_EnableDownloadSessions(
                                bool                            enable)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    BOOL l_enable = enable;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_EnableDownloadSessions"));
    PPM_LOG_FN_ENTRY();

#ifndef FEATURE_VOD_DLD_SUPPORT

/* TODO: Need to check migration use-case */

    msp_status =
        MSP_SetProperty(E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &l_enable);

    PPM_LOG_INFO(("All sessions enable = [%s], msp_status = [%d]",
                 (enable == true ? "True" : "False"), (int)msp_status));

#else

    msp_status |=
        MSP_SetProperty(E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED, &l_enable);

    PPM_LOG_INFO(("All abr vod download sessions enable = [%s], msp_status = [%d]",
                 (enable == true ? "True" : "False"), (int)msp_status));
#endif


    int_status =
        PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, msp_status);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* @brief - Perform session control PAUSE / RESUME / STOP */
static PPM_INT_STATUS PPM_LocalAgent_PerformSessionControl(
                                unsigned char                  *content_identifier,
                                PPM_API_SESSION_CONTROL_DATA   *session_control)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_PerformSessionControl"));
    PPM_LOG_FN_ENTRY();

    /* GET session handle from content identifier */
    if (PPM_INT_STATUS_OK !=
        PPM_LA_MSP_UTIL_GetSessionHandle(content_identifier, &session_handle))
    {
        PPM_LOG_ERROR(("Invalid session handle"));
    }
    else
    {
        switch (session_control->operation_type)
        {
         case PPM_API_SESSION_CONTROL_TYPE_START:
            /* RESUME */
            msp_status =
                MSP_StartSession(session_handle,
                                 PPM_LA_MSP_UTIL_MAP2_MSPStartOption(session_control->data.start_option));

            PPM_LOG_INFO(("START Session : [%d], msp_status = [%d]",
                          (int)session_handle, (int)msp_status));

            int_status =
                PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, msp_status);
            break;

         case PPM_API_SESSION_CONTROL_TYPE_SUSPEND:
            /* PAUSE */
            if ((PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_CREDIT == session_control->data.suspend_reason)
                ||(PPM_API_SESSION_SUSPEND_REASON_IPPV_SLOT_FULL == session_control->data.suspend_reason))
            {
                msp_status =
                    MSP_StopSessionEx(session_handle,
                                      PPM_LA_MSP_UTIL_MAP2_MSPSuspendReason(session_control->data.suspend_reason));
            }
            else
            {
                msp_status =
                    MSP_StopSession(session_handle);
            }

            PPM_LOG_INFO(("PAUSE Session : [%d], msp_status = [%d]",
                          (int)session_handle, (int)msp_status));

            int_status =
                PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, msp_status);
            break;

         case PPM_API_SESSION_CONTROL_TYPE_STOP:
            /* DESTROY */
            int_status =
                PPM_LocalAgent_DestroySession(session_handle,
                                              PPM_LA_MSP_UTIL_MAP2_MSPDestroyOption(session_control->data.stop_option));

            PPM_LOG_INFO(("DESTROY Session : [%d], int_status = [%d]",
                          (int)session_handle, (int)int_status));
            break;

         default:
            PPM_LOG_ERROR(("Invalid SESSION_CONTROL_TYPE : [%d]",
                           session_control->operation_type));
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* @brief  : Destroy MSP session */
static PPM_INT_STATUS PPM_LocalAgent_DestroySession(
                                MEDIA_SESSION_HANDLE            session_handle,
                                MEDIA_SESSION_DESTROY_OPTION    destroy_option)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_DestroySession"));
    PPM_LOG_FN_ENTRY();

    /* Getters and Setters don't return MSP_STATUS_ASYNC */
    if (MSP_STATUS_OK !=
         (msp_status = MSP_GetMediaSessionProperty(session_handle,
                                                   E_SESSION_PROP_TYPE,
                                                   &session_type)))
    {
        PPM_LOG_ERROR(("Unable to GET session type session_handle = [%d], msp_status = [%d]",
                       (int)session_handle, (int)msp_status));
    }
    else
    {
        switch (session_type)
        {
         case E_ABR_VOD_DLD_MEDIA_SESSION:
         case E_CDL_MEDIA_SESSION:
            msp_status = MSP_DestroySession(session_handle, destroy_option);
            PPM_LOG_INFO(("CDL_MEDIA_SESSION Destroy msp_status = [%ld]",
                          msp_status));
            break;
#ifdef ENABLE_SYNC_AND_GO
         /* TODO : Complete in future iterations                            */
         /* Also dont use the content identifier from parent function       */
         /* Application is free to pass IP Locator for destroy session      */
         /* read xprog id, from session handle                              */
         case E_TRANSCODE_MEDIA_SESSION:
            break;
#endif
         default:
            PPM_LOG_ERROR(("Can't destroy session of type = [%d], session_handle = [%d]",
                           session_type, (int)session_handle));
            break;
        }
    }

    int_status =
        PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, msp_status);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

#ifdef ENABLE_SYNC_AND_GO
static PPM_INT_STATUS PPM_LocalAgent_DestroyAllTransferSessions(
                        PPM_API_SESSION_CONTROL_DATA *session_control)
{
    MEDIA_SESSION_DESTROY_OPTION destroy_option = E_SESSION_DESTROY_NORMAL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_DestroyAllTransferSessions"));
    PPM_LOG_FN_ENTRY();

    destroy_option = PPM_LA_MSP_UTIL_MAP2_MSPDestroyOption(
                                session_control->data.stop_option);

    if (XSTATUS_OK == LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions(
                            E_TRANSFER_MEDIA_SESSION, destroy_option))
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
#endif

/* @brief : Process download session event */
static void ProcessDownloadSessionEvent(MSP_NOTIFY_PAYLOAD *payload)
{
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    unsigned char *p_identifier = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;
    PPM_API_SESSION_ERROR session_error = PPM_API_SESSION_ERROR_START;
    PPM_API_SESSION_STATUS_PAYLOAD ppm_session_pl = { 0 };

    PPM_DECLARE_FUNCTION(("PocessSessionEvent"));
    PPM_LOG_FN_ENTRY();

    /* 1. Check if the notification is session specific */
    if (INVALID_HANDLE_VALUE != payload->identifier)
    {
        /* 1.1. Yes, then get session_type & content_identifier from session id */
        int_status =
            PPM_LocalAgent_MSPGetSessionInfo(payload->identifier, &session_type,
                                             content_identifier, &session_error);
        p_identifier = content_identifier;
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        /* 02. Update sesion payload */
        PPM_LocalAgent_MSPGetSessionExtraInfo(payload->reason,
                                              (void *)payload->data,
                                              &(ppm_session_pl.data));

        /* content_indetifier will be NULL for non session specific notifications,
           like ENABLE ALL / DISABLE ALL sessions */
        ppm_session_pl.content_identifier = p_identifier;
        ppm_session_pl.session_type = PPM_LA_MAP2_PPMSessionType(session_type);
        ppm_session_pl.identifier = payload->identifier;
        ppm_session_pl.last_error = session_error;
        ppm_session_pl.reason = PPM_LA_MAP2_PPMSessionNotificationType(payload->reason);

        /* 03. Notify session events to all PPM clients */
        PPM_NotifySessionEvent(&ppm_session_pl);
    }
}

#ifdef ENABLE_SYNC_AND_GO
/* @brief : Process transcode event */
static void ProcessTranscodeSessionEvent(MSP_NOTIFY_PAYLOAD *payload)
{
    CDS_ACTION_DESCRIPTOR_DATA action_reply_data = {0};
    MSP_REORDER_PAYLOAD* reorder_payload = NULL;

    PPM_DECLARE_FUNCTION(("ProcessTranscodeSessionEvent"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("ProcessTranscodeSessionEvent Payload info: Notify Reason[%ld]",
        payload->reason));

    switch (payload->reason)
    {
        case E_MSP_NOTIFY_REORDERING_COMPLETED: /* Fall Through- No break */
        case E_MSP_NOTIFY_REORDERING_FAILED:
            reorder_payload = (MSP_REORDER_PAYLOAD*)payload->data;
            if (reorder_payload != NULL)
            {
                PPM_LOG_INFO(("ProcessTranscodeSessionEvent Payload info cookie[%ld],"     \
                    "Reorder Notify reason:[%ld]", reorder_payload->cookie,            \
                    reorder_payload->reason));

                action_reply_data.action_id = CDS_ACTION_TFM_SET_TRANSCODE_POSITION;
                action_reply_data.action_status = reorder_payload->reason;
                action_reply_data.private_data = reorder_payload->cookie;
                LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus(&action_reply_data);
            }
            else
            {
                PPM_LOG_ERROR(("ProcessTranscodeSessionEvent: Invalid Reorder Notify Payload"));
            }
            break;

        default:
            break;
    }

}

#ifndef ENABLE_MEDIA_GATEWAY
/* @brief : Process transfer event */
static void ProcessTransferSessionEvent(MSP_NOTIFY_PAYLOAD *payload)
{
    PPM_DECLARE_FUNCTION(("ProcessTransferSessionEvent"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("ProcessTransferSessionEvent : Reason : %d", payload->reason));

    return;
}
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* ENABLE_SYNC_AND_GO */

#endif /* (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO) */

