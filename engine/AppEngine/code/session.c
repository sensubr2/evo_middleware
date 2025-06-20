/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Session Module                                      *
*  File Name           :  Session.c                                           *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Download sessions(PDL)/      *
*                         Transcode/Transfer session                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   ramarajb  $$Date:   12 Oct 2006 18:07:36  $  *
*                                                                             *
******************************************************************************/
#include <stdint.h>
#include "type.h"

#if ((defined FEATURE_IP_PDL) ||(defined FEATURE_SYNC_AND_GO))

#include <string.h>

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
/* MSP Headers */
#include "mspif.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"

/* AppEngine specific headers */
#include "nvcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "istorage.h"
#include "session.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "applog.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "purchase.h"
#include "xtvappengclient.h"
#include "system.h"
#include "dvbeim.h"
#include "xtveim.h"

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_session.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params)   EPGE_SESSION_DBG(params)
#else
	#define EPGE_DBG(params)

#endif

/* Masks for setting the MSP settings related structures for
   PDL/Transcode/transfer settings.*/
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

/**************************************************************************************
									GLOBALS
 **************************************************************************************/
static List					f_session_handle_list	= NULL;
static SESSION_LIST_FILTER	f_session_list_filter		= {0};
static MSP_VIEW_HANDLE	f_view_handle			= 0;

static SessionStatusHandler NotifySessionStatusHandler = NULL;
static SessionStatusCB f_session_status_cb = NULL;

static BOOLEAN f_is_registered_to_msp = FALSE;

static XULONG f_active_session_monitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;

/**************************************************************************************
								STATIC FUNCTIONS DECLARATION
 **************************************************************************************/
static void
	NotifySessionStatus(_in_ ULONG session_id, _in_ ULONG reason,
						_in_ ULONG xtv_program_id, _in_ ULONG data_param1,
						_in_ ULONG data_param2, _in_ ULONG data_param3,
						_in_ ULONG data_param4);

static void
	HandleSessionNotification(_in_ MSP_NOTIFY_PAYLOAD *payload);

static STATUS
	CreateSessionList(_in_ SESSION_LIST_FILTER* list_filter, _out_ List* list);

static BOOLEAN
	isEqualSessionFilter(_in_ SESSION_LIST_FILTER* filter1, _in_ SESSION_LIST_FILTER* filter2);

#ifdef FEATURE_IP_PDL
static void HandleSessionStartedEvent(_in_ XPROGRAM_ID xprog_id);

static STATUS ProcessPDLSessionEvent(PL_SESSION_STATUS* pdl_session_payload);
#endif /* FEATURE_IP_PDL */

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
static STATUS DestroyTranscodeSession(_in_ MEDIA_SESSION_HANDLE session_handle);
static STATUS ProcessTranscodeSessionEvent(_in_ MSP_REASON_PAYLOAD* transcode_payload);
#ifndef ENABLE_MEDIA_GATEWAY
static STATUS ProcessTransferSessionEvent(_in_ MSP_REASON_PAYLOAD* transfer_payload);
static STATUS ProcessTransferStartRequest(_in_ PL_REQUEST_START_CONTENT_TRANSFER *payload);
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

/*Registering the Callback function with MSP to get session notifications*/
static STATUS RegisterSessionCallback(void);
static ULONG CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed);

/**************************************************************************************
								EXTERNAL FUNCTIONS
 **************************************************************************************/

/* Function used to register and de-register the handler for Session events */
void
	ENGAPISessionRegisterSessionStatusHandler(_in_ SessionStatusHandler handler)
	{
		EPGE_ENTRY_DBG(("ENGAPISessionRegisterSessionStatusHandler"));
		EPGE_DBG(("ENGAPISessionRegisterSessionStatusHandler: Input: Handler - Address = 0x%x", handler));
		NotifySessionStatusHandler = handler;
		EPGE_EXIT_DBG((" ENGAPISessionRegisterSessionStatusHandler"));
	}


STATUS ENGAPISessionGetSettings(_out_ SESSION_SETTINGS* settings)
{
    STATUS              status          = ERROR;
    CDL_PROGRESS_PARAMS progress_params = {0};

    EPGE_ENTRY_DBG(("ENGAPISessionGetSettings"));
    EPGE_DBG(("ENGAPISessionRegisterSessionStatusHandler: Input: Settings: Address = 0x%x", settings));
    if (settings != NULL)
    {
        status = MSP_GetProperty(E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS, &(settings->max_sesions_allowed));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS status = %d "
            "Output: Max Sessions Allowed = %ld", status, settings->max_sesions_allowed));

        status |= MSP_GetProperty(E_MSP_PROP_RETRY_COUNT, &(settings->max_retries));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_RETRY_COUNT  status = %d "
            "Output: Max retries = %ld", status, settings->max_retries));

        status |= MSP_GetProperty(E_MSP_PROP_DLD_PRG_PARAMS, &(progress_params));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_DLD_PRG_PARAMS status = %d "
            "Output: Progress Params: Byte Granularity = %ld Min Notify Interval = %ld Max Notify Interval = %ld",
            status, progress_params.byte_granularity, progress_params.min_notify_time_interval,
            progress_params.max_notify_time_interval));

        settings->notification_frequency_size = progress_params.byte_granularity;
        settings->min_notification_frequency_time = progress_params.min_notify_time_interval;
        settings->max_notification_frequency_time = progress_params.max_notify_time_interval;

        status |= MSP_GetProperty(E_MSP_PROP_MODE, &(settings->mode));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_MODE status = %d. Output: Mode = %ld",
            status, settings->mode));

        status |= MSP_GetProperty(E_MSP_PROP_INC_RETRY_FAILED, &(settings->retry_failed_flag));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_INC_RETRY_FAILED "
            "status = %d. Output: flag = %ld", status, settings->retry_failed_flag));

        status |= MSP_GetProperty(E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,
                        &(settings->retry_delay_after_max_retries));
        EPGE_DBG(("ENGAPISessionGetSettings MSP_GetProperty E_MSP_PROP_DELAY_AFTER_MAX_RETRIES "
            "status = %d. Output: delay = %ld", status, settings->retry_delay_after_max_retries));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISessionGetSettings. ERROR: Null Params Passed"));
    }

    EPGE_DBG(("ENGAPISessionGetSettings, return status = %d", status));
    EPGE_EXIT_DBG(("ENGAPISessionGetSettings"));
    return status;
}

STATUS ENGAPISessionSetSettings(_in_ SESSION_SETTINGS* settings)
{
    STATUS              status          = OK;
    CDL_PROGRESS_PARAMS progress_params = {0};

    EPGE_ENTRY_DBG(("ENGAPISessionSetSettings"));
    EPGE_DBG(("ENGAPISessionSetSettings: Input: Settings - Address = 0x%x ", settings));

    if (settings != NULL)
    {
        EPGE_DBG(("ENGAPISessionSetSettings: Input: commit_mask = 0x%x ", settings->commit_mask));

        if (settings->commit_mask & COMMIT_RETRY_FAILED_FLAG_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_INC_RETRY_FAILED, &(settings->retry_failed_flag));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_INC_RETRY_FAILED "
                "retry_failed_flag = %d status = %d", settings->retry_failed_flag, status));
        }

        if (settings->commit_mask & COMMIT_MAX_SESSION_ALLOWED_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS, &(settings->max_sesions_allowed));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS "
                "max_sesions_allowed = %ld status = %d", settings->max_sesions_allowed, status));
        }

        if (settings->commit_mask & COMMIT_MAX_RETRIES_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &(settings->max_retries));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_RETRY_COUNT "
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
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_DLD_PRG_PARAMS "
                "byte_granularity = %ld min_notify_time_interval = %ld max_notify_time_interval = %ld status = %d",
                progress_params.byte_granularity, progress_params.min_notify_time_interval,
                progress_params.max_notify_time_interval, status));
        }

        if (settings->commit_mask & COMMIT_MODE_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MODE, &(settings->mode));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_MODE mode =%ld status = %d",
                settings->mode, status));
        }

        if (settings->commit_mask & COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK)
        {
            status |= MSP_SetProperty(E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,
                            &(settings->retry_delay_after_max_retries));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_DELAY_AFTER_MAX_RETRIES "
                "delay = %ld status = %d", settings->retry_delay_after_max_retries, status));
        }

        if (settings->commit_mask & COMMIT_UPDATE_LIST_POSITION_ON_START)
        {
            status |= MSP_SetProperty(E_MSP_UPDATE_LIST_POSITION_ON_START,
                            &(settings->list_position_on_start));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_UPDATE_LIST_POSITION_ON_START "
                "list_position_on_start = %ld status = %d", settings->list_position_on_start, status));
        }
