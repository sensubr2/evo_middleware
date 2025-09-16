/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM NPVR Agent
*  File Name           : ppm_npvr_agent_pps_query.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM NPVR Agent query interfaces
*                        on TMS update notifications.
*
******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"
#include "ucos.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"

/* API includes */
#include "apitype.h"
#include "apippm.h"
#include "apicagen.h"
#include "apiprov.h"
#include "apirtc.h"
#include "rtc.h"
#include "ppsc_api.h"
#include "dupm_api.h"
#include "content_util.h"
#include "json_parser_util_api.h"
#include "pvr_parse_catalog_item_util.h"
#include "json_parse_catalogitem.h"

/* Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_agents.h"
#include "ppm_task.h"
#include "ppm_mem.h"
#include "ppm_npvr_agent_pps_query.h"

#define PPM_NPVR_AGENT_TMS_UPDATE_MAX_QUERY_REQUEST_PARAMS  5U     /* Maximum number of request parameters for PPS query request */
#define PPM_NPVR_AGENT_TMS_UPDATE_MAX_PPS_QUERY_REQUESTS    3U     /* Maximum number of concurrent PPS request supported for PPM query */
#define PPM_NPVR_AGENT_TMS_UPDATE_MAX_RETRY_TIMER_TIMEOUT   10U    /* Maximum timeout for PPS query retry timer. */
#define PPM_NPVR_AGENT_TMS_UPDATE_MAX_QUERY_NUM_RETRIES     5U     /* Maximum number of retries for PPS query request. */
/*
* Group7 content properties :
* Id
* instanceId
* channel
* eventId
* seriesId
*/
#define PPM_NPVR_AGENT_TMS_UPDATE_PSET_GROUP7               "Group7"
#define PPM_NPVR_AGENT_TMS_UPDATE_PSET_SERVICE_GROUP1       "ServiceGroup1"

/* Session state of PPM TMS Update query request. */
typedef enum _ppm_npvr_agent_query_session_state_
{
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_INVALID,         /* Invalid state of PPM PPS query session. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_CREATED,         /* session state for session being created. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_WAIT_LIST,       /* state of session for wait list addition due to maximum pps requests in use. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_FAILED,          /* session state for request failure. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED,       /* session state for request being successful executed. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE_PROCESSED        /* session state for successful processing of PPS response. */
} PPM_NPVR_AGENT_QUERY_SESSION_STATE;

/* Structure of PPM NPVR Agent PPS Query session */
typedef struct _ppm_npvr_agent_pps_query_session_
{
    struct _ppm_npvr_agent_pps_query_session_  *next;             /* Reference to next session. */
    PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE        request_handle;    /* Request handle of PPS query session. */
    PPSC_API_REQUEST_HANDLE                    ppsc_req_hdl;      /* Request handle of PPSC request. */
    PPM_NPVR_AGENT_QUERY_SESSION_STATE         state;             /* State of PPS query session. */
    PPM_TMS_UPDATE_QUERY_USER_TAG              query_user_tag;    /* Client user tag of PPS query. */
    PPM_TMS_UPDATE_QUERY_LISTENER              query_listener;    /* Client listener of PPS query. */
    SYSTEMSTRING_Handle                        notification_hdl;  /* Notification handle to query catalog item. */
    ULONG                                      timer_id;          /* Timer id of Retry timer. */
    UBYTE                                      num_retries;       /* Number of retries of PPS query. */
} PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION;

/* static function declarations */
static PPSC_API_STATUS PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb(PPSC_API_RESPONSE *response);
static PPM_INT_STATUS StartTMSUpdatePPSQueryRequest(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *p_query_session);
static PPM_INT_STATUS RestartTMSUpdatePPSQueryRequest(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *p_query_session);
static PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *CreateTMSUpdateQuerySession(uint8_t    *notification_handle,
                                                                            uint16_t   notification_hdl_len);
static PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *GetTMSUpdateQuerySession(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  req_handle);
static void DestroyTMSUpdateQuerySession(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  req_handle);
static void PPM_nPVRAgent_TMSUpdateQueryRetryTimerCb(ULONG timer_id, TAG user_data);
static PPM_INT_STATUS SetTMSUpdateQueryRequestRetryTimer(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION   *query_session);

/* static global variables */
static uint32_t                           f_ppm_npvr_agent_num_pps_query_requests = 0;
static uint32_t                           f_ppm_npvr_agent_tu_query_unique_handle = 0;
static PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *f_ppm_npvr_agent_tu_query_session_list = NULL;

/* function definitions */
/******************************************************************************
*
*  Function Name : CreateTMSUpdateQuerySession
*
******************************************************************************/
/*!
*  \brief         This function will create PPS query session with notification
*                 handle and generate unique request handle.
*
*  \param[in]     notification_handle - Notification handle string reference.
*  \param[in]     notification_hdl_len - length of notification string.
*
*  \return        PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION * - successful
*                 NULL - failure
*
******************************************************************************/
static PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *CreateTMSUpdateQuerySession(uint8_t    *notification_handle,
                                                                            uint16_t   notification_hdl_len)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *p_query_session = NULL;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *temp_query_session = NULL;
    SYSTEMSTRING_Handle                      notification_hdl_sys_str = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                            sys_status = SYSTEMSTRING_STATUS_FAILED;

    PPM_DECLARE_FUNCTION(("CreateTMSUpdateQuerySession"));
    PPM_LOG_FN_ENTRY();

    sys_status = SYSTEMSTRING_Create(notification_handle,
                                     notification_hdl_len,
                                     SYSTEMSTRING_ENCODING_UTF8,
                                     SYSTEMLANG_ANY,
                                     true,
                                     &(notification_hdl_sys_str));

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        p_query_session = PPM_Malloc(sizeof(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION));

        if (NULL != p_query_session)
        {
            ++f_ppm_npvr_agent_tu_query_unique_handle;

            if (PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE_INVALID == f_ppm_npvr_agent_tu_query_unique_handle)
            {
                f_ppm_npvr_agent_tu_query_unique_handle += 2;
            }

            p_query_session->request_handle = f_ppm_npvr_agent_tu_query_unique_handle;
            p_query_session->next = NULL;
            p_query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_CREATED;
            p_query_session->ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
            p_query_session->notification_hdl = notification_hdl_sys_str;

            if (NULL != f_ppm_npvr_agent_tu_query_session_list)
            {
                temp_query_session = f_ppm_npvr_agent_tu_query_session_list;

                while (NULL != temp_query_session->next)
                {
                    temp_query_session = temp_query_session->next;
                }
                temp_query_session->next = p_query_session;
            }
            else
            {
                f_ppm_npvr_agent_tu_query_session_list = p_query_session;
            }
        }
        else
        {
            PPM_LOG_ERROR(("Failed to alloc memory"));
            SYSTEMSTRING_Destroy(notification_hdl_sys_str);
            notification_hdl_sys_str = SYSTEMSTRING_NULL_HANDLE;
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to create notification hdl sys str 0x%x", sys_status));
    }

    PPM_LOG_FN_EXIT(p_query_session);
    return(p_query_session);
}

/******************************************************************************
*
*  Function Name : GetTMSUpdateQuerySession
*
******************************************************************************/
/*!
*  \brief         This function will get PPS query session matching provided
*                 request handle.
*
*  \param[in]     req_handle - Request handle of PPS query session
*
*  \return        PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION * - successful
*                 NULL - failure
*
******************************************************************************/
static PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *GetTMSUpdateQuerySession(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  req_handle)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *p_query_session = NULL;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *temp_query_session = f_ppm_npvr_agent_tu_query_session_list;

    PPM_DECLARE_FUNCTION(("GetTMSUpdateQuerySession"));
    PPM_LOG_FN_ENTRY();

    while (NULL != temp_query_session)
    {
        if (req_handle == temp_query_session->request_handle)
        {
            p_query_session = temp_query_session;
            break;
        }
        temp_query_session = temp_query_session->next;
    }

    PPM_LOG_FN_EXIT(p_query_session);
    return(p_query_session);
}

