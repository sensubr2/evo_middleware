/*****************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_la_msp_param_util.c
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent param mapping (MSP to PPM and vice versa)
 *                        implementation.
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

#include "mspif.h"
#include "apippm.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS API includes */
#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_event.h"
#include "lpsapi_util.h"
#include "lpsapi_book.h"

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_la_msp_param_util.h"
#include "ppm_log.h"

#ifdef FEATURE_VOD_DLD_SUPPORT
#include "dp_api.h"
#endif

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO || defined FEATURE_VOD_DLD_SUPPORT)

#ifdef FEATURE_VOD_DLD_SUPPORT
static PPM_INT_STATUS PPM_LA_MSP_GetIpEventType(uint32_t prog_id, PPM_API_IP_EVENT_TYPE *ip_event_type);
#endif

/******************************************************************************
*  Function Name : PPM_PARAM_GetSessionControlParams
******************************************************************************/
/*!
*  \brief        : Get Session control params from ppm internal param.
*
*  \param[in]    : int_params       - PPM internal param.
*  \param[out]   : session_control  - MSP session control param.
*
*  \return         PPM_INT_STATUS_OK - successful
*                  PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_MSP_UTIL_GetSessionControlParam(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_SESSION_CONTROL_DATA   *session_control)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common_params = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_UTIL_GetSessionControlParam"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params)
        || (NULL == (common_params = int_params->common_params))
        || (NULL == common_params->session_control))
    {
        PPM_LOG_ERROR(("Invalid params"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(session_control, common_params->session_control,
               sizeof(PPM_API_SESSION_CONTROL_DATA));
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_MSP_UTIL_GetSessionHandle
******************************************************************************/
/*!
*  \brief        : Get session handle for given content identifier.
*
*  \param[in]    : content_identifier  - input content identifier.
*  \param[out]   : session_handle      - MSP session handle, corresponding to
*                                        content identifier.
*
*  \return         PPM_INT_STATUS_OK - successful
*                  PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_MSP_UTIL_GetSessionHandle(
                                unsigned char                  *content_identifier,
                                MEDIA_SESSION_HANDLE           *session_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MEDIA_SESSION_QUERY_INFO media_session_query = {0};
    LOCATOR xtv_loc = { 0 };

#ifdef FEATURE_VOD_DLD_SUPPORT
    PPM_API_IP_EVENT_TYPE ip_event_type = PPM_API_IP_EVENT_TYPE_START;
#endif

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_UTIL_GetSessionHandle"));
    PPM_LOG_FN_ENTRY();

    if (NULL == content_identifier)
    {
        PPM_LOG_ERROR(("Invalid params"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    /* Get xtv locator for given content identifier */
    else if (PPM_INT_STATUS_OK !=
             LocalAgent_GetXTVLocatorFromContentIdentifier(content_identifier,
                                                           &xtv_loc))
    {
        PPM_LOG_ERROR(("Unable to fetch xtv locator for CI : [%s]\n",
                       content_identifier));
    }
    else
    {

        media_session_query.query_type = E_QUERY_BY_XPROGRAM_ID;
#ifdef FEATURE_VOD_DLD_SUPPORT
        if (PPM_INT_STATUS_OK == PPM_LA_MSP_GetIpEventType(xtv_loc.loc.xtv_prog_id, &ip_event_type))
        {
            if (ip_event_type == PPM_API_IP_EVENT_TYPE_ABR_VOD)
            {
                media_session_query.query_type = E_QUERY_BY_ABR_VOD_XPROGRAM_ID;
            }
        }
#endif
        media_session_query.type.prog_id = xtv_loc.loc.xtv_prog_id;

        MSP_FindSession(media_session_query, session_handle);

        PPM_LOG_INFO(("xprog_id = [%d], session_handle = [%d]\n",
                      (int)xtv_loc.loc.xtv_prog_id, (int)*session_handle));

        /* MSP_FindSession returns INVALID_HANDLE_VALUE, if MSP is unable to */
        /* find session handle for given xprog_id                            */
        if (INVALID_HANDLE_VALUE != *session_handle)
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_MSPSessionType
******************************************************************************/
/*!
*  \brief        : Map PPM Session type to MSP Session type
*
*  \param[in]    : ppm_session_type - PPM Session type (PPM_API_SESSION_TYPE)
*
*  \return       : msp_session_type - MSP Session type (MEDIA_SESSION_TYPE)
*
******************************************************************************/
MEDIA_SESSION_TYPE PPM_LA_MAP2_MSPSessionType(
                                PPM_API_SESSION_TYPE   ppm_session_type, PPM_INT_PARAMS *init_params)
{
    MEDIA_SESSION_TYPE msp_session_type = E_UNDEFINED_MEDIA_SESSION;
    PPM_API_IP_EVENT_TYPE ip_event_type = PPM_API_IP_EVENT_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_MSPSessionType"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_session_type)
    {
     case PPM_API_SESSION_TYPE_DOWNLOAD:
        if ((init_params != NULL) && (init_params->common_params != NULL) &&
            (init_params->common_params->ip_event_info != NULL))
        {
            ip_event_type = init_params->common_params->ip_event_info->ip_event_type;
        }

        if (ip_event_type == PPM_API_IP_EVENT_TYPE_ABR_VOD)
        {
            msp_session_type = E_ABR_VOD_DLD_MEDIA_SESSION;
        }
        else
        {
             msp_session_type = E_CDL_MEDIA_SESSION;
        }
        break;
     case PPM_API_SESSION_TYPE_TRANSCODE:
        msp_session_type = E_TRANSCODE_MEDIA_SESSION;
        break;
     case PPM_API_SESSION_TYPE_TRANSFER:
        msp_session_type = E_TRANSFER_MEDIA_SESSION;
     default :
        PPM_LOG_ERROR(("Unknown PPM session type"));
        break;
    }

    PPM_LOG_RETURN(("ppm_session_type = [%d], msp_session_type = [%d]",
                    ppm_session_type, msp_session_type));

    return (msp_session_type);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMSessionType
******************************************************************************/
/*!
*  \brief        : Map MSP Session type to PPM Session type
*
*  \param[in]    : msp_session_type - MSP Session type (MEDIA_SESSION_TYPE)
*
*  \return       : ppm_session_type - PPM Session type (PPM_API_SESSION_TYPE)
*
******************************************************************************/
PPM_API_SESSION_TYPE PPM_LA_MAP2_PPMSessionType(
                                MEDIA_SESSION_TYPE              msp_session_type)
{
    PPM_API_SESSION_TYPE ppm_session_type = PPM_API_SESSION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMSessionType"));
    PPM_LOG_FN_ENTRY();

    switch (msp_session_type)
    {
     case E_ABR_VOD_DLD_MEDIA_SESSION:
     case E_CDL_MEDIA_SESSION:
        ppm_session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
        break;
     case E_TRANSCODE_MEDIA_SESSION:
        ppm_session_type = PPM_API_SESSION_TYPE_TRANSCODE;
        break;
     case E_TRANSFER_MEDIA_SESSION:
        ppm_session_type = PPM_API_SESSION_TYPE_TRANSFER;
        break;
     default :
        PPM_LOG_ERROR(("Unknown MSP session type"));
        break;
    }

    PPM_LOG_RETURN(("msp_session_type = [%d], ppm_session_type = [%d]",
                    msp_session_type, ppm_session_type));

    return (ppm_session_type);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_MSPConfigInfo
******************************************************************************/
/*!
*  \brief        : Map PPM Session config info to MSP Session config info
*
*  \param[in]    : ppm_config_info - PPM Session config info
*                                    (PPM_API_SESSION_CONFIG_INFO)
*
*  \return       : msp_config_info - MSP Session config info (uint32_t)
*
******************************************************************************/
uint32_t PPM_LA_MAP2_MSPConfigInfo(
                                PPM_API_SESSION_CONFIG_INFO     ppm_config_info)
{
    uint32_t msp_config_info = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_MSPConfigInfo"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_config_info)
    {
     case PPM_API_RESERVE_DISK_ON_START_FLAG:
        msp_config_info = RESERVE_DISK_ON_START_FLAG;
        break;
     case PPM_API_IGNORE_PREV_XFER_ON_START_FLAG:
        msp_config_info = IGNORE_PREV_XFER_ON_START_FLAG;
        break;
     default:
        PPM_LOG_ERROR(("Unknown PPM config info"));
        break;
    }

    PPM_LOG_RETURN(("ppm_config_info = [%d], msp_config_info = [%d]",
                    ppm_config_info, msp_config_info));

    return (msp_config_info);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_MSPConfigInfo
******************************************************************************/
/*!
*  \brief        : Map PPM Session config info to MSP Session config info
*
*  \param[in]    : ppm_session_start_type - PPM Session start type
*                                           (PPM_API_SESSION_START_TYPE)
*
*  \return       : ppm_session_start_type - MSP Session start type
*                                           (MEDIA_SESSION_START_TYPE)
*
******************************************************************************/
PPM_API_SESSION_START_TYPE PPM_LA_MAP2_MSPSessionStartType(
                                PPM_API_SESSION_START_TYPE      ppm_session_start_type)
{
    MEDIA_SESSION_START_TYPE msp_session_start_type = E_SESSION_START_TYPE_IMMEDIATE;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_MSPSessionStartType"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_session_start_type)
    {
     case PPM_API_SESSION_START_TYPE_IMMEDIATE:
        msp_session_start_type = E_SESSION_START_TYPE_IMMEDIATE;
        break;
     case PPM_API_SESSION_START_TYPE_SCHEDULED:
        msp_session_start_type = E_SESSION_START_TYPE_SCHEDULED;
        break;
     case PPM_API_SESSION_START_TYPE_MANUAL:
        msp_session_start_type = E_SESSION_START_TYPE_MANUAL;
        break;
     default:
        PPM_LOG_ERROR(("Unknown PPM start type"));
        break;
    }

    PPM_LOG_RETURN(("ppm_session_start_type = [%d], msp_session_start_type = [%d]",
                    ppm_session_start_type, msp_session_start_type));

    return (msp_session_start_type);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_MSPQueueOptionType
******************************************************************************/
/*!
*  \brief        : Map PPM Session queue option to MSP Session queue option
*
*  \param[in]    : ppm_queue_option - PPM Session queue option
*                                     (PPM_API_SESSION_QUEUE_OPTION)
*
*  \return       : msp_queue_option - MSP Session queue option
*                                     (MEDIA_SESSION_QUEUE_OPTION)
*
******************************************************************************/
MEDIA_SESSION_QUEUE_OPTION PPM_LA_MAP2_MSPQueueOptionType(
                                PPM_API_SESSION_QUEUE_OPTION    ppm_queue_option)
{
    MEDIA_SESSION_QUEUE_OPTION msp_queue_option = E_SESSION_ADD_TO_BOTTOM;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_MSPQueueOptionType"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_queue_option)
    {
     case PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM:
        msp_queue_option = E_SESSION_ADD_TO_BOTTOM;
        break;
     case PPM_API_SESSION_QUEUE_OPTION_ADD_TO_TOP:
        msp_queue_option = E_SESSION_ADD_TO_TOP;
        break;
     default:
        PPM_LOG_ERROR(("Unknown PPM queue option"));
        break;
    }

    PPM_LOG_RETURN(("ppm_queue_option = [%d], msp_queue_option = [%d]",
                    ppm_queue_option, msp_queue_option));

    return (msp_queue_option);
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMSessionNotificationType
******************************************************************************/
/*!
*  \brief        : Map MSP Session notification reason to PPM Session
*                  notification reason
*
*  \param[in]    : msp_notification_reason - MSP Session notification reason
*                                            (MSP_NOTIFY_REASON)
*
*  \return       : ppm_notification_reason - PPM Session notification reason
*                                            (PPM_API_SESSION_NOTIFICATION_REASON)
*
******************************************************************************/
PPM_API_SESSION_NOTIFICATION_REASON PPM_LA_MAP2_PPMSessionNotificationType(
                                MSP_NOTIFY_REASON               msp_notification_reason)
{
    PPM_API_SESSION_NOTIFICATION_REASON ppm_notification_reason = PPM_API_SESSION_STATUS_NONE;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMSessionNotificationType"));
    PPM_LOG_FN_ENTRY();

    switch (msp_notification_reason)
    {
     case E_MSP_NOTIFY_SESSION_PENDING:
        ppm_notification_reason = PPM_API_SESSION_STATUS_PENDING;
        break;
     case E_MSP_NOTIFY_SESSION_STARTED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_STARTED;
        break;
     case E_MSP_NOTIFY_SESSION_STOPPED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_STOPPED;
        break;
     case E_MSP_NOTIFY_SESSION_PROGRESS:
        ppm_notification_reason = PPM_API_SESSION_STATUS_PROGRESS;
        break;
     case E_MSP_NOTIFY_SESSION_ERROR_OCCURED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_ERROR_OCCURED;
        break;
     case E_MSP_NOTIFY_SESSION_WAITING_FOR_RETRY:
        ppm_notification_reason = PPM_API_SESSION_STATUS_WAITING_FOR_RETRY;
        break;
     case E_MSP_NOTIFY_SESSION_RETRY_ATTEMPT:
        ppm_notification_reason = PPM_API_SESSION_STATUS_RETRY_ATTEMPT;
        break;

     case E_MSP_NOTIFY_SESSION_COMPLETED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_COMPLETED;
        break;

     case E_MSP_NOTIFY_SESSION_DESTROYED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_DESTROYED;
        break;

     case E_MSP_NOTIFY_SESSION_REDIRECT_ATTEMPT:
        ppm_notification_reason = PPM_API_SESSION_STATUS_REDIRECT_ATTEMPT;
        break;

     case E_MSP_NOTIFY_SESSION_READY_FOR_PLAYBACK:
        ppm_notification_reason = PPM_API_SESSION_READY_FOR_PLAYBACK;
        break;

     case E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_DISABLED:
     case E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED;
        break;

     case E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_ENABLED:
     case E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_ENABLED;
        break;

     case E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_DISABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_DISABLED;
        break;

     case E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_ENABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_ENABLED;
        break;

     case E_MSP_NOTIFY_MSP_TRANSFER_SESSIONS_DISABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_TRANSFER_SESSIONS_DISABLED;
        break;

     case E_MSP_NOTIFY_MSP_TRANSFER_SESSIONS_ENABLED:
        ppm_notification_reason = PPM_API_SESSION_STATUS_TRANSFER_SESSIONS_ENABLED;
        break;

     default:
        PPM_LOG_ERROR(("Unknown MSP notification reason"));
        break;
    }

    PPM_LOG_RETURN(("msp_notification_reason = [%d], ppm_notification_reason = [%d]",
                    msp_notification_reason, ppm_notification_reason));

    return (ppm_notification_reason);
}

MEDIA_SESSION_START_OPTION PPM_LA_MSP_UTIL_MAP2_MSPStartOption(
                                PPM_API_SESSION_START_OPTION    ppm_start_option)
{
    MEDIA_SESSION_START_OPTION msp_start_option = E_SESSION_START_NOW;

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_UTIL_MAP2_MSPStartOption"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_start_option)
    {
     case PPM_API_SESSION_START_OPTION_START_NOW:
        msp_start_option = E_SESSION_START_NOW;
        break;
     case PPM_API_SESSION_START_OPTION_START_IN_TURN:
        msp_start_option = E_SESSION_START_IN_TURN;
        break;
     default:
        PPM_LOG_ERROR(("Unknown PPM start option"));
        break;
    }

    PPM_LOG_RETURN(("ppm_start_option = [%d], msp_start_option = [%d]",
                    ppm_start_option, msp_start_option));

    return (msp_start_option);
}

MEDIA_SESSION_SUSPEND_REASON PPM_LA_MSP_UTIL_MAP2_MSPSuspendReason(
                                PPM_API_SESSION_SUSPEND_REASON  ppm_suspend_reason)
{
    MEDIA_SESSION_SUSPEND_REASON msp_suspend_reason = E_SUSPEND_REASON_UNKNOWN;

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_UTIL_MAP2_MSPSuspendReason"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_suspend_reason)
    {
     case PPM_API_SESSION_SUSPEND_REASON_UNKNOWN:
        msp_suspend_reason = E_SUSPEND_REASON_UNKNOWN;
        break;
     case PPM_API_SESSION_SUSPEND_REASON_STOPPED_BY_USER:
        msp_suspend_reason = E_SUSPEND_REASON_STOPPED_BY_USER;
        break;
     case PPM_API_SESSION_SUSPEND_REASON_NON_RETRYABLE_ERROR:
        msp_suspend_reason = E_SUSPEND_REASON_NON_RETRYABLE_ERROR;
        break;
     case PPM_API_SESSION_SUSPEND_REASON_STOPPED_RETRY_FAILED:
        msp_suspend_reason = E_SUSPEND_REASON_STOPPED_RETRY_FAILED;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_STOPPED_FOR_DELETION:
        msp_suspend_reason = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_DEFERRED:
        msp_suspend_reason = E_SUSPEND_REASON_DEFERRED;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_RECOVERABLE_ERROR:
        msp_suspend_reason = E_SUSPEND_REASON_RECOVERABLE_ERROR;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_CREDIT:
        msp_suspend_reason = E_SUSPEND_REASON_INSUFFICIENT_CREDIT;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_IPPV_SLOT_FULL:
        msp_suspend_reason = E_SUSPEND_REASON_IPPV_SLOT_FULL;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_DISK_SPACE:
        msp_suspend_reason = E_SUSPEND_REASON_INSUFFICIENT_DISK_SPACE;
        break;

     case PPM_API_SESSION_SUSPEND_REASON_ABORTED_BY_USER:
        msp_suspend_reason = E_SUSPEND_REASON_ABORTED_BY_USER;
        break;

     default:
        PPM_LOG_ERROR(("Unknown PPM Session suspend reason"));
        break;
    }

    PPM_LOG_RETURN(("ppm_suspend_reason = [%d], msp_suspend_reason = [%d]",
                    ppm_suspend_reason, msp_suspend_reason));

    return (msp_suspend_reason);
}

MEDIA_SESSION_DESTROY_OPTION PPM_LA_MSP_UTIL_MAP2_MSPDestroyOption(
                                PPM_API_SESSION_STOP_OPTION     ppm_stop_option)
{
    MEDIA_SESSION_DESTROY_OPTION msp_destroy_option = E_SESSION_DESTROY_NORMAL;

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_UTIL_MAP2_MSPDestroyOption"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_stop_option)
    {
     case PPM_API_SESSION_STOP_OPTION_NORMAL:
        msp_destroy_option = E_SESSION_DESTROY_NORMAL;
        break;
     case PPM_API_SESSION_STOP_OPTION_REMOVE_HISTORY:
        msp_destroy_option = E_SESSION_DESTROY_REMOVE_HISTORY;
        break;
     case PPM_API_SESSION_STOP_OPTION_SOFTWARE_UPDATE:
         msp_destroy_option = E_SESSION_DESTROY_ON_SOFTWARE_UPDATE;
         break;
     case PPM_API_SESSION_STOP_OPTION_THERMAL_SHUTDOWN:
         msp_destroy_option = E_SESSION_DESTROY_ON_THERMAL_SHUTDOWN;
         break;
     default:
        PPM_LOG_ERROR(("Unknown PPM pause option"));
        break;
    }

    PPM_LOG_RETURN(("ppm_stop_option = [%d], msp_destroy_option = [%d]",
                    ppm_stop_option, msp_destroy_option));

    return (msp_destroy_option);
}

#ifdef FEATURE_VOD_DLD_SUPPORT
static PPM_INT_STATUS PPM_LA_MSP_GetIpEventType(uint32_t prog_id, PPM_API_IP_EVENT_TYPE *ip_event_type)
{
    SYSTEM_STATUS system_status;
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT    content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP pvr_prop_id[1] = INITIALIZE_EMD_PLANNER_PROP;
    uint32_t  offset = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_MSP_GetIpEventType"));
    PPM_LOG_FN_ENTRY();

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
        prog_id, content_request.filter_content.num_of_properties);

    content_request.filter_content.content_property = &ppvr_property[0];

    /* Fetch IP event type Property. */
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_IP_EVENT_TYPE, content_request.content_req_prop.num_props);

    DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props, ip_event_type, offset);

    if ((system_status = DBP_GetContent(&content_request, &content_result)) != DP_API_STATUS_OK)
    {
        PPM_LOG_ERROR(("Failed to get booked content details for prog_id %d", prog_id));
    }
    else
    {
        PPM_LOG_INFO(("Fetched content details: ip_event_type : %d \n", *ip_event_type));
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    return (ppm_int_status);
}
#endif

#endif /* (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)  || defined (FEATURE_VOD_DLD_SUPPORT) */