#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
        if (settings->commit_mask & COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS,
                            &(settings->max_active_transcode_session));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS "
                "max_active_transcode_session = %ld status = %d", settings->max_active_transcode_session, status));
        }
#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
        if (settings->commit_mask & COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS)
        {
            status |= MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS,
                            &(settings->max_active_transfer_session));
            EPGE_DBG(("ENGAPISessionSetSettings MSP_SetProperty COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS "
                "max_active_transfer_session = %ld status = %d", settings->max_active_transfer_session, status));
       }
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPISessionSetSettings. ERROR: Null Params Passed"));
    }

    EPGE_DBG(("ENGAPISessionSetSettings, return status = %d", status));
    EPGE_EXIT_DBG(("ENGAPISessionSetSettings"));
    return status;
}

STATUS
	ENGAPISessionGetDownloadDisableProperty(_out_ DOWNLOAD_DISABLE_PROPERTY* disable_prop)
	{
		STATUS 				status 			= ERROR;

		EPGE_ENTRY_DBG(("ENGAPISessionGetDownloadDisableProperty"));
		EPGE_DBG(("ENGAPISessionGetDownloadDisableProperty. Out Param: disable_prop = Address = 0x%x", 	disable_prop));

		if (disable_prop != NULL)
		{
			EPGE_DBG(("Calling MSP_GetProperty with Param: Property = E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED"));
			status = MSP_GetProperty(E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED,
										&(disable_prop->enabled));
			EPGE_DBG(("MSP_GetProperty returned. Status = %d, Output: Enabled = %ld", status, disable_prop->enabled));

			EPGE_DBG(("Calling MSP_GetProperty with Param: Property = E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON"));
			status |= MSP_GetProperty(E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,
										&(disable_prop->disable_reason));
			EPGE_DBG(("MSP_GetProperty returned. Status = %d, Output: Disable Reason = %ld", status, disable_prop->disable_reason));

		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPISessionGetDownloadDisableProperty. ERROR: Null Params Passed"));
		}


		EPGE_DBG(("ENGAPISessionGetDownloadDisableProperty, return status = %d", status));
		EPGE_EXIT_DBG(("ENGAPISessionGetDownloadDisableProperty"));

		return status;
	}