/******************************************************************************
*
*  Function Name : DestroyTMSUpdateQuerySession
*
******************************************************************************/
/*!
*  \brief         This function will destroy query session matching provided
*                 request handle.
*
*  \param[in]     req_handle - Request handle of PPS query session
*
*  \return        None
*
******************************************************************************/
static void DestroyTMSUpdateQuerySession(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  req_handle)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *curr_query_session = NULL;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *temp_query_session = f_ppm_npvr_agent_tu_query_session_list;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION *prev_query_session = NULL;

    PPM_DECLARE_FUNCTION(("DestroyTMSUpdateQuerySession"));
    PPM_LOG_FN_ENTRY();

    while (NULL != temp_query_session)
    {
        if (req_handle == temp_query_session->request_handle)
        {
            curr_query_session = temp_query_session;
            break;
        }
        prev_query_session = temp_query_session;
        temp_query_session = temp_query_session->next;
    }

    if (NULL != curr_query_session)
    {
        /* If current session is not first node in list, link previous node with next node. */
        if (NULL != prev_query_session)
        {
            prev_query_session->next = curr_query_session->next;
        }
        else /* Current session is first node, update list with next node. */
        {
            f_ppm_npvr_agent_tu_query_session_list = f_ppm_npvr_agent_tu_query_session_list->next;
        }

        curr_query_session->next = NULL;
        if (PPSC_API_INVALID_REQUEST_HANDLE != curr_query_session->ppsc_req_hdl)
        {
            /* Find if request is in wait list state for PPSC request. */
            temp_query_session = f_ppm_npvr_agent_tu_query_session_list;
            while (NULL != temp_query_session)
            {
                if (PPM_NPVR_AGENT_QUERY_SESSION_STATE_WAIT_LIST == temp_query_session->state)
                {
                    break;
                }
                temp_query_session = temp_query_session->next;
            }

            /* Reuse the current session's PPSC request if the request is in wait list state. */
            if (NULL != temp_query_session)
            {
                temp_query_session->ppsc_req_hdl =  curr_query_session->ppsc_req_hdl;

                if (PPM_INT_STATUS_OK == RestartTMSUpdatePPSQueryRequest(temp_query_session))
                {
                    temp_query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED;
                }
                else
                {
                    temp_query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_FAILED;
                    SetTMSUpdateQueryRequestRetryTimer(temp_query_session);
                }
            }
            else /* If waitlist request is not present, destroy PPSC request */
            {
                (void)PPSC_API_DestroyRequest(curr_query_session->ppsc_req_hdl);
                f_ppm_npvr_agent_num_pps_query_requests--;
            }
        }

        if (curr_query_session->notification_hdl)
        {
            SYSTEMSTRING_Destroy(curr_query_session->notification_hdl);
            curr_query_session->notification_hdl = SYSTEMSTRING_NULL_HANDLE;
        }
        PPM_FREE(curr_query_session);
    }
    else
    {
        PPM_LOG_ERROR(("Failed to locate session for req handle 0x%x", req_handle));
    }

    PPM_LOG_FN_EXIT(0);
    return;
}