STATUS ENGAPISessionCreateSession(_in_ SESSION_CONFIG*  session_config,
    _out_ MEDIA_SESSION_HANDLE* session_handle)
    {
        STATUS  status  = ERROR;
        SESSION_INIT_INFO   session_init_info = {0};

        EPGE_ENTRY_DBG(("ENGAPISessionCreateSession"));

        if ((session_config != NULL) && (session_handle != NULL))
        {
            session_init_info.session_type  = (MEDIA_SESSION_TYPE)session_config->session_type;
            switch (session_init_info.session_type)
            {
                case E_CDL_MEDIA_SESSION:
                 EPGE_DBG(("ENGAPISessionCreateSession: Input: Session Config -"
                    "XProgram Id = %ld, Start Type = %ld, Queue Option = %ld,"
                    "Config Info = %ld ,session_type = %ld ",session_config->type.pdl.xprogram_id,
                    session_config->type.pdl.start_type, session_config->type.pdl.queue_option,
                    session_config->type.pdl.config_info, session_config->session_type));

                    session_init_info.type.cdl.config_info = session_config->type.pdl.config_info;
                    session_init_info.type.cdl.prog_id = session_config->type.pdl.xprogram_id;
                    session_init_info.type.cdl.queue_option =(MEDIA_SESSION_QUEUE_OPTION)session_config->type.pdl.queue_option;
                    session_init_info.type.cdl.start_type = (MEDIA_SESSION_START_TYPE)session_config->type.pdl.start_type;
                    status = OK;
                    break;

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
                case E_TRANSCODE_MEDIA_SESSION:
                    status = OK;

                    status |= APPBASE_GetContentIdentifierFromProgramId(session_config->type.transcode.src_prog_id,
                        session_init_info.type.transcode.src_content_identifier);
                    status |= APPBASE_GetContentIdentifierFromProgramId(session_config->type.transcode.dest_prog_id,
                        session_init_info.type.transcode.dest_content_identifier);
                    session_init_info.type.transcode.profile_id = session_config->type.transcode.profile_id;
                    session_init_info.type.transcode.start_type = session_config->type.transcode.start_type;
                    session_init_info.type.transcode.queue_option = session_config->type.transcode.queue_option;
                    break;

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
                case E_TRANSFER_MEDIA_SESSION:
                    memcpy((UBYTE *)session_init_info.type.transfer.src_content_identifier,
                        (UBYTE *)session_config->type.transfer.content_id,
                        EPGE_MAX_LOCATOR_URI_LENGTH);
                    session_init_info.type.transfer.context_id = session_config->type.transfer.context_id;
                    session_init_info.type.transfer.offset = session_config->type.transfer.offset;
                    status = OK;
                    break;
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

                case E_UNDEFINED_MEDIA_SESSION: /* No Break- Fall Through */
                default:
                    break;
            }

            if (status == OK)
            {
                EPGE_DBG(("Calling MSP_CreateSession with Params: Session Init Info and context Handle = 0"));
                /* Second argument is Session context handle and is currently not supported, pass 0 */
                status = MSP_CreateSession(&session_init_info, 0, session_handle);
                EPGE_DBG(("MSP_CreateSession returned. Status = %d, Output: Session Handle = %ld", status, *session_handle));

            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISessionCreateSession. ERROR: Null Params Passed"));
        }

        if (status == MSP_STATUS_ASYNC)
        {
            EPGE_DBG(("ENGAPISessionPerformSessionOperation. MSP return status = MSP_STATUS_ASYNC"));
            status = OK;
        }

        EPGE_DBG(("ENGAPISessionCreateSession, return status = %d", status));
        EPGE_EXIT_DBG(("ENGAPISessionCreateSession"));

        return status;
    }


STATUS ENGAPISessionPerformSessionOperation(_in_ MEDIA_SESSION_HANDLE	session_handle,
    _in_ SESSION_OPERATION session_operation,_in_ ULONG  operation_option)
{
    STATUS status = ERROR;
    ULONG session_type = E_UNDEFINED_MEDIA_SESSION;

    EPGE_ENTRY_DBG(("ENGAPISessionPerformSessionOperation"));

    EPGE_DBG(("ENGAPISessionPerformSessionOperation: Input: Session Handle = %ld, \
    Session Operation = %ld, Operation Option = %ld", session_handle, \
    session_operation, operation_option));

    switch(session_operation)
    {
        case SESSION_OPERATION_START:
            EPGE_DBG(("Calling MSP_StartSession with Params: Handle = %ld and Option = %ld", \
            			session_handle, operation_option));

            status = MSP_StartSession(session_handle,
            						 (MEDIA_SESSION_START_OPTION)operation_option);

            EPGE_DBG(("MSP_StartSession returned. Status = %d", status));
            break;

        case SESSION_OPERATION_PAUSE:
            EPGE_DBG(("Calling MSP_StopSession with Params: Handle = %ld and Option = %ld",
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

            EPGE_DBG(("MSP_StopSession returned. Status = %d", status));
            break;

        case SESSION_OPERATION_STOP:
            EPGE_DBG(("Calling MSP_DestroySession with Params: Handle = %ld and Option = %d" \
                "operation_option ", session_handle));

            status = MSP_GetMediaSessionProperty(session_handle, E_SESSION_PROP_TYPE, &session_type);

            switch (session_type)
            {
                case E_CDL_MEDIA_SESSION:
                    status = MSP_DestroySession(session_handle,E_SESSION_DESTROY_REMOVE_HISTORY);
                    EPGE_DBG(("MSP_DestroySession status [%ld]", status));
                    break;

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
                case E_TRANSCODE_MEDIA_SESSION:
                    status = DestroyTranscodeSession(session_handle);
                    EPGE_DBG(("DestroyTranscodeSession status [%ld]", status));
                    break;

                case E_TRANSFER_MEDIA_SESSION:  /* No break*/
                case E_UNDEFINED_MEDIA_SESSION: /* No break*/
#endif /*(FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT)*/

                default:
                    EPGE_DBG(("MSP_DestroySession not supported session_type [%ld]", session_type));
                    status = ERROR;
                    break;
            }

            EPGE_DBG(("MSP_DestroySession returned. Status = %d", status));
            break;

        default:
            EPGE_ERROR_DBG(("ENGAPISessionPerformSessionOperation. ERROR: Unkown Operation Type"));
            status = ERROR;
        break;
    }

    EPGE_DBG(("ENGAPISessionPerformSessionOperation, status = %d", status));

    if(status == MSP_STATUS_ASYNC)
    {
        EPGE_DBG(("ENGAPISessionPerformSessionOperation. MSP return status = MSP_STATUS_ASYNC"));
        status = OK;
    }

    EPGE_DBG(("ENGAPISessionPerformSessionOperation, return status = %d", status));
    EPGE_EXIT_DBG(("ENGAPISessionPerformSessionOperation"));

    return status;
}


STATUS
	ENGAPISessionGetSessionProperty(_in_ MEDIA_SESSION_HANDLE	session_handle,
									_in_ SESSION_PROPERTY		property,
									_out_ ULONG*				property_value)
	{
		STATUS status = ERROR;
		EPGE_ENTRY_DBG(("ENGAPISessionGetSessionProperty"));
		EPGE_DBG(("ENGAPISessionGetSessionProperty: Input: Session Handle = %ld, Property = %ld, \
					OutParam Property Value - Address = 0x%x", session_handle, property, \
					property_value));

		if (property_value != NULL)
		{
			EPGE_DBG(("Calling MSP_GetMediaSessionProperty with Params: Handle = %ld, Property = %ld", \
						session_handle, property));

			status = MSP_GetMediaSessionProperty(session_handle,
												property,
												property_value);

			EPGE_DBG(("MSP_GetMediaSessionProperty returned. Status = %d, Output: Property Value = %ld", \
						status, *property_value));
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPISessionGetSessionProperty. ERROR: Null Params Passed"));
		}

		EPGE_DBG(("ENGAPISessionGetSessionProperty, return status = %d", status));
		EPGE_EXIT_DBG(("ENGAPISessionGetSessionProperty"));

		return status;
	}


STATUS
	ENGAPISessionGetSessionInfo(_in_out_ SESSION_INFO* session_info)
	{
		STATUS					status			= ERROR;
		MEDIA_SESSION_HANDLE	session_handle	= 0;

		EPGE_ENTRY_DBG(("ENGAPISessionGetSessionInfo"));
		EPGE_DBG(("ENGAPISessionGetSessionInfo: InOut: Session Info -Address = 0x%x",
					session_info));

		if (session_info != NULL)
		{
			EPGE_DBG(("ENGAPISessionGetSessionInfo: Input: Session Handle = %ld", session_info->session_id));

			session_handle = session_info->session_id;

			EPGE_DBG(("Calling MSP_GetMediaSessionProperty with Params: Session Handle = %ld, \
						Property = E_SESSION_PROP_TYPE", session_handle));

			status = MSP_GetMediaSessionProperty(session_handle,
												E_SESSION_PROP_TYPE,
												&(session_info->session_type));

			EPGE_DBG(("MSP_GetMediaSessionProperty returned. status = %d, Output: Type = %ld",
						status, session_info->session_type));

			EPGE_DBG(("Calling MSP_GetMediaSessionProperty with Params: Session Handle = %ld, \
						Property = E_SESSION_PROP_PROG_ID", session_handle));

			status |= MSP_GetMediaSessionProperty(session_handle,
												E_SESSION_PROP_PROG_ID,
												&(session_info->xprogram_id));

			EPGE_DBG(("MSP_GetMediaSessionProperty returned. status = %d, Output: Type = %ld",
						status, session_info->xprogram_id));
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPISessionGetSessionInfo. ERROR: Null Params Passed"));
		}

		EPGE_DBG(("ENGAPISessionGetSessionInfo, return status = %d", status));
		EPGE_EXIT_DBG(("ENGAPISessionGetSessionInfo"));

		return status;
	}


STATUS
	ENGAPISessionGetSessionList(_in_ SESSION_LIST_FILTER*	list_filter,
								 _out_ List*				list)
	{
		STATUS	status		= ERROR;
		BOOLEAN	is_equal	= FALSE;

		EPGE_ENTRY_DBG(("ENGAPISessionGetSessionList"));
		EPGE_DBG(("ENGAPISessionGetSessionList: Input: List Filter Address = 0x%x, OutParam: List - Address = 0x%x", \
					list_filter, list));

		if ((list_filter != NULL) && (list != NULL))
		{
			is_equal = isEqualSessionFilter(list_filter,
											&f_session_list_filter);

			if((is_equal == TRUE) && (f_session_handle_list != NULL))
			{
				EPGE_DBG(("ENGAPISessionGetSessionList: Is Equal = TRUE and Session Handle List is Not NULL. \
							Set the Existing List as Output"));
				*list	= f_session_handle_list;
				status	= OK;
			}
			else
			{
				EPGE_DBG(("ENGAPISessionGetSessionList: Is Equal = FALSE or Session Handle List is NULL.  Creating the List"));
				status = CreateSessionList(list_filter, list);
			}

		/*	if (f_session_handle_list == NULL)
			{
				status = CreateSessionList(list_filter, list);
			}
			else
			{
				is_equal = isEqualSessionFilter(list_filter,
												&f_session_list_filter);
				if (is_equal == TRUE)
				{
					*list		= f_session_handle_list;
					status		= OK;
				}
				else
				{
					status = CreateSessionList(list_filter, list);
				}
			} */
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPISessionGetSessionList. ERROR: Null Params Passed"));
		}

		EPGE_DBG(("ENGAPISessionGetSessionList, return status = %d", status));
		EPGE_EXIT_DBG(("ENGAPISessionGetSessionList"));

		return status;
	}


STATUS
	ENGAPISessionDestroySessionList(_in_ SESSION_LIST_FILTER* list_filter)
	{
		EPGE_ENTRY_DBG(("ENGAPISessionDestroySessionList"));

		EPGE_DBG(("Calling MSP_DestroySessionViewHandle with Params: Handle = %ld", f_view_handle));
		MSP_DestroySessionViewHandle(f_view_handle);
		EPGE_DBG(("MSP_DestroySessionViewHandle returned"));

		memset(&f_session_list_filter, 0, sizeof(SESSION_LIST_FILTER));

		EPGE_DBG(("Calling List_Delete with Param: List = 0x%x", f_session_handle_list));
		List_Delete(f_session_handle_list);
		EPGE_DBG(("List_Delete returned"));

		f_session_handle_list	= NULL;
		f_view_handle			= 0;

		EPGE_EXIT_DBG(("ENGAPISessionDestroySessionList"));
		return OK;
	}


STATUS
	ENGAPISessionGetSessionID(_in_  LOCATOR* 				xtv_event_locator,
							  _out_ MEDIA_SESSION_HANDLE*	session_handle,
							  _in_  MEDIA_SESSION_QUERY_TYPE session_query_type)
	{
		MEDIA_SESSION_QUERY_INFO	query 	= {0};
		MEDIA_SESSION_HANDLE        	handle 	= INVALID_HANDLE_VALUE;
		STATUS						status	= ERROR;

		EPGE_ENTRY_DBG(("ENGAPISessionGetSessionID"));
		EPGE_DBG(("ENGAPISessionGetSessionID: Input: XTV Event Locator - Address = 0x%x, Session Handle - Address = 0x%x", \
					xtv_event_locator, session_handle));

		if(xtv_event_locator != NULL && session_handle != NULL)
		{
			if(xtv_event_locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
			{
				EPGE_DBG(("ENGAPISessionGetSessionID: Input: XTV Event Locator - Program Id = %ld", \
							xtv_event_locator->loc.xtv_prog_id));

				query.query_type 	= session_query_type;
				query.type.prog_id = xtv_event_locator->loc.xtv_prog_id;

				EPGE_DBG(("Calling MSP_FindSession"));
				MSP_FindSession(query, &handle);
				EPGE_DBG(("MSP_FindSession returned. Output: Handle = %ld", handle));
			}
			else
			{
				EPGE_DBG(("ENGAPISessionGetSessionID: NOTICE: Locator Type is Not XTV"));
			}
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPISessionGetSessionID. ERROR: Null Params Passed"));
		}

		if(handle != INVALID_HANDLE_VALUE)
		{
			*session_handle = handle;
			status = OK;
			EPGE_DBG(("ENGAPISessionGetSessionID, session_handle = %d", *session_handle));
		}
		else
		{
			EPGE_DBG(("ENGAPISessionGetSessionID. NOTICE: Session Not Found"));
		}

		EPGE_DBG(("ENGAPISessionGetSessionID status = %d", status));
		EPGE_EXIT_DBG(("ENGAPISessionGetSessionID"));
		return status;
	}

STATUS ENGAPISessionGetMspBusyState(_out_ BOOLEAN *is_busy)
{
    STATUS status = ERROR;
    MSP_STATUS ret = MSP_STATUS_ERR;

    EPGE_ENTRY_DBG(("ENGAPISessionGetMspBusyState"));

    if (is_busy != NULL)
    {
        ret = MSP_GetProperty(E_MSP_PROP_IS_PDL_BUSY, is_busy);

        if(ret == MSP_STATUS_OK)
        {
            status = OK;
        }

        EPGE_DBG(("ENGAPISessionGetMspBusyState: ret = %ld, status = %d, msp_state = %d", ret, status, *is_busy));
    }

    EPGE_EXIT_DBG(("ENGAPISessionGetMspBusyState"));

    return status;
}

STATUS ENGAPISessionEnableDownloadSessions(_in_ BOOLEAN enable)
{
    STATUS status = ERROR;
    MSP_STATUS msp_status = MSP_STATUS_ERR;

    EPGE_ENTRY_DBG(("ENGAPISessionEnableDownloadSessions"));
    EPGE_DBG(("ENGAPISessionEnableDownloadSessions: enable = %d", enable));

    msp_status = MSP_SetProperty(E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &enable);
    EPGE_DBG(("ENGAPISessionEnableDownloadSessions: MSP_SetProperty()"
        " returned Status = %d", msp_status));

    if ((msp_status == MSP_STATUS_OK) || (msp_status == MSP_STATUS_ASYNC))
    {
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISessionEnableDownloadSessions: MSP_SetProperty"
            "(E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED) failed."));
    }

    EPGE_EXIT_DBG(("ENGAPISessionEnableDownloadSessions"));
    return status;
}

STATUS ENGAPISessionGetPDLPlaybackSettings(_out_ PDL_PLAYBACK_SETTINGS *pdl_playback_settings)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);

    if (OK == status)
    {
        *pdl_playback_settings = general_settings_ex.pdl_playback_setting;
    }
    return status;
}

STATUS ENGAPISessionSetPDLPlaybackSettings(_in_ PDL_PLAYBACK_SETTINGS playback_mode)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);

    if (OK == status)
    {
        general_settings_ex.pdl_playback_setting = playback_mode;
        status = STORAGE_PutGeneralSettingsEx(&general_settings_ex);
    }
    return status;
}

BOOLEAN ENGAPISessionIsRegisteredToMsp(void)
{
    return f_is_registered_to_msp ;
}


/**************************************************************************************
								 INTERNAL FUNCTIONS
 **************************************************************************************/

STATUS SESSION_Handler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    PL_SESSION_STATUS* session_payload  = NULL;

    EPGE_DBG(("SESSION_Handler: Input: Event = 0x%x, Payload - Address = 0x%x", event, payload));

    if (payload != NULL)
    {
        session_payload = (PL_SESSION_STATUS*)payload;

        if ((f_session_status_cb != NULL) &&
            (session_payload->reason_payload.reason == E_MSP_NOTIFY_SESSION_COMPLETED))
        {
            f_session_status_cb();
        }

        EPGE_DBG(("SESSION_Handler: Input: Payload -XTV Prog ID =%ld,"      \
                  "id = %d, reason = %d, session_type = %d",     \
                    session_payload->xtv_program_id,                        \
                    session_payload->identifier,                \
                    session_payload->reason_payload.reason,                    \
                    session_payload->session_type));

        switch (session_payload->session_type)
        {
#ifdef FEATURE_IP_PDL
            case E_CDL_MEDIA_SESSION:
            {
                status = ProcessPDLSessionEvent(session_payload);
                break;
            }
#endif /* FEATURE_IP_PDL */

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
            case E_TRANSCODE_MEDIA_SESSION:
            {
                status = ProcessTranscodeSessionEvent(&session_payload->reason_payload);
                break;
            }

            case E_TRANSFER_MEDIA_SESSION:
            {
#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
                status = ProcessTransferSessionEvent(&session_payload->reason_payload);
#else
		  status = OK;
#endif /* ENABLE_MEDIA_GATEWAY */
                break;
            }
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT)*/

            case E_UNDEFINED_MEDIA_SESSION: /* No Break */
            default:
                EPGE_DBG(("SESSION_Handler: session_payload->session_type %d", session_payload->session_type));

        }
    }
    else
    {
        EPGE_ERROR_DBG(("SESSION_Handler. ERROR: Null Params Passed"));
    }

    EPGE_DBG(("SESSION_Handler: Return status = [%d]",status));
    return OK;
}

void SESSION_Initialize(void)
{
    /* With PPM enabled, MSP will be initialized inside PPM Task.
       Also presently only FEATURE_IP_PDL is supported in PPM. Once it's
       supported below extra check for FEATURE_IP_PDL can be removed */
#if (defined ENABLE_UNIFIED_PLANNER_SUPPORT && defined FEATURE_IP_PDL)
    f_is_registered_to_msp = TRUE;
#else
    SESSION_SETTINGS settings = {0};
    /* Legacy case without PPM */
    MSP_STATUS  status  = MSP_STATUS_ERR;

    /* CSCuy48849: register callback first before using this MSP API's as
       it is observed the session start notifcation is missed */
status = RegisterSessionCallback();

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
    CLIENT_SESSION_SETTINGS client_session_settings = {0};

    CLIENT_GetDefaultSessionSettings (&client_session_settings);
    settings.max_active_transcode_session = client_session_settings.max_active_transcode_session;
    settings.commit_mask |= COMMIT_MAX_ACTIVE_TRANSCODE_SESSIONS;
    settings.max_active_transfer_session = client_session_settings.max_active_transfer_session;
#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
    settings.commit_mask |= COMMIT_MAX_ACTIVE_TRANSFER_SESSIONS;
#endif /* ENABLE_MEDIA_GATEWAY */
    settings.list_position_on_start = TRUE;
    settings.commit_mask |= COMMIT_UPDATE_LIST_POSITION_ON_START;
    settings.mode = E_MSP_MODE_AUTOMATIC;
    settings.commit_mask |= COMMIT_MODE_MASK;
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

#if (defined FEATURE_IP_PDL && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT) && !(defined FEATURE_SYNC_AND_GO))

    if (TRUE == CLIENT_IsListPostionUpdateRequireOnBootup())
    {
        settings.list_position_on_start = TRUE;
        settings.commit_mask |= COMMIT_UPDATE_LIST_POSITION_ON_START;
    }
#endif /*(defined FEATURE_IP_PDL && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))*/

    status |= ENGAPISessionSetSettings(&settings);

    EPGE_DBG(("SESSION_Initialize: Return status = [%d]",status));
#endif
}