/******************************************************************************
*
*  Function Name : StartTMSUpdatePPSQueryRequest
*
******************************************************************************/
/*!
*  \brief         This function will initiate PPS Initial request by creating
*                 PPS request handle, setting initial parameters and performing
*                 the PPS request.
*
*  \param[in]     p_query_session -  Reference of PPS query session.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS StartTMSUpdatePPSQueryRequest(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *p_query_session)
{
    PPSC_API_REQUEST_PARAM              request_params[PPM_NPVR_AGENT_TMS_UPDATE_MAX_QUERY_REQUEST_PARAMS];
    PPSC_API_REQUEST_PARAMETERS         req_params;
    PPSC_API_QUERY_PLANNER_REQUEST      planner_req;
    PPSC_API_STATUS                     ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE             ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
    PPM_INT_STATUS                      ret_status = PPM_INT_STATUS_NOT_OK;
    uint32_t                            num_req_params = 0;
    bool                                destroy_request = true;
    SYSTEMSTRING_Handle                 pset_sys_str = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                       sys_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle                 serv_pset_sys_str = SYSTEMSTRING_NULL_HANDLE;

    PPM_DECLARE_FUNCTION(("StartTMSUpdatePPSQueryRequest"));
    PPM_LOG_FN_ENTRY();

    ppsc_status = PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS,
                                         &ppsc_req_hdl);

    if (PPSC_API_STATUS_OK == ppsc_status)
    {
        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE;
        request_params[num_req_params].param.notification_handle = p_query_session->notification_hdl;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA;
        request_params[num_req_params].param.include_metadata = true;
        num_req_params++;

        sys_status = SYSTEMSTRING_Create(PPM_NPVR_AGENT_TMS_UPDATE_PSET_GROUP7,
                                         (uint8_t)strlen(PPM_NPVR_AGENT_TMS_UPDATE_PSET_GROUP7),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true,
                                         &(pset_sys_str));

        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != pset_sys_str))
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP;
            request_params[num_req_params].param.pset_string = pset_sys_str;
            num_req_params++;
        }

         sys_status = SYSTEMSTRING_Create(PPM_NPVR_AGENT_TMS_UPDATE_PSET_SERVICE_GROUP1,
                                         (uint8_t)strlen(PPM_NPVR_AGENT_TMS_UPDATE_PSET_SERVICE_GROUP1),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true,
                                         &(serv_pset_sys_str));

        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != serv_pset_sys_str))
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP;
            request_params[num_req_params].param.pset_channel_string = serv_pset_sys_str;
            num_req_params++;
        }

        planner_req.query_mode = PPSC_API_QUERY_PLANNER_MODE_INITIAL;
        planner_req.query.initial.sort_param.sort_criterias = NULL;
        planner_req.query.initial.sort_param.num_sort_criterias = 0;
        planner_req.query.initial.query_params = (PPSC_API_REQUEST_PARAM *)&request_params;
        planner_req.query.initial.num_query_params = num_req_params;

        req_params.request_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
        req_params.request.query_planner_request = &planner_req;

        ppsc_status = PPSC_API_SetRequestParameters(ppsc_req_hdl,
                                                    &req_params);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            destroy_request = false;
            p_query_session->ppsc_req_hdl = ppsc_req_hdl;
            ppsc_status = PPSC_API_PerformRequest(ppsc_req_hdl,
                                                  p_query_session->request_handle,
                                                  PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb);

            if (PPSC_API_STATUS_OK == ppsc_status)
            {
                ret_status = PPM_INT_STATUS_OK;
            }
            else
            {
                PPM_LOG_ERROR(("Failed to perform PPSC request, status - 0x%x", ppsc_status));
            }
        }
        else
        {
            PPM_LOG_ERROR(("Failed to set PPSC request params, status - 0x%x", ppsc_status));
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to create PPSC request, status - 0x%x", ppsc_status));
    }

    if((destroy_request) &&
       (PPSC_API_INVALID_REQUEST_HANDLE != ppsc_req_hdl))
    {
        (void)PPSC_API_DestroyRequest(ppsc_req_hdl);
        ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
    }
    else
    {
        PPM_LOG_INFO(("PPSC request handle - 0x%x", ppsc_req_hdl));
    }

    if (SYSTEMSTRING_NULL_HANDLE != pset_sys_str)
    {
        SYSTEMSTRING_Destroy(pset_sys_str);
        pset_sys_str = SYSTEMSTRING_NULL_HANDLE;
    }

    if (SYSTEMSTRING_NULL_HANDLE != serv_pset_sys_str)
    {
        SYSTEMSTRING_Destroy(serv_pset_sys_str);
        serv_pset_sys_str = SYSTEMSTRING_NULL_HANDLE;
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*
*  Function Name : RestartTMSUpdatePPSQueryRequest
*
******************************************************************************/
/*!
*  \brief         This function will initiate restarting PPS request by setting
*                 paged query parameters and performing the PPS request.
*
*  \param[in]     p_query_session -  Reference of PPS query session.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS RestartTMSUpdatePPSQueryRequest(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *p_query_session)
{
    PPSC_API_REQUEST_PARAM              request_params[PPM_NPVR_AGENT_TMS_UPDATE_MAX_QUERY_REQUEST_PARAMS];
    PPSC_API_REQUEST_PARAMETERS         req_params;
    PPSC_API_QUERY_PLANNER_REQUEST      planner_req;
    PPSC_API_STATUS                     ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE             ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
    PPM_INT_STATUS                      ret_status = PPM_INT_STATUS_NOT_OK;
    uint32_t                            num_req_params = 0;

    PPM_DECLARE_FUNCTION(("RestartTMSUpdatePPSQueryRequest"));
    PPM_LOG_FN_ENTRY();

    request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE;
    request_params[num_req_params].param.notification_handle = p_query_session->notification_hdl;
    num_req_params++;

    planner_req.query_mode = PPSC_API_QUERY_PLANNER_MODE_PAGED;
    planner_req.query.paged.query_params = (PPSC_API_REQUEST_PARAM *)&request_params;
    planner_req.query.paged.num_query_params = num_req_params;

    req_params.request_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
    req_params.request.query_planner_request = &planner_req;

    ppsc_status = PPSC_API_SetRequestParameters(p_query_session->ppsc_req_hdl,
                                                &req_params);

    if (PPSC_API_STATUS_OK == ppsc_status)
    {
        ppsc_status = PPSC_API_PerformRequest(p_query_session->ppsc_req_hdl,
                                              p_query_session->request_handle,
                                              PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            ret_status = PPM_INT_STATUS_OK;
        }
        else
        {
            PPM_LOG_ERROR(("Failed to perform PPSC request, status - 0x%x", ppsc_status));
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to set PPSC request params, status - 0x%x", ppsc_status));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_StartTMSUpdateQueryRequest
*
******************************************************************************/
/*!
*  \brief         This function will start TMS update Query request by creating
*                  session and initiating PPS request with notification handle.
*
*  \param[in]     notification_handle - Notification handle string reference.
*  \param[in]     notification_hdl_len - length of notification string.
*  \param[in]     query_listener - Client Listener for request.
*  \param[in]     query_user_tag - Client user tag for request.
*  \param[out]    request_handle - Reference to PPM TMS update query request handle.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_StartTMSUpdateQueryRequest(uint8_t                              *notification_handle,
                                                        uint16_t                             notification_hdl_len,
                                                        PPM_TMS_UPDATE_QUERY_LISTENER        query_listener,
                                                        PPM_TMS_UPDATE_QUERY_USER_TAG        query_user_tag,
                                                        PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  *request_handle)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION    *query_session = NULL;
    PPM_INT_STATUS                             ret_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_StartTMSUpdateQueryRequest"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != notification_handle) &&
        (notification_hdl_len > 0))
    {
        *request_handle = PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE_INVALID;

        query_session = CreateTMSUpdateQuerySession(notification_handle, notification_hdl_len);

        if (NULL != query_session)
        {
            ret_status = PPM_INT_STATUS_OK;
            query_session->query_user_tag = query_user_tag;
            query_session->query_listener = query_listener;
            *request_handle = query_session->request_handle;

            /* To avoid consuming all available PPSC requests, maximum limit on number of those requests  */
            if (f_ppm_npvr_agent_num_pps_query_requests < PPM_NPVR_AGENT_TMS_UPDATE_MAX_PPS_QUERY_REQUESTS)
            {
                if (PPM_INT_STATUS_OK == StartTMSUpdatePPSQueryRequest(query_session))
                {
                    f_ppm_npvr_agent_num_pps_query_requests++;
                    query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED;
                }
                else
                {
                    query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_FAILED;
                    SetTMSUpdateQueryRequestRetryTimer(query_session);
                }
            }
            else
            {
                query_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_WAIT_LIST;
            }
            PPM_LOG_INFO(("query request handle %lu state %lu", query_session->request_handle,
                                                                query_session->state));
        }
        else
        {
            PPM_LOG_ERROR(("Failed to create TMS update Query session"));
        }
    }
    else
    {
        ret_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Invalid notification hdl info, hdl 0x%x len %lu", notification_handle, notification_hdl_len));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb
*
******************************************************************************/
/*!
*  \brief         This function will post PPSC response to PPM Task for processing.
*
*  \param[in]     response - Response of PPSC Request.
*
*  \return        PPSC_API_STATUS_OK
*
******************************************************************************/
static PPSC_API_STATUS PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb(PPSC_API_RESPONSE *response)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_RESPONSE resp_payload;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMSUpdateQueryPPSResponseCb"));
    PPM_LOG_FN_ENTRY();

    if (NULL != response)
    {
        memcpy(&resp_payload, response, sizeof(PPSC_API_RESPONSE));

        PPM_LOG_INFO(("Request hdl 0x%x resp status 0x%x", response->request_handle, response->status));

        /* Incase of failure, error information has to be copied */
        if (PPSC_API_STATUS_OK != response->status)
        {
            if (NULL != response->response_info.error_info)
            {
                resp_payload.response_info.error_info = PPM_Malloc(sizeof(PPSC_API_ERROR_INFO));
                if(NULL != resp_payload.response_info.error_info)
                {
                    memcpy(resp_payload.response_info.error_info, response->response_info.error_info, sizeof(PPSC_API_ERROR_INFO));
                }
                else
                {
                    PPM_LOG_ERROR(("Failed to allocate memory for error info"));
                }
            }
        }
        else
        {
            if (NULL != response->response_info.json_resp)
            {
                resp_payload.response_info.json_resp = PPM_Malloc(sizeof(PPSC_API_JSON_RESPONSE));
                if(NULL != resp_payload.response_info.json_resp)
                {
                    memcpy(resp_payload.response_info.json_resp, response->response_info.json_resp, sizeof(PPSC_API_JSON_RESPONSE));
                }
                else
                {
                    PPM_LOG_ERROR(("Failed to allocate memory for error info"));
                }
            }
        }

        int_status = PPM_PostEventToPPMTask(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_PPS_RESPONSE,
                                            (const void *)&resp_payload,
                                            sizeof(PPSC_API_RESPONSE));

        PPM_LOG_INFO(("PPM Post event = [%d], status = [%d]",
                      PPM_NPVR_AGENT_TMS_UPDATE_QUERY_PPS_RESPONSE, int_status));

        if (PPM_INT_STATUS_OK != int_status)
        {
            if (PPSC_API_STATUS_OK != resp_payload.status)
            {
                PPM_SAFE_FREE(resp_payload.response_info.error_info);
            }
            else
            {
                PPM_SAFE_FREE(resp_payload.response_info.json_resp);
            }
        }
    }
    else
    {
        PPM_LOG_ERROR(("Invalid response received"));
    }

    PPM_LOG_FN_EXIT(PPSC_API_STATUS_OK);
    return PPSC_API_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentProcessQueryPPSResponse
*
******************************************************************************/
/*!
*  \brief         This function will process PPS response and notify Query request
*                 client or set retry timer for any communication failures.
*
*  \param[in]     response - Response of PPSC Request.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgentProcessQueryPPSResponse(PPSC_API_RESPONSE   *pps_response)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION  *query_pps_session = NULL;
    SYSTEM_STATUS                            parse_status = SYSTEM_STATUS_NOT_OK;
    JSON_CATALOG_ITEM_DETAILS                catalog_item = {{0U}};
    uint32_t                                 ui_index = 0U;
    PPM_INT_STATUS                           ret_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP     query_response;
    bool                                     notify_client = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentProcessQueryPPSResponse"));
    PPM_LOG_FN_ENTRY();

    query_pps_session = GetTMSUpdateQuerySession((PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE)pps_response->user_data);

    if (NULL != query_pps_session)
    {
        query_response.status = PPM_INT_STATUS_NOT_OK;
        query_response.catalog_item = NULL;
        query_response.query_user_tag = query_pps_session->query_user_tag;
        query_response.json_body = NULL;

        PPM_LOG_INFO(("PPS response status 0x%x", pps_response->status));

        if ((PPSC_API_STATUS_OK == pps_response->status) &&
            (NULL != pps_response->response_info.json_resp))
        {
            if (NULL != pps_response->response_info.json_resp->json_body)
            {
                if (PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED == query_pps_session->state)
                {
                    parse_status = JSON_PARSER_UTIL_API_ReadObject(
                                                                pps_response->response_info.json_resp->json_body,
                                                                pps_response->response_info.json_resp->json_length,
                                                                &ui_index,
                                                                &(catalog_item),
                                                                JSON_PARSE_FillCatalogItem);

                    if (!SYSTEM_STATUS_IS_OK(parse_status))
                    {
                        PPM_LOG_ERROR(("JSON_BASE_ReadObject() failed with 0x%08X", parse_status));
                    }
                    else
                    {
                        query_response.status = PPM_INT_STATUS_OK;
                        query_response.json_body = pps_response->response_info.json_resp->json_body;
                        query_response.catalog_item = &(catalog_item);
                        ret_status = PPM_INT_STATUS_OK;
                    }
                    query_pps_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_PROCESSED;
                    notify_client = true;
                }
                else
                {
                    PPM_LOG_ERROR(("Invalid session state %d", query_pps_session->state));
                    (void)PPSC_API_DestroyJSONResponse(pps_response->response_info.json_resp->json_body);
                }
            }
            else
            {
                PPM_LOG_ERROR(("Invalid Json response body"));
            }
            PPM_FREE(pps_response->response_info.json_resp);
        }
        else if ((PPSC_API_STATUS_OK != pps_response->status) &&
                 (NULL != pps_response->response_info.error_info))
        {
            if (PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED == query_pps_session->state)
            {
                query_pps_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_FAILED;
                if ((PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR == pps_response->response_info.error_info->error_status) ||
                    (PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE == pps_response->response_info.error_info->error_status) ||
                    (PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR == pps_response->response_info.error_info->error_status) ||
                    (PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT == pps_response->response_info.error_info->error_status))
                {
                    SetTMSUpdateQueryRequestRetryTimer(query_pps_session);
                }
                else
                {
                    notify_client = true;
                }
                ret_status = PPM_INT_STATUS_OK;
            }
            else
            {
                PPM_LOG_ERROR(("Invalid session state %d", query_pps_session->state));
            }
            PPM_SAFE_FREE(pps_response->response_info.error_info);
        }
        else
        {
            PPM_LOG_ERROR(("Resp status 0x%x", pps_response->status));
        }

        if (notify_client)
        {
            PPM_LOG_INFO(("Notifying client for query request handle %lu", query_pps_session->request_handle));
            query_pps_session->query_listener(query_pps_session->request_handle,
                                              &query_response);
            DestroyTMSUpdateQuerySession(query_pps_session->request_handle);
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to get query session for hdl 0x%x",
                                    (PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE)pps_response->user_data));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentProcessQueryRetryTimerTimeout
*
******************************************************************************/
/*!
*  \brief         This function will process Query retry timeout and initiate
*                 PPSC request.
*
*  \param[in]     req_handle - Request handle of PPM PPS query.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgentProcessQueryRetryTimerTimeout(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE   req_handle)
{
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION    *query_pps_session = NULL;
    PPM_INT_STATUS                             ret_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentProcessQueryRetryTimerTimeout"));
    PPM_LOG_FN_ENTRY();

    query_pps_session = GetTMSUpdateQuerySession(req_handle);

    if (NULL != query_pps_session)
    {
        if (PPM_NPVR_AGENT_QUERY_SESSION_STATE_FAILED == query_pps_session->state)
        {
            query_pps_session->timer_id = API_TIMER_ID_INVALID;

            if (PPSC_API_INVALID_REQUEST_HANDLE != query_pps_session->ppsc_req_hdl)
            {
                ret_status = RestartTMSUpdatePPSQueryRequest(query_pps_session);
            }
            else
            {
                ret_status = StartTMSUpdatePPSQueryRequest(query_pps_session);
            }

            query_pps_session->num_retries++;

            if (PPM_INT_STATUS_OK == ret_status)
            {
                query_pps_session->state = PPM_NPVR_AGENT_QUERY_SESSION_STATE_REQUESTED;
            }
            else
            {
                SetTMSUpdateQueryRequestRetryTimer(query_pps_session);
            }
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to get query session for hdl 0x%x", req_handle));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*
*  Function Name : SetTMSUpdateQueryRequestRetryTimer
*
******************************************************************************/
/*!
*  \brief         This function will set PPS query request retry timer due to
*                 request failure
*
*  \param[in]     p_query_session -  Reference of PPS query session.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS SetTMSUpdateQueryRequestRetryTimer(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_SESSION   *query_session)
{
    PPM_INT_STATUS                         return_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP   query_response;

    PPM_DECLARE_FUNCTION(("SetTMSUpdateQueryRequestRetryTimer"));
    PPM_LOG_FN_ENTRY();

    if (query_session->num_retries < PPM_NPVR_AGENT_TMS_UPDATE_MAX_QUERY_NUM_RETRIES)
    {
        query_session->timer_id = API_TIMER_ID_INVALID;

        if (OK == SetTimerCallbackWithUserData(PPM_NPVR_AGENT_TMS_UPDATE_MAX_RETRY_TIMER_TIMEOUT,
                                               (TAG)query_session->request_handle,
                                               PPM_nPVRAgent_TMSUpdateQueryRetryTimerCb,
                                               &(query_session->timer_id)))
        {
            return_status = PPM_INT_STATUS_OK;
        }
        else
        {
            PPM_LOG_ERROR(("Failed to set timer for req handle 0x%x", query_session->request_handle));
        }
    }
    else
    {
        PPM_LOG_ERROR(("num of retries reached limit for req handle 0x%x", query_session->request_handle));
    }

    if (PPM_INT_STATUS_OK != return_status)
    {
        query_response.status = PPM_INT_STATUS_NOT_OK;
        query_response.catalog_item = NULL;
        query_response.query_user_tag = query_session->query_user_tag;
        query_response.json_body = NULL;

        query_session->query_listener(query_session->request_handle,
                                      &query_response);
        DestroyTMSUpdateQuerySession(query_session->request_handle);
    }

    PPM_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_TMSUpdateQueryRetryTimerCb
*
******************************************************************************/
/*!
*  \brief         This function will post retry timer timeout event to PPM task
*                 on timer callback
*
*  \param[in]     timer_id - ID of timer been set.
*  \param[in]     user_data - User data of client.
*
*  \return        None
*
******************************************************************************/
static void PPM_nPVRAgent_TMSUpdateQueryRetryTimerCb(ULONG timer_id, TAG user_data)
{
    PPM_INT_STATUS   int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMSUpdateQueryRetryTimerCb"));
    PPM_LOG_FN_ENTRY();

    int_status = PPM_PostEventToPPMTask(PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RETRY_TIMER_TIMEOUT,
                                        (const void *)&user_data,
                                        sizeof(TAG));

    PPM_LOG_FN_EXIT(0);
    return;
}