void
SESSION_UnInitialize(void)
{
    /* With PPM enabled, MSP will be disabled inside PPM Task.
       Also presently only FEATURE_IP_PDL is supported in PPM. Once it's
       supported below extra check for FEATURE_IP_PDL can be removed */
#if (defined ENABLE_UNIFIED_PLANNER_SUPPORT && defined FEATURE_IP_PDL)
    f_is_registered_to_msp = FALSE;
#else
    MSP_STATUS    status          = MSP_STATUS_ERR;

    /* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
        Pass the client Id MSP_CLIENT_ID_ALL so that MSP given all the notification which belongs to LPS
        client ID [with LPS build] and AppEngine client ID [without LPS build] */
    status = MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL,
                                                         NULL,
                                                         NULL,
                                                         NULL);
     EPGE_DBG(("MSP_RegNotifyFunc returned. Status = %d", status));

    /* If session is not initialized and if we try to uninitialize it in that case
    the default value of status i.e. MSP_STATUS_OK will be returned.*/
    if (status == MSP_STATUS_OK)
    {
        f_is_registered_to_msp = FALSE;
    }
    else
    {
        f_is_registered_to_msp = TRUE;
    }
#endif
}

void SESSION_SetStatusCallback(_in_ SessionStatusCB callback)
{
    f_session_status_cb = callback;
}

void SESSION_GetSessionHandleFromXProgId(_in_ XPROGRAM_ID xprog_id, _out_ MEDIA_SESSION_HANDLE *media_session_handle)
{
    MEDIA_SESSION_QUERY_INFO media_session_query = {0};

    EPGE_DBG(("SESSION_GetSessionHandleFromXProgId : xprog_id[%d]", xprog_id));
    media_session_query.query_type = E_QUERY_BY_XPROGRAM_ID;
    media_session_query.type.prog_id = xprog_id;
    MSP_FindSession(media_session_query, media_session_handle);
    EPGE_DBG(("SESSION_GetSessionHandleFromXProgId : media_session_handle[%d]", *media_session_handle));
}

void SESSION_ClearCachedMonitorID(void)
{
#if (defined ENABLE_UNIFIED_PLANNER_SUPPORT && defined FEATURE_IP_PDL)
    /* PPM manages the sesion monitor */
    PPM_SESSION_ClearCachedMonitorID();
#else
    f_active_session_monitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
#endif
}

ULONG SESSION_GetCachedMonitorID(void)
{
#if (defined ENABLE_UNIFIED_PLANNER_SUPPORT && defined FEATURE_IP_PDL)
    /* PPM manages the sesion monitor */
    return PPM_SESSION_GetCachedMonitorID();
#else
    return f_active_session_monitor_handle;
#endif
}

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
STATUS SESSION_CoreEventHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("SESSION_CoreEventHandler: event = %d", event));

    if(NULL == payload)
    {
        EPGE_ERROR_DBG(("SESSION_CoreEventHandler: Payload is NULL"));
        return status;
    }

    switch(event)
    {
        case AP_EV_TRANSCODE_REQUEST_TRANSFER_START:

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
            status = ProcessTransferStartRequest((PL_REQUEST_START_CONTENT_TRANSFER *)payload);
#else
            status = OK;
#endif /* ENABLE_MEDIA_GATEWAY */

            break;

        default:
            EPGE_DBG(("STREAMSTATE_CoreEventHandler: In default case"));
            break;
    }
    return status;
}

STATUS SESSION_SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data)
{
    STATUS status = ERROR;
    MSP_STATUS  msp_status = MSP_STATUS_ERR;
    SESSION_LIST_FILTER  list_filter = {0};
    MSP_VIEW_HANDLE view_handle = 0;
    BOOL reording_allowed = FALSE;

    list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
    list_filter.session_type = E_TRANSCODE_MEDIA_SESSION;
    list_filter.sort_order = E_SORT_LIST_POSN;

    status = CreateSessionViewHandle(&list_filter, &view_handle,&reording_allowed);
    EPGE_DBG(("SESSION_SetSessionPosition: status[%d],view_handle[%d],"
        "reording_allowed[%d]", status, view_handle, &reording_allowed));

    if ((OK == status) && (INVALID_VIEW_HANDLE != view_handle))
    {
        msp_status = MSP_SetSessionPosition(view_handle, media_session_handle,
            new_position, user_data);
        EPGE_DBG(("MSP_SetSessionPosition: new_position[%ld],msp_status[%d]",
            new_position, msp_status));
    }
    else
    {
        EPGE_ERROR_DBG(("MSP_SetSessionPosition: view_handle[%ld],msp_status[%d]",
            view_handle, msp_status));
    }
    return msp_status;
}

void SESSION_DestroyAllSession(_in_ MEDIA_SESSION_TYPE session_type,
    _in_ MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    SESSION_LIST_FILTER session_list_filter = {0};
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    List session_list = 0;
    ULONG session_list_size = 0;
    ULONG session_index = 0;
    STATUS status = ERROR;

    EPGE_DBG(("SESSION_DestroyAllSession: session_type = %d, suspend_reason = %d",
        session_type, destroy_option));
    session_list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
    session_list_filter.session_type = session_type;

    status = ENGAPISessionGetSessionList(&session_list_filter, &session_list);
    session_list_size = List_GetNumberOfItems(session_list);
    EPGE_DBG(("SESSION_DestroyAllSession:  session_list_size = %d", session_list_size));
    if ((status == OK) && (session_list_size > 0))
    {
        for (session_index = 0; session_index < session_list_size; session_index++)
        {
            session_handle = (MEDIA_SESSION_HANDLE)List_GetDataAtIndex(session_list,
                session_index);
            EPGE_DBG(("SESSION_DestroyAllSession: session_handle = %ld", session_handle));
            if (session_handle != INVALID_HANDLE_VALUE)
            {
                MSP_DestroySession(session_handle, destroy_option);
            }
        }
        ENGAPISessionDestroySessionList(&session_list_filter);
    }
}

/* Function to handle the disable of PVR for this module */
void SESSION_HandleDisablePVR(void)
{
    SESSION_DestroyAllSession(E_TRANSFER_MEDIA_SESSION, E_SESSION_DESTROY_REMOVE_HISTORY);
}

#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

/**************************************************************************************
									STATIC FUNCTIONS
 **************************************************************************************/

static void NotifySessionStatus(_in_ ULONG session_id, _in_ ULONG reason,
						_in_ ULONG xtv_program_id, _in_ ULONG data_param1,
						_in_ ULONG data_param2, _in_ ULONG data_param3,
						_in_ ULONG data_param4)
	{
	    	 EPGE_DBG(("NotifySessionStatus: Input: Session ID = %ld, Reason = %ld, XTV Prog ID = %ld data1 = %ld data2 = %ld data3= %ld data4 = %ld", \
			 		 session_id, reason, xtv_program_id, data_param1, data_param2, data_param3, data_param4));

	       if(NotifySessionStatusHandler != NULL)
	       {
	        	EPGE_DBG(("Calling NotifySessionStatusHandler"));
			NotifySessionStatusHandler(session_id, reason, xtv_program_id, data_param1, data_param2, data_param3, data_param4);
	       }
		else
		{
			EPGE_DBG(("NotifySessionStatusHandler is NULL. Unable to Notify Session Status to Application"));
		}
	}


static void HandleSessionNotification(_in_ MSP_NOTIFY_PAYLOAD *payload)
{
    PL_SESSION_STATUS   session_payload = {0};
    SESSION_INFO  session_info = {0};
    MSP_STATUS  msp_status  = MSP_STATUS_ERR;
    MSP_SESSION_PROGRESS_PAYLOAD* progress_payload = NULL;
    MSP_SESSION_ACTIVE_SUMMARY* summary_payload = NULL;
#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
    MSP_REORDER_PAYLOAD* reorder_payload = NULL;
#endif

    if(payload != NULL)
    {
        EPGE_DBG(("HandleSessionNotification: Input: Payload - Identifier = %ld, Reason = %ld, Data = %ld", \
            payload->identifier, payload->reason, payload->data));

#ifdef FEATURE_REMOTEDIAG_PANORAMA

        /* Call Panorama tracker to handle msp notifications */
        PAN_TRACKER_HandleMSPNotification(payload);

#endif /* FEATURE_REMOTEDIAG_PANORAMA */

        /* Session status common info and reason info are filled using msp payload,
        finally Session status is posted to apptask */

        /* Session status common datas are filled here */
        session_info.session_id = payload->identifier;
        msp_status = ENGAPISessionGetSessionInfo(&session_info);
        if (msp_status == MSP_STATUS_OK)
        {
            session_payload.xtv_program_id = session_info.xprogram_id;
            session_payload.session_type = session_info.session_type;
        }

#ifdef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
	if (session_payload.session_type == E_TRANSFER_MEDIA_SESSION)
	{
          EPGE_DBG(("HandleSessionNotification: E_TRANSFER_MEDIA_SESSION - no action !!"));

	  return;
        }
#endif /* ENABLE_MEDIA_GATEWAY */
		
        session_payload.identifier = payload->identifier;
        EPGE_DBG(("HandleSessionNotification Status = %d, xtv_program_id = %ld,"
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

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
            case E_MSP_NOTIFY_REORDERING_COMPLETED:
            case E_MSP_NOTIFY_REORDERING_FAILED:
                if (NULL != ((void*)payload->data))
                {
                    reorder_payload = (MSP_REORDER_PAYLOAD*)payload->data;
                    session_payload.reason_payload.info.reorder_info = *reorder_payload;
                }
                break;
#endif  /*(FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT)*/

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

        /* Session payload is self-posted to apptask*/
        APISendSelfEvent(AP_EV_MISC_SESSION_EVENT, &session_payload, sizeof(PL_SESSION_STATUS));
        EPGE_DBG(("Called APISendSelfEvent with Params: Event ="
                  "AP_EV_MISC_SESSION_EVENT, Payload = Input payload plus" \
                  "XTV Program ID = %ld, Size = %ld", session_payload.xtv_program_id,
                   sizeof(PL_SESSION_STATUS)));
    }
    else
    {
        EPGE_ERROR_DBG(("HandleSessionNotification. ERROR: Null Params Passed"));
    }
}

static STATUS CreateSessionList(_in_ SESSION_LIST_FILTER* list_filter, _out_ List* list)
{
    STATUS status  = ERROR;
    BOOL reording_allowed = FALSE;
    MSP_STATUS  msp_status  = MSP_STATUS_ERR;

    EPGE_DBG(("CreateSessionList: Input: List Filter - Address = 0x%x,"        \
        "OutParam: List - Address = 0x%x", list_filter, list));

    f_session_handle_list = NULL;
    f_session_handle_list = List_New();

    if (f_session_handle_list != NULL && list_filter != NULL)
    {
        msp_status = CreateSessionViewHandle(list_filter,&f_view_handle,&reording_allowed);

        if (msp_status == MSP_STATUS_OK)
        {
            EPGE_DBG(("Calling MSP_GetSessionList with Param: Handle = %ld", f_view_handle));
            msp_status = MSP_GetSessionList(f_view_handle,f_session_handle_list);
            EPGE_DBG(("MSP_GetSessionList returned. Status = %d. Output: "          \
                "Session List - Address = 0x%x",  msp_status, f_session_handle_list));

            if (msp_status == MSP_STATUS_OK)
            {
                *list = f_session_handle_list;
                f_session_list_filter = *list_filter;
                status = OK;
            }
            else
            {
                EPGE_DBG(("CreateSessionList: ERROR: in MSP_GetSessionList"));
            }
        }
        else
        {
            EPGE_DBG(("CreateSessionList: ERROR: in MSP_CreateSessionViewHandle"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CreateSessionList. ERROR: Null Params Passed"));
    }

    EPGE_DBG(("CreateSessionList, return status = %d", status));
    return status;
}


static BOOLEAN isEqualSessionFilter(_in_ SESSION_LIST_FILTER* filter1, _in_ SESSION_LIST_FILTER* filter2)
{
    BOOLEAN is_equal = FALSE;

    EPGE_DBG(("isEqualSessionFilter:Input:Filter 1 -Type[%ld],SortOrder[%ld],SessionType[%d]",
        filter1->filter_type, filter1->sort_order, filter1->session_type));
    EPGE_DBG(("isEqualSessionFilter:Input:Filter 2 -Type[%ld],SortOrder[%ld],SessionType[%d]",
        filter2->filter_type, filter2->sort_order, filter1->session_type));

    if ((filter1->filter_type == filter2->filter_type) &&
        (filter1->sort_order  == filter2->sort_order) &&
        (filter1->session_type  == filter2->session_type))
        {
            is_equal = TRUE;
        }

    EPGE_DBG(("isEqualSessionFilter: Return Value: Is Equal = %d", is_equal));
    return is_equal;
}

#ifdef FEATURE_IP_PDL
static void HandleSessionStartedEvent(_in_ XPROGRAM_ID xprog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PPB_CONFIG ppb_config = {0};
    XULONG monitor_id = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
    BOOLEAN enough_content = FALSE;
    BOOLEAN is_purchase_monitor = FALSE;
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
    PURCHASE_REQUEST_CALLER req_caller = 0;
    LOCATOR xtv_evt_locator = {0};

    is_purchase_monitor = TRUE;
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

    if (f_active_session_monitor_handle == XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL)
    {
        ppb_config.ppb_mode = PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET1;
        ppb_config.offset   = 0;

        xstatus = ENGAPIStreamCreateMonitor(xprog_id, &ppb_config,
                                &monitor_id, &enough_content, is_purchase_monitor);
        EPGE_DBG(("HandleSessionStartedEvent : xstatus[%d] enough_content[%d]",
                                xstatus, enough_content));
        if (xstatus == XSTATUS_OK)
        {
            f_active_session_monitor_handle = monitor_id;
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
            xtv_evt_locator.loc.xtv_prog_id = xprog_id;
            xtv_evt_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            req_caller = (enough_content == TRUE) ?
                        PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY :
                        PURCHASE_REQUEST_CALLER_SESSION_START;
            PURCHASE_QueryPurchaseOption(&xtv_evt_locator, NULL, req_caller);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
        }
   }
   else
   {
        EPGE_DBG(("HandleSessionStartedEvent: Prev. Monitor was not destroyed"));
   }

   return;
}

static STATUS ProcessPDLSessionEvent(PL_SESSION_STATUS* pdl_session_payload)
{
    STATUS  status = OK;
    ULONG data_param1 = 0;
    ULONG data_param2 = 0;
    ULONG data_param3 = 0;
    ULONG data_param4 = 0;
    MSP_SESSION_PROGRESS_PAYLOAD *progress_payload = NULL;
    MSP_SESSION_ACTIVE_SUMMARY* summary_payload = NULL;
    ULONG notify_reason = pdl_session_payload->reason_payload.reason;
    XPROGRAM_ID prog_id = 0;

#ifdef FEATURE_AMS
    BOOLEAN ams_logging = FALSE;
    AMS_DATA_BUCKET ams_data = {{0}};
#endif /* FEATURE_AMS */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    if (E_MSP_NOTIFY_SESSION_PROGRESS == notify_reason)
    {
        progress_payload = &pdl_session_payload->reason_payload.info.progress_info;
        data_param1 = progress_payload->xfer_size_kb;
        data_param2 = progress_payload->xfer_rate_kbps;

        EPGE_DBG(("ProcessPDLSessionEvent<E_MSP_NOTIFY_SESSION_PROGRESS>:"
            "Data param1 =%ld, Data param2 = %ld", data_param1, data_param2));
    }
    else if (E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY == notify_reason)
    {
        summary_payload = &pdl_session_payload->reason_payload.info.session_summary_info;
        data_param1 = summary_payload->info.download_session.dld_size;
        data_param2 = summary_payload->info.download_session.dld_xfer_rate;
        data_param3 = summary_payload->info.download_session.dld_retry_count;
        data_param4 = summary_payload->info.download_session.dld_redirect_count;

        EPGE_DBG(("ProcessPDLSessionEvent<E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY>:"
            "Data param1 =%ld, Data param2 = %ld, Data param3 = %ld, Data param4 = %ld", data_param1, data_param2,data_param3,data_param4));
    }
    else
    {

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if(EMS_RunLevelState_IsRunning())
        {
            ems_msg.msg_class = E_EMS_SRV_CLASS_VOD_STATUS;
            ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_VOD_DOWNLOAD;
            ems_msg.info.vod_download_data.xtv_program_id = pdl_session_payload->xtv_program_id;
            ems_msg.info.vod_download_data.notify_reason = notify_reason;
            ems_msg.info.vod_download_data.suspend_reason = pdl_session_payload->reason_payload.info.status_info;
            EMS_MONITOR_SendMessage(&ems_msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        data_param1 = pdl_session_payload->reason_payload.info.status_info;

        if ((E_MSP_NOTIFY_SESSION_STARTED == notify_reason) || \
            (E_MSP_NOTIFY_SESSION_RETRY_ATTEMPT == notify_reason) || \
            (E_MSP_NOTIFY_SESSION_REDIRECT_ATTEMPT == notify_reason))
        {
            EPGE_DBG(("ProcessPDLSessionEvent: E_MSP_NOTIFY_SESSION_STARTED/RETRIED prog_id[%d]",
                pdl_session_payload->xtv_program_id));

            HandleSessionStartedEvent(pdl_session_payload->xtv_program_id);

#ifdef FEATURE_AMS
        /* AMS Engine is mainating only started, stopped, completed status,
           hence aviod AMS Logging for other than E_MSP_NOTIFY_SESSION_STARTED */
        if (E_MSP_NOTIFY_SESSION_STARTED == notify_reason)
        {
            ams_data.data_set.vod_data.download_status = AMS_VOD_DOWNLOAD_STATUS_STARTED;
            ams_logging = TRUE;
        }
#endif /* FEATURE_AMS */
        }
        else if ((E_MSP_NOTIFY_SESSION_STOPPED == notify_reason) ||
                 (E_MSP_NOTIFY_SESSION_COMPLETED == notify_reason) ||
                 (E_MSP_NOTIFY_SESSION_DESTROYED == notify_reason))
        {
            EPGE_DBG(("ProcessPDLSessionEvent: E_MSP_NOTIFY_SESSION_STOPPED"));
#ifdef FEATURE_AMS
            if (E_MSP_NOTIFY_SESSION_COMPLETED == notify_reason)
            {
                ams_data.data_set.vod_data.download_status = AMS_VOD_DOWNLOAD_STATUS_COMPLETED;
                ams_data.data_set.vod_data.completion_status =
                (E_XREC_ERR_REASON_OK == pdl_session_payload->reason_payload.info.status_info)?
                                            AMS_VOD_DOWNLOAD_COMPLETION_STATUS_SUCCESS:
                                            AMS_VOD_DOWNLOAD_COMPLETION_STATUS_FAILURE;
                ams_logging = TRUE;
            }
            else if (E_MSP_NOTIFY_SESSION_STOPPED == notify_reason)
            {
                ams_data.data_set.vod_data.download_status = AMS_VOD_DOWNLOAD_STATUS_STOPPED;
                ams_data.data_set.vod_data.stop_reason =
                (E_SUSPEND_REASON_STOPPED_BY_USER == pdl_session_payload->reason_payload.info.status_info) ?
                                                    AMS_VOD_DOWNLOAD_STOP_REASON_USER_STOPPED :
                                                    AMS_VOD_DOWNLOAD_STOP_REASON_SYSTEM_STOPPED;

                if(ams_data.data_set.vod_data.stop_reason == AMS_VOD_DOWNLOAD_STOP_REASON_SYSTEM_STOPPED)
                {
                    ams_data.data_set.vod_data.completion_status = AMS_VOD_DOWNLOAD_COMPLETION_STATUS_FAILURE;                                  
                }
                else
                {
                    ams_data.data_set.vod_data.completion_status = AMS_VOD_DOWNLOAD_COMPLETION_STATUS_INVALID;
                }
                ams_logging = TRUE;
            }
#endif /* FEATURE_AMS */

            if (f_active_session_monitor_handle != XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL)
            {
                /* Compare whether the notification came for the monitored program id or not.
                   If not, ignore the notification else destro the monitor session.
                 */
                if (XPVR_CTRANSFER_GetMonitorProgramId(f_active_session_monitor_handle, &prog_id) == XSTATUS_OK)
                {
                    if (prog_id == pdl_session_payload->xtv_program_id)
                    {
                        ENGAPIStreamDestroyMonitor(f_active_session_monitor_handle);
                        SESSION_ClearCachedMonitorID();
                    }
                }
            }
        }
    }

#ifdef FEATURE_AMS
 /* AMS logging shall happen only for session status that is either started, stopped or completed  */
    if (TRUE == ams_logging)
    {
        ams_data.ams_log_info.data_type = AMS_DATA_TYPE_VOD_DOWNLOAD;
        ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
        ams_data.data_set.vod_data.xtv_program_id = pdl_session_payload->xtv_program_id;

            status = ENGAPIAMSDataMakePayloadAndLog(&ams_data);
            EPGE_DBG(("ProcessPDLSessionEvent: ENGAPIAMSDataMakePayloadAndLog status[%d] prog_id[%d] "
                    "download status[%d] stop reason[%d] completion status[%d]", status,
                    ams_data.data_set.vod_data.xtv_program_id,
                    ams_data.data_set.vod_data.download_status,
                    ams_data.data_set.vod_data.stop_reason,
                    ams_data.data_set.vod_data.completion_status));
        ams_logging = FALSE;
    }
#endif /* FEATURE_AMS */

    NotifySessionStatus((ULONG)pdl_session_payload->identifier,
                        (ULONG)pdl_session_payload->reason_payload.reason,
                        (ULONG)pdl_session_payload->xtv_program_id,
                        data_param1, data_param2,data_param3, data_param4);

    EPGE_DBG(("ProcessPDLSessionEvent: NotifySessionStatus to application"));
    return status;
}
#endif /* FEATURE_IP_PDL */

/* Registering the Callback function with MSP to get session notifications */
static STATUS RegisterSessionCallback(void)
{
    MSP_STATUS  status  = MSP_STATUS_ERR;

    EPGE_DBG(("Calling MSP_RegNotifyFunc(%ld,NULL, NULL, %ld)", MSP_CLIENT_ID_ALL,HandleSessionNotification));

    /* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
        Pass the client Id MSP_CLIENT_ID_ALL so that MSP gives all the sessions which belongs to LPS
        client ID [with LPS build] and AppEngine client ID [without LPS build] */
       status = MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL,
                                                        NULL, NULL, HandleSessionNotification);

        EPGE_DBG(("MSP_RegNotifyFunc returned. Status = %d", status));

        /* If session is already initialized and if we again try to initialize it in that case
        session will be uninitialized and initialized again.*/
        if (status == MSP_STATUS_OK)
        {
            f_is_registered_to_msp = TRUE;
        }
        else
        {
            f_is_registered_to_msp = FALSE;
        }

    return status;
}

static ULONG CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed)
{
    MSP_VIEW_CREATE_PARAMS view_params = {0};
    ULONG  msp_status  = MSP_STATUS_ERR;

    EPGE_DBG(("CreateSessionViewHandle"));
    if (list_filter != NULL || view_handle != NULL)
    {
		/* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
      	Pass the client Id MSP_CLIENT_ID_ALL so that MSP gives all the sessions which belongs to LPS
     	client ID [with LPS build] and AppEngine client ID [without LPS build] */
        view_params.client_id   = MSP_CLIENT_ID_ALL;

		view_params.sess_filter = list_filter->filter_type;
        view_params.sess_sort_order = list_filter->sort_order;
        view_params.session_type = list_filter->session_type;

        EPGE_DBG(("Calling MSP_CreateSessionViewHandle with params: View Params -" \
            "Client ID = %ld, Session Filter = %ld, Session Sort Order = %ld,"     \
            "Session Type = %ld",view_params.client_id, view_params.sess_filter,   \
            view_params.sess_sort_order,view_params.session_type));

        msp_status = MSP_CreateSessionViewHandle(view_params, view_handle,
            reording_allowed);

        EPGE_DBG(("MSP_CreateSessionViewHandle returned. Status = %d.Output: "     \
            "View Handle = %ld, Reording_allowed  = %d", msp_status, view_handle,\
            *reording_allowed));
    }
    else
    {
        EPGE_ERROR_DBG(("CreateSessionViewHandle. ERROR: Null Params Passed"));
    }

    EPGE_DBG(("CreateSessionViewHandle msp_status[%d]",msp_status));
    return msp_status;
}

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
static STATUS ProcessTranscodeSessionEvent(_in_ MSP_REASON_PAYLOAD* transcode_payload)
{
    STATUS status = ERROR;
    CDS_ACTION_DESCRIPTOR_DATA action_reply_data = {0};
    MSP_REORDER_PAYLOAD* reorder_payload = NULL;

    if (transcode_payload == NULL)
    {
        EPGE_ERROR_DBG(("ProcessTranscodeSessionEvent: Invalid Notify Payload"));
        return ERROR;
    }

    EPGE_DBG(("ProcessTranscodeSessionEvent Payload info: Notify Reason[%ld]",
        transcode_payload->reason));

    switch (transcode_payload->reason)
    {
        case E_MSP_NOTIFY_REORDERING_COMPLETED: /* Fall Through- No break */
        case E_MSP_NOTIFY_REORDERING_FAILED:
        {
            reorder_payload = &transcode_payload->info.reorder_info;
            if (reorder_payload != NULL)
            {
                EPGE_DBG(("ProcessTranscodeSessionEvent Payload info cookie[%ld],"     \
                    "Reorder Notify reason:[%ld]", reorder_payload->cookie,            \
                    reorder_payload->reason));

                action_reply_data.action_id = CDS_ACTION_TFM_SET_TRANSCODE_POSITION;
                action_reply_data.action_status = reorder_payload->reason;
                action_reply_data.private_data = reorder_payload->cookie;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("ProcessTranscodeSessionEvent: Invalid Reorder Notify Payload"));
            }
            break;
        }

        default:
            break;
    }

    if (status == OK)
    {
        status = LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus(&action_reply_data);
        EPGE_DBG(("LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus status[%d]",status));
    }

    EPGE_DBG(("ProcessTranscodeSessionEvent status[%d]",status));
    return status;
}

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
static STATUS ProcessTransferSessionEvent(_in_ MSP_REASON_PAYLOAD* transfer_payload)
{
    EPGE_DBG(("ProcessTransferSessionEvent calling "));
    return OK;
}
#endif /* ENABLE_MEDIA_GATEWAY */

static STATUS DestroyTranscodeSession(_in_ MEDIA_SESSION_HANDLE session_handle)
{
    STATUS msp_status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_event_locator = {0};
    LPS_TRANSCODE_STATE transcode_state = LPS_TRANSCODE_STATE_NONE;
    MEDIA_SESSION_DESTROY_OPTION destroy_option = E_SESSION_DESTROY_NORMAL;

    msp_status = MSP_GetMediaSessionProperty(session_handle,
        E_SESSION_PROP_PROG_ID, &xtv_event_locator.loc.xtv_prog_id);

    if (msp_status == MSP_STATUS_OK)
    {
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

        xstatus = ENGAPIXtvEimGetXTVEventSideloadState(&xtv_event_locator, TRANSCODE_STATE, (USHORT *)&transcode_state);
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventSideloadState xstatus = [%ld],"
            "transcode_status_info = [%ld]", xstatus, transcode_state));

        if (XSTATUS_OK == xstatus)
        {
            /* If transcode status is failed (or) No content,the booked entry from
            xcatalog has to be removed. As Partial transcoded contents are supported */
            if ((transcode_state == LPS_TRANSCODE_STATE_FAILED) ||
                (transcode_state == LPS_TRANSCODE_STATE_BOOKED))
            {
                destroy_option = E_SESSION_DESTROY_REMOVE_HISTORY;
            }
        }

        msp_status = MSP_DestroySession(session_handle, destroy_option);
        EPGE_DBG(("MSP_DestroySession destroy_option[%d],msp_status = %d",
            destroy_option, msp_status));
    }

    EPGE_DBG(("DestroyTranscodeSession msp_status = %d", msp_status));
    return msp_status;
}

#ifndef ENABLE_MEDIA_GATEWAY /* HNSM will take care the transfer session for MEDIA_GATEWAY */
static STATUS ProcessTransferStartRequest(_in_ PL_REQUEST_START_CONTENT_TRANSFER *payload)
{
    STATUS status = ERROR;
    BOOLEAN is_authorized = FALSE;
    MEDIA_SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    SESSION_CONFIG session_config = {0};
    REMOTE_ACTION_IDENTIFIER remote_action_identifier = {0};

    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_SYNC_AND_GO);

    EPGE_DBG(("ProcessTransferStartRequest: is_authorized = %d", is_authorized));
    if (is_authorized == TRUE)
    {
        if ( (payload->content_id != NULL) && (payload->context_id != CONTEXT_ID_INVALID) )
        {
            session_config.session_type = E_TRANSFER_MEDIA_SESSION;

            memcpy((UBYTE *)session_config.type.transfer.content_id,
                (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
            session_config.type.transfer.context_id = payload->context_id;
            session_config.type.transfer.offset = payload->offset;

            status = ENGAPISessionCreateSession(&session_config, &session_handle);
        }
    }
    else
    {
        EPGE_DBG(("ProcessTransferStartRequest: Setting the error code with the core"));
        remote_action_identifier.context_id = payload->context_id;
        APIRemoteActionUpdateError(FEATURE_ID_SYNC_AND_GO, &remote_action_identifier,
            REMOTE_ACTION_ERROR_FEATURE_DISABLED);
    }
    EPGE_DBG(("ProcessTransferStartRequest: returns status = %d", status));
    return status;
}
#endif /* ENABLE_MEDIA_GATEWAY */
#endif /*(FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT)*/

#endif /* FEATURE_IP_PDL/FEATURE_SYNC_AND_GO*/

