/*****************************************************************************
*  Copyright (c) 2013  : CISCO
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
*  File Name           : ppm_npvr_agent.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM NPVR Agent interfaces.
*
******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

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
#include "ppsc_api.h"
#include "dupm_api.h"
#include "content_util.h"

#include "locator.h"

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "rnc_cfg.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/* Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_agents.h"
#include "ppm_task.h"
#include "ppm_mem.h"
#include "ppm_npvr_agent.h"

#include "json_parser_util_api.h"
#include "pvr_parse_catalog_item_util.h"
#include "ppm_npvr_agent_pps_query.h"
#include "ppm_npvr_agent_util.h"
#include "dp_db_planner.h"
#include "ppm_dp.h"
#include "ppm_client.h"

#include "ppm_npvr_agent_db.h"
#include "ppm_npvr_agent_int.h"
#include "ppm_npvr_agent_booking.h"
#include "ppm_npvr_agent_update.h"
#include "ppm_npvr_agent_cancel.h"
#include "ppm_npvr_agent_fetch.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "ppm_npvr_agent_tms.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

#define PPM_DUPM_NUM_UPDATE_PROPERTIES          (1U)     /* Number of DUPM properties requireed by PPM NPVR Agent. */
#define PPM_DUPM_INVALID_NUM_PROVISION_INFO     (0U)     /* Invalid value for Number provision informations required by PPM NPVR Agent. */

static PPM_INT_STATUS PPM_nPVREventBaseHandler(uint32_t    event,
                                               const void *payload,
                                               uint32_t    payload_length);

static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetFreeSession(void);
static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetSessionByReqHdl(PPM_API_REQUEST_HANDLE request_hdl);
static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetSessionByPPSReqHdl(PPSC_API_REQUEST_HANDLE pps_req_hdl);

static void PPM_nPVRAgentDUPMListener(DUPM_API_PROPERTY_INFO *property_update);
static PPM_INT_STATUS PPM_nPVRAgent_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle);
static PPM_INT_STATUS PPM_nPVRAgent_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle);
static PPM_INT_STATUS PPM_UpdateHouseholdIdHandler(const void *payload, uint32_t payload_length);

static PPM_INT_STATUS PPM_nPVRAgentCreateContentIdentifier(
                                SYSTEMLOCATOR_Handle            npvr_cont_id,
                                uint32_t                        prog_id,
                                uint8_t                       **pp_content_identifier);

static PPM_INT_STATUS PPM_nPVRAgentUpdateRespExtraInfo(
                                void                           *addt_data,
                                uint32_t                        prog_id,
                                PPM_API_RESPONSE_EXTRA_INFO    *p_addt_info);

static PPM_INT_STATUS PPM_nPVRAgentUpdateGetExtraInfo(
                                PPSC_API_JSON_RESPONSE          *json_resp,
                                PPM_API_RESPONSE_EXTRA_INFO     *p_addt_info);

static SYSTEM_STATUS PPM_nPVRAgentJSONParseFillDiskDetails(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static PPM_INT_STATUS PPM_PostEvent_ProvInfo_Config(
                                DUPM_API_SERVER_PROV_INFO      *server_info);

static PPM_INT_STATUS PPM_Update_ProvInfo_ConfigHandler(
    const void *payload, uint32_t payload_length);

static PPM_INT_STATUS PPM_Update_TMS_ServerConfigHandler(
                                DUPM_API_SERVER_CONFIG *tms_config);

static PPM_INT_STATUS PPM_Update_ConnectionManager_ConfigHandler(
                                DUPM_API_SERVER_CONFIG *cm_config);

static PPM_INT_STATUS PPM_nPVRAgentTMSUpdateQueryPPSResponseHandler(
                                const void                      *payload,
                                uint32_t                        payload_length);
static PPM_INT_STATUS PPM_nPVRAgentTMSUpdateQueryRetryTimerHandler(
                                const void                      *payload,
                                uint32_t                        payload_length);

/* @brief : NS callback for new TMS message from NS */
static void PPM_nPVRAgent_TMS_MsgCb(
                                void                           *event_msg,
                                uint32_t                        msg_size,
                                uint32_t                        prv_data);
#endif

static PPM_INT_STATUS PPM_PostEvent_HouseholdId(
                                UBYTE                          *p_household_id);

static PPM_INT_STATUS PPM_nPVRAgentPPSResponseHandler(const void *payload, uint32_t payload_length);
static PPM_INT_STATUS PPM_nPVRAgentDestroyRespExtraInfo(PPM_API_RESPONSE_EXTRA_INFO *p_addt_info);

static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPMErrorRespStatus(PPSC_API_ERROR_STATUS ppsc_error_status);

static SYSTEMSTRING_Handle f_ppm_household_id = SYSTEMSTRING_NULL_HANDLE;

static PPM_NPVR_AGENT_REQUEST_SESSION f_ppm_npvr_agent_req_session[PPM_MAX_REQUEST_SESSIONS];

static bool f_ppm_npvr_agent_initialized = false;

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static NS_MSG_EVENT_LISTENER_H f_ppm_ns_msg_client = NS_MSG_EVENT_LISTENER_H_ILLEGAL;
#endif

/* Function Definitions */
/******************************************************************************
*
*  Function Name : PPM_nPVREventBaseHandler
*
******************************************************************************/
/*!
*  \brief         This function will execute NPVR Agent handler for respective
*                 event.
*
*  \param[in]     event - Event to be handled.
*  \param[in]     payload -Payload of the event.
*  \param[in]     payload_length - Payload Length of the event
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVREventBaseHandler(uint32_t    event,
                                              const void *payload,
                                              uint32_t    payload_length)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVREventBaseHandler"));
    PPM_LOG_FN_ENTRY();

    switch (event)
    {
        case PPM_NPVR_AGENT_UPDATE_HOUSEHOLD_ID:
        {
            ppm_status = PPM_UpdateHouseholdIdHandler(payload, payload_length);
        }
        break;

        case PPM_NPVR_AGENT_PPS_RESPONSE_PROCESS:
        {
            ppm_status = PPM_nPVRAgentPPSResponseHandler(payload, payload_length);
        }
        break;

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
        case PPM_NPVR_AGENT_UPDATE_PROVISION_INFO_CFG:
        {
            ppm_status = PPM_Update_ProvInfo_ConfigHandler(payload, payload_length);
        }
        break;

        case PPM_NPVR_AGENT_TMS_UPDATE_QUERY_PPS_RESPONSE:
        {
            ppm_status = PPM_nPVRAgentTMSUpdateQueryPPSResponseHandler(payload, payload_length);
        }
        break;

        case PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RETRY_TIMER_TIMEOUT:
        {
            ppm_status = PPM_nPVRAgentTMSUpdateQueryRetryTimerHandler(payload, payload_length);
        }
        break;

        case PPM_NPVR_AGENT_TMS_MSG_EVENT:
        {
            ppm_status = PPM_nPVRAgent_TMS_MsgHandler(payload, payload_length);
        }
        break;
#endif
        default:
        break;
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentTerminate
*
******************************************************************************/
/*!
*  \brief         This function will terminate NPVR agent by terminating PPS
                  Client and freeing up internal resources.
*
*  \param[in]     None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgentTerminate(void)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_OK;

    if (SYSTEMSTRING_NULL_HANDLE != f_ppm_household_id)
    {
        SYSTEMSTRING_Destroy(f_ppm_household_id);
        f_ppm_household_id = SYSTEMSTRING_NULL_HANDLE;
    }

    ppsc_status = PPSC_API_Terminate();

    if (PPSC_API_STATUS_OK != ppsc_status)
    {
        ppm_status = PPM_INT_STATUS_NOT_OK;
    }
    else
    {
        f_ppm_npvr_agent_initialized = false;
    }

    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentInitialise
*
******************************************************************************/
/*!
*  \brief         This function initializes PPM nPVR Agent inturn initializes
*                 PPS Client. Event handlers and Base interfaces will be
*                 registered with PPM Core module.
*
*  \param[in]     None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgentInitialise(void)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_OK;
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_OK;
    DUPM_API_PROPERTY dupm_listener_prop = DUPM_API_PROPERTY_PROVISIONING_INFO;
    uint32_t l_indx = 0;

    PPM_AGENT_BASE_INTERFACES npvr_agent_interfaces = {PPM_nPVRAgent_ExecuteRequest,
                                                       PPM_nPVRAgent_DestroyRequest,
                                                       NULL};

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentInitialise"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        memset(&f_ppm_npvr_agent_req_session[l_indx], 0x00, sizeof(PPM_NPVR_AGENT_REQUEST_SESSION));
        f_ppm_npvr_agent_req_session[l_indx].in_use = false;
    }

    dupm_status = DUPM_API_RegisterPropertyUpdateListener(PPM_DUPM_NUM_UPDATE_PROPERTIES,
                                                          &dupm_listener_prop,
                                                          PPM_nPVRAgentDUPMListener);

    if (DUPM_API_STATUS_OK != dupm_status)
    {
        PPM_LOG_ERROR(("Failed to register for DUPM prop 0x%x", dupm_status));
        ppm_status = PPM_INT_STATUS_NOT_OK;
    }
    else if (PPSC_API_STATUS_OK != (ppsc_status = PPSC_API_Init()))
    {
        PPM_LOG_ERROR(("Failed to initialise PPSC 0x%x", ppsc_status));
        ppm_status = PPM_INT_STATUS_NOT_OK;
    }
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
    else if(!SYSTEM_STATUS_IS_OK(APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PPS_SYNC_EVENTS,
                                                             PPM_nPVRAgent_TMS_MsgCb, 0,
                                                             &f_ppm_ns_msg_client)))
    {
        PPM_LOG_ERROR(("Failed to register with NS for TMS updates"));
        ppm_status = PPM_INT_STATUS_NOT_OK;
    }
#endif
    else
    {
        ppm_status = PPM_RegisterEventBaseHandlers(PPM_NPVR_AGENT_EVENT_BASE,
                                      PPM_nPVREventBaseHandler);

        if (PPM_INT_STATUS_OK == ppm_status)
        {
            ppm_status = PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_NPVR_MASK,
                                                          &npvr_agent_interfaces);
        }
        else
        {
            PPM_LOG_ERROR(("Failed to Register event base hdlrs 0x%x", ppm_status));
        }

        if (PPM_INT_STATUS_OK != ppm_status)
        {
            PPM_LOG_ERROR(("Failed to intialise NPVR Agent 0x%x", ppm_status));

            (void)PPM_nPVRAgentTerminate();
        }
        else
        {
            f_ppm_npvr_agent_initialized = true;
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentGetFreeSession
*
******************************************************************************/
/*!
*  \brief         This function provides free slot of npvr agent session.
*
*  \param[in]     None
*
*  \return        PPM_NPVR_AGENT_REQUEST_SESSION *
*
******************************************************************************/
static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetFreeSession(void)
{
    PPM_NPVR_AGENT_REQUEST_SESSION *npvr_agent_session = NULL;
    uint32_t l_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentGetFreeSession"));
    PPM_LOG_FN_ENTRY();

    PPM_UTIL_LockMutex();

    for (l_indx = 0; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if (!f_ppm_npvr_agent_req_session[l_indx].in_use)
        {
            npvr_agent_session = &f_ppm_npvr_agent_req_session[l_indx];
            npvr_agent_session->req_handle = PPM_API_INVALID_HANDLE;
            npvr_agent_session->p_ppsc_req_hdl = NULL;
            npvr_agent_session->in_use = true;
            break;
        }
    }

    PPM_UTIL_UnlockMutex();

    PPM_LOG_FN_EXIT(npvr_agent_session);
    return npvr_agent_session;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentGetSessionByReqHdl
*
******************************************************************************/
/*!
*  \brief         This function provides npvr agent session whose PPM request
*                 handle matches with that of input PPM request handle.
*
*  \param[in]     request_hdl - Handle of PPM request.
*
*  \return        PPM_NPVR_AGENT_REQUEST_SESSION *
*
******************************************************************************/
static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetSessionByReqHdl(PPM_API_REQUEST_HANDLE request_hdl)
{
    PPM_NPVR_AGENT_REQUEST_SESSION *npvr_agent_session = NULL;
    uint32_t l_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentGetSessionByReqHdl"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
    {
        if ((f_ppm_npvr_agent_req_session[l_indx].in_use) &&
            (request_hdl == f_ppm_npvr_agent_req_session[l_indx].req_handle))
        {
            npvr_agent_session = &f_ppm_npvr_agent_req_session[l_indx];
            break;
        }
    }

    PPM_LOG_FN_EXIT(npvr_agent_session);
    return npvr_agent_session;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentGetSessionByPPSReqHdl
*
******************************************************************************/
/*!
*  \brief         This function provides npvr agent session whose PPS request
*                 handle matches with that of input PPS request handle.
*
*  \param[in]     pps_req_hdl - Handle of PPS request.
*
*  \return        PPM_NPVR_AGENT_REQUEST_SESSION *
*
******************************************************************************/
static PPM_NPVR_AGENT_REQUEST_SESSION *PPM_nPVRAgentGetSessionByPPSReqHdl(PPSC_API_REQUEST_HANDLE pps_req_hdl)
{
    PPM_NPVR_AGENT_REQUEST_SESSION *npvr_agent_session = NULL;
    bool is_hdl_match_found = false;
    uint32_t l_indx = 0;
    uint32_t r_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentGetSessionByPPSReqHdl"));
    PPM_LOG_FN_ENTRY();

    if(PPSC_API_INVALID_REQUEST_HANDLE != pps_req_hdl)
    {
        for (l_indx = 0; l_indx < PPM_MAX_REQUEST_SESSIONS; l_indx++)
        {
            if ((f_ppm_npvr_agent_req_session[l_indx].in_use) &&
                (NULL != f_ppm_npvr_agent_req_session[l_indx].p_ppsc_req_hdl))
            {
                for (r_indx = 0; r_indx < f_ppm_npvr_agent_req_session[l_indx].req_count; r_indx++)
                {
                    if(pps_req_hdl == f_ppm_npvr_agent_req_session[l_indx].p_ppsc_req_hdl[r_indx])
                    {
                        is_hdl_match_found = true;
                        break;
                    }
                }

                if(is_hdl_match_found)
                {
                    npvr_agent_session = &f_ppm_npvr_agent_req_session[l_indx];
                    break;
                }
            }
        }
    }

    PPM_LOG_FN_EXIT(npvr_agent_session);
    return npvr_agent_session;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ExecuteRequest
*
******************************************************************************/
/*!
*  \brief         This function will execute NPVR agent request by extracting
*                 number of items and their input params for npvr target type,
*                 converting them to PPS params based on request type and
*                 finally performing the request.
*
*  \param[in]     request_handle - Handle of PPM request.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;
    PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_session = NULL;
    PPM_INT_PARAMS_ARR *int_params_arr = NULL;
    uint32_t request_count = 0;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (PPM_INT_STATUS_OK !=
            PPM_GetRequestSession(request_handle, &request_session))
        {
            int_status = PPM_INT_STATUS_INVALID_HANDLE;
            PPM_LOG_ERROR(("Invalid Request Handle"));
            break;
        }

        p_npvr_agent_session = PPM_nPVRAgentGetFreeSession();

        if (NULL == p_npvr_agent_session)
        {
            int_status = PPM_INT_STATUS_RESOURCE_CREATION_FAILED;
            PPM_LOG_ERROR(("Session creation failed"));
            break;
        }

        p_npvr_agent_session->req_handle = request_handle;

        request_count =
            PPM_UTIL_GetRequest_CountByTarget(request_session->int_param_list,
                                              PPM_API_TARGET_TYPE_NPVR);

        PPM_LOG_INFO(("request_count = [%d]", request_count));

        if (request_count == 0U)
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Invalid Request Count"));
            break;
        }

        /* Param array is dynamically allocated */
        int_params_arr =
            PPM_Malloc(sizeof(PPM_INT_PARAMS_ARR) * request_count);

        if (NULL == int_params_arr)
        {
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
            PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
            break;
        }

        /* Get request param set for NPVR */
        if (PPM_INT_STATUS_OK !=
            PPM_UTIL_GetRequest_ParamsByTarget(request_session->int_param_list,
                                               PPM_API_TARGET_TYPE_NPVR,
                                               int_params_arr, request_count))
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Unable to retrieve SUBLIST array for target type NPVR"));
            break;
        }

        p_npvr_agent_session->req_count = request_count;

        switch (request_session->operation_type)
        {
            case PPM_API_REQUEST_OPERATION_TYPE_ADD:
                int_status =
                    PPM_nPVRAgent_AddBooking(p_npvr_agent_session, request_count,
                                              int_params_arr);
            break;

            case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
                int_status =
                    PPM_nPVRAgent_UpdateBooking(p_npvr_agent_session, request_count,
                                                int_params_arr);
            break;

            case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
                int_status =
                    PPM_nPVRAgent_CancelBooking(p_npvr_agent_session, request_count,
                                                int_params_arr);
            break;

            case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
                int_status =
                    PPM_nPVRAgent_Fetch(p_npvr_agent_session, request_count,
                                       int_params_arr);
            break;

            default:
            break;
        }

        if (PPM_INT_STATUS_OK == int_status)
        {
            int_status = PPM_INT_STATUS_DEFER_EXEC_RESPONSE;
        }
    } while(loop_out_condition);

    if (PPM_INT_STATUS_DEFER_EXEC_RESPONSE != int_status)
    {
        PPM_Agent_RequestExecResponse(request_handle, PPM_AGENT_NPVR_MASK, int_status, NULL);
    }

    PPM_SAFE_FREE(int_params_arr);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_DestroyRequest
*
******************************************************************************/
/*!
*  \brief         This function will destroy NPVR agent request by closing
                  session with PPS and freeing up npvr agent session slot.
*
*  \param[in]     request_handle - Handle of PPM request.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_NPVR_AGENT_REQUEST_SESSION *npvr_agent_session = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_INVALID_HANDLE;
    uint32_t r_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    PPM_UTIL_LockMutex();

    npvr_agent_session = PPM_nPVRAgentGetSessionByReqHdl(request_handle);

    if (NULL != npvr_agent_session)
    {
        if (NULL != npvr_agent_session->p_ppsc_req_hdl)
        {
            for (r_indx = 0; r_indx < npvr_agent_session->req_count; r_indx++)
            {
                if(PPSC_API_INVALID_REQUEST_HANDLE != npvr_agent_session->p_ppsc_req_hdl[r_indx])
                {
                    PPSC_API_DestroyRequest(npvr_agent_session->p_ppsc_req_hdl[r_indx]);
                    npvr_agent_session->p_ppsc_req_hdl[r_indx] = PPSC_API_INVALID_REQUEST_HANDLE;
                }
            }
            PPM_FREE(npvr_agent_session->p_ppsc_req_hdl);
        }
        npvr_agent_session->req_handle = PPM_API_INVALID_HANDLE;
        npvr_agent_session->in_use = false;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_UTIL_UnlockMutex();

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentPPSRequestCb
*
******************************************************************************/
/*!
*  \brief         This callback function from PPS Client will post event to PPM
*                 for processing response of PPS request.
*
*  \param[in]     response - Reference to response of PPS request.
*
*  \return        PPSC_API_STATUS_OK
*
******************************************************************************/
PPSC_API_STATUS PPM_nPVRAgentPPSRequestCb(PPSC_API_RESPONSE *response)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_RESPONSE resp_payload;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentPPSRequestCb"));
    PPM_LOG_FN_ENTRY();

    if (NULL != response)
    {
        memcpy(&resp_payload, response, sizeof(PPSC_API_RESPONSE));

        resp_payload.response_info.locator = NULL;
        PPM_LOG_INFO(("resp status 0x%x  error_info 0x%x", response->status, response->response_info.error_info));

        /* Incase of failure, error information has to be copied */
        if ((PPSC_API_STATUS_OK != response->status) &&
            (NULL != response->response_info.error_info))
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
        else if ((PPSC_API_STATUS_OK == response->status) &&
                 (PPSC_API_REQUEST_TYPE_ADD_BOOKING == response->request_type))
        {
            /* If booking request is successful, PPSC content identifier has to be copied */
            if ((NULL != response->response_info.locator) &&
                (PPSC_API_CONTENT_IDENTIFIER_TYPE_START < response->response_info.locator->identifier_type) &&
                (PPSC_API_CONTENT_IDENTIFIER_TYPE_END > response->response_info.locator->identifier_type))
            {
                resp_payload.response_info.locator = PPM_Malloc(sizeof(PPSC_API_CONTENT_IDENTIFIER));

                if (NULL != resp_payload.response_info.locator)
                {
                    memcpy(resp_payload.response_info.locator, response->response_info.locator, sizeof(PPSC_API_CONTENT_IDENTIFIER));
                    resp_payload.response_info.locator->identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
                    if ((SYSTEMLOCATOR_NULL_HANDLE != response->response_info.locator->identifier.locator) &&
                        (SYSTEMLOCATOR_ILLEGAL_HANDLE != response->response_info.locator->identifier.locator))
                    {
                        SYSTEMLOCATOR_Clone(response->response_info.locator->identifier.locator, &(resp_payload.response_info.locator->identifier.locator));
                    }
                }
                else
                {
                    PPM_LOG_ERROR(("Failed to allocate memory for error info"));
                }
            }
            else
            {
                PPM_LOG_ERROR(("Locator is invalid - 0x%x", response->response_info.locator));
            }
        }
        else if ((PPSC_API_STATUS_OK == response->status) &&
                 (PPSC_API_REQUEST_TYPE_GET_PVRS == response->request_type))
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

        int_status = PPM_PostEventToPPMTask(PPM_NPVR_AGENT_PPS_RESPONSE_PROCESS,
                                            (const void *)&resp_payload,
                                            sizeof(PPSC_API_RESPONSE));
    }
    else
    {
        PPM_LOG_ERROR(("Invalid response received"));
    }

    return(PPSC_API_STATUS_OK);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentDUPMListener
*
******************************************************************************/
/*!
*  \brief         This Listener function called from DUPM will post event to PPM
*                 for processing registered DUPM property update.
*
*  \param[in]     property_update - Reference to DUPM property information.
*
*  \return        None
*
******************************************************************************/
static void PPM_nPVRAgentDUPMListener(DUPM_API_PROPERTY_INFO *property_update)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    DUPM_API_PROVISION_INFO_LIST *p_prov_info_list = NULL;
    uint8_t prov_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentDUPMListener"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (!f_ppm_npvr_agent_initialized)
        {
            PPM_LOG_ERROR(("NPVR Agent is terminated or uninitialized"));
            break;
        }

        if (NULL == property_update)
        {
            PPM_LOG_ERROR(("Property info is NULL"));
            break;
        }

        if (DUPM_API_PROPERTY_PROVISIONING_INFO != property_update->type)
        {
            PPM_LOG_ERROR(("property type is invalid 0x%x", property_update->type));
            break;
        }

        if (DUPM_API_PROPERTY_STATUS_OK != property_update->prop_status)
        {
            PPM_LOG_ERROR(("wrong property status 0x%x", property_update->prop_status));
            break;
        }

        p_prov_info_list = property_update->property_data.provisioning_info_list;

        if (NULL == p_prov_info_list)
        {
            PPM_LOG_ERROR(("prov info list is NULL"));
            break;
        }

        if (PPM_DUPM_INVALID_NUM_PROVISION_INFO == p_prov_info_list->num_of_prov_info)
        {
            PPM_LOG_ERROR(("Num prov info is invalid"));
            break;
        }

        if (NULL == p_prov_info_list->prov_info)
        {
            PPM_LOG_ERROR(("prov info is NULL"));
            break;
        }

        for (prov_indx = 0; prov_indx < p_prov_info_list->num_of_prov_info; prov_indx++)
        {
            if (DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID
                == p_prov_info_list->prov_info[prov_indx].provision_info_type)
            {
                int_status =
                    PPM_PostEvent_HouseholdId(p_prov_info_list->prov_info[prov_indx].info.household_id);

                if (PPM_INT_STATUS_OK != int_status)
                {
                    PPM_LOG_ERROR(("Failed to post PPM_NPVR_AGENT_UPDATE_HOUSEHOLD_ID event [%d]",
                                   int_status));
                    break;
                }
            }
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
            if (DUPM_API_PROVISION_INFO_TYPE_SERVER
                == p_prov_info_list->prov_info[prov_indx].provision_info_type)
            {
                int_status =
                    PPM_PostEvent_ProvInfo_Config(&p_prov_info_list->prov_info[prov_indx].info.server_info);

                if (PPM_INT_STATUS_OK != int_status)
                {
                    PPM_LOG_ERROR(("Failed to Post TMS server config int_status = [%d]",
                                   int_status));
                    break;
                }
            }
#endif
        }
    } while(false);

    PPM_LOG_FN_EXIT(int_status);
}

static PPM_INT_STATUS PPM_PostEvent_HouseholdId(
                                UBYTE                          *p_household_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PostEvent_HouseholdId"));
    PPM_LOG_FN_ENTRY();

    if (NULL != p_household_id)
    {
        PPM_LOG_INFO(("posting to ppm task hhid: %s", p_household_id));

        int_status =
            PPM_PostEventToPPMTask(PPM_NPVR_AGENT_UPDATE_HOUSEHOLD_ID,
                                   p_household_id,
                                   DUPM_MAX_HOUSEHOLD_ID_LEN);
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static PPM_INT_STATUS PPM_PostEvent_ProvInfo_Config(
                                DUPM_API_SERVER_PROV_INFO      *p_server_prov_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t l_indx = 0;
    uint32_t l_cpy_indx = 0;
    DUPM_API_SERVER_PROV_INFO loc_prov_info = {0};
    DUPM_API_SERVER_INFO *p_server_info = NULL;
    bool is_post_req = FALSE;

    PPM_DECLARE_FUNCTION(("PPM_PostEvent_ProvInfo_Config"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == p_server_prov_info)
        {
            /* do nothing, cannot proceed */
            PPM_LOG_INFO(("Invalid args p_server_prov_info [NULL]"));
            break;
        }

        /* Finding the server configs which are only interested by PPM */
        for (l_indx = 0; l_indx < p_server_prov_info->no_of_prov_servers; l_indx++)
        {
            p_server_info = &(p_server_prov_info->server_info[l_indx]);

            PPM_LOG_INFO(("Server type = [%d], uri = [%s], retries = [%d]",
                           p_server_info->server_type,
                           p_server_info->info.server_config.server_uri,
                           p_server_info->info.server_config.timeout,
                           p_server_info->info.server_config.retries));

            if ((DUPM_API_SERVER_TYPE_TMS == p_server_info->server_type) ||
                (DUPM_API_SERVER_TYPE_CONNECTION_MANAGER == p_server_info->server_type))
            {
                loc_prov_info.no_of_prov_servers++;
            }
        }

        if (0 < loc_prov_info.no_of_prov_servers)
        {
            loc_prov_info.server_info = (DUPM_API_SERVER_INFO *)
                PPM_Malloc(loc_prov_info.no_of_prov_servers * sizeof(DUPM_API_SERVER_INFO));

            l_cpy_indx = 0;
        }

        if (NULL == loc_prov_info.server_info)
        {
            PPM_LOG_INFO(("Malloc not done or failed"));
                break;
            }

        /* Copying the provisioning info interested in PPM */
        for (l_indx = 0; l_indx < p_server_prov_info->no_of_prov_servers; l_indx++)
        {
            p_server_info = &(p_server_prov_info->server_info[l_indx]);

            if ((DUPM_API_SERVER_TYPE_TMS == p_server_info->server_type) ||
                (DUPM_API_SERVER_TYPE_CONNECTION_MANAGER == p_server_info->server_type))
            {
                if (l_cpy_indx < loc_prov_info.no_of_prov_servers)
                {
                    memcpy(&(loc_prov_info.server_info[l_cpy_indx]), p_server_info, sizeof(DUPM_API_SERVER_INFO));
                    is_post_req = TRUE;
                    l_cpy_indx++;
                }
        }
        }

        if (TRUE ==  is_post_req)
        {
            int_status =
                PPM_PostEventToPPMTask(PPM_NPVR_AGENT_UPDATE_PROVISION_INFO_CFG,
                                       &loc_prov_info,
                                       sizeof(DUPM_API_SERVER_PROV_INFO));

            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_FREE(loc_prov_info.server_info);
            }
        }
    } while(false);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
#endif

/******************************************************************************
*
*  Function Name : PPM_UpdateHouseholdIdHandler
*
******************************************************************************/
/*!
*  \brief         This handler function will update household id(which is received
*                 from DUPM to PPS Client.
*
*  \param[in]     payload - Payload for the handler.
*  \param[in]     payload_length - Payload Length for the handler.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_UpdateHouseholdIdHandler(const void *payload, uint32_t payload_length)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    uint8_t *p_household_id_str = (uint8_t *)payload;
    SYSTEMLANG_ISO639 sys_iso_639_hdl = SYSTEMLANG_NONE;
    SYSTEMSTRING_Handle sys_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult compare_result = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    PPSC_API_CONFIG_INFO config_info;
    PPSC_API_CONFIG_INFO_PARAMS config_param;
    uint8_t iso_639_eng_str[] = {'e','n','g'};
    bool is_update_req = true;

    PPM_DECLARE_FUNCTION(("PPM_UpdateHouseholdIdHandler"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("received in ppm task. Address:0x%X, hhid: %s",p_household_id_str,p_household_id_str));
    if ((NULL != p_household_id_str) &&
        (f_ppm_npvr_agent_initialized) &&
        (SYSTEMLANG_STATUS_OK == SYSTEMLANG_MapIso639(iso_639_eng_str, &sys_iso_639_hdl)))
    {
        (void)SYSTEMSTRING_Create(p_household_id_str,
                                  strlen((char *)p_household_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  sys_iso_639_hdl,
                                  true,
                                  &sys_str_hdl);

        if (SYSTEMSTRING_NULL_HANDLE != sys_str_hdl)
        {
            ppm_status = PPM_INT_STATUS_OK;

            /* For first time, household id will not be present and need to be updated. */
            if (SYSTEMSTRING_NULL_HANDLE != f_ppm_household_id)
            {
                (void)SYSTEMSTRING_Compare(f_ppm_household_id, sys_str_hdl, sys_iso_639_hdl, &compare_result);

                PPM_LOG_INFO(("comparison result 0x%x", compare_result));

                if (SYSTEMSTRING_COMPARE_RESULT_EQUAL == compare_result)
                {
                    is_update_req =  false;
                }
                else
                {
                    SYSTEMSTRING_Destroy(f_ppm_household_id);
                }
            }

            if (is_update_req)
            {
                f_ppm_household_id = sys_str_hdl;

                config_param.param_type = PPSC_API_CONFIG_INFO_PARAM_TYPE_S_HH_ID;
                config_param.param.household_id = f_ppm_household_id;

                config_info.no_of_params = 1U;
                config_info.config_info_params = &config_param;

                if (PPSC_API_STATUS_OK != PPSC_API_SetConfigInfo(&config_info))
                {
                    f_ppm_household_id = SYSTEMSTRING_NULL_HANDLE;
                    ppm_status = PPM_INT_STATUS_NOT_OK;
                    PPM_LOG_ERROR(("Failed to set household id to PPSC"));
                }
            }

            if ((false == is_update_req) || (PPM_INT_STATUS_OK != ppm_status))
            {
                SYSTEMSTRING_Destroy(sys_str_hdl);
                sys_str_hdl = SYSTEMSTRING_NULL_HANDLE;
            }
        }
        else
        {
            PPM_LOG_ERROR(("Failed to create household id system string"));
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static PPM_INT_STATUS PPM_Update_TMS_ServerConfigHandler(
                                DUPM_API_SERVER_CONFIG *tms_config)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    CA_STB_IDENTITY_INFO identity = {{{0},}, 0, 0, {0}};

    PPM_DECLARE_FUNCTION(("PPM_Update_TMS_ServerConfigHandler"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (!f_ppm_npvr_agent_initialized)
        {
            PPM_LOG_FATAL(("nPVR agent not initialized, but received event ?"));
            break;
        }

        if (NULL == tms_config)
        {
            PPM_LOG_FATAL(("Invalid payload"));
            break;
        }

        if (OK != APICAGetSTBIdentity(&identity))
        {
            PPM_LOG_ERROR(("Unable to fetch chip ID from CASM"));
            break;
        }

        sys_status = RNC_CFG_SetCpeId(identity.chip_id);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPM_LOG_ERROR(("Failed to set Chip ID with RNC 0x%x", sys_status));
            break;
        }

        PPM_LOG_INFO(("Updating RNC OD server_uri = [%s], timeout = [%d]",
                      tms_config->server_uri, tms_config->timeout));

        sys_status =
            RNC_CFG_SetODSCommunicationTimeOut(tms_config->timeout);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPM_LOG_ERROR(("Failed to set TMS Server timeout with RNC 0x%x",
                           sys_status));
            break;
        }

        sys_status =
            RNC_CFG_SetOnDemandServerURLChar((const char *)tms_config->server_uri);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPM_LOG_ERROR(("Failed to set TMS server URL with RNC 0x%x",
                           sys_status));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
    } while(false);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

static PPM_INT_STATUS PPM_Update_ConnectionManager_ConfigHandler(
    DUPM_API_SERVER_CONFIG *cm_config)
{
    RNC_CFG_XMPP_CONFIGURATION l_xmpp_configuration = {0U};

    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_Update_ConnectionManager_ConfigHandler"));
    PPM_LOG_FN_ENTRY();

    l_xmpp_configuration.connectionManagerTimeout = cm_config->timeout;
    l_xmpp_configuration.connectionManagerRetries = cm_config->retries;
    l_xmpp_configuration.connectionManagerAddress = (char *)cm_config->server_uri;
    /* 'Broadcaster' will be set once JID got from TMS */
    l_xmpp_configuration.broadcaster = " ";

    sys_status = RNC_CFG_SetXMPPConfiguration(&l_xmpp_configuration);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PPM_LOG_ERROR(("Failed to set connection manager URL with RNC 0x%x",
                       sys_status));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

static PPM_INT_STATUS PPM_Update_ProvInfo_ConfigHandler(
    const void *payload, uint32_t payload_length)
{
    DUPM_API_SERVER_PROV_INFO *p_server_prov_info = (DUPM_API_SERVER_PROV_INFO *)payload;
    DUPM_API_SERVER_INFO *p_server_info = NULL;
    uint32_t l_indx = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_Update_ProvInfo_ConfigHandler"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0; l_indx < p_server_prov_info->no_of_prov_servers; l_indx++)
    {
        p_server_info = &(p_server_prov_info->server_info[l_indx]);

        PPM_LOG_INFO(("Server type = [%d], uri = [%s], retries = [%d]",
                       p_server_info->server_type,
                       p_server_info->info.server_config.server_uri,
                       p_server_info->info.server_config.timeout,
                       p_server_info->info.server_config.retries));

        if (DUPM_API_SERVER_TYPE_TMS == p_server_info->server_type)
        {
            int_status = PPM_Update_TMS_ServerConfigHandler(&p_server_info->info.server_config);
        }
        else if (DUPM_API_SERVER_TYPE_CONNECTION_MANAGER == p_server_info->server_type)
        {
            int_status = PPM_Update_ConnectionManager_ConfigHandler(&p_server_info->info.server_config);
        }
    }

    if (NULL != p_server_prov_info->server_info)
    {
        PPM_FREE(p_server_prov_info->server_info);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}
/******************************************************************************
*
*  Function Name : PPM_nPVRAgentTMSUpdateQueryPPSResponseHandler
*
******************************************************************************/
/*!
*  \brief         This handler function will process response received for Query
*                 PPS request triggered on TMS update notification.
*
*  \param[in]     payload - Payload for the handler.
*  \param[in]     payload_length - Payload Length for the handler.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentTMSUpdateQueryPPSResponseHandler(const void *payload, uint32_t payload_length)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_RESPONSE *resp_payload = (PPSC_API_RESPONSE *)payload;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentTMSUpdateQueryPPSResponseHandler"));
    PPM_LOG_FN_ENTRY();

    if (NULL != resp_payload)
    {
        ppm_status = PPM_nPVRAgentProcessQueryPPSResponse(resp_payload);
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentTMSUpdateQueryRetryTimerHandler
*
******************************************************************************/
/*!
*  \brief         This handler function will process PPS query retru timer
*                 timeout event.
*
*  \param[in]     payload - Payload for the handler.
*  \param[in]     payload_length - Payload Length for the handler.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentTMSUpdateQueryRetryTimerHandler(const void *payload, uint32_t payload_length)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE *p_req_handle = (PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE *)payload;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentTMSUpdateQueryRetryTimerHandler"));
    PPM_LOG_FN_ENTRY();

    if (NULL != p_req_handle)
    {
        ppm_status = PPM_nPVRAgentProcessQueryRetryTimerTimeout(*p_req_handle);
    }
    else
    {
        PPM_LOG_ERROR(("Invalid payload"));
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

#endif

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentCreateContentIdentifier
*
******************************************************************************/
/*!
*  \brief         This function will create content identifier from npvr Item URI
*                 provided by PPSC.
*
*  \param[in]     npvr_cont_id - NPVR Item URI sys loc handle.
*  \param[in]     pp_content_identifier - Reference to content identifier string pointer.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentCreateContentIdentifier(
                                SYSTEMLOCATOR_Handle            npvr_cont_id,
                                uint32_t                        prog_id,
                                uint8_t                       **pp_content_identifier)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    uint8_t sys_content_id[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = { 0 };
    CU_PPS_CONTENT_REF pps_content = { 0 };
    uint8_t *p_content_id = NULL;
    STATUS cu_status = NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentCreateContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == pp_content_identifier)
        {
            PPM_LOG_ERROR(("Invalid content identifier"));
            break;
        }

        *pp_content_identifier = NULL;

        if ((SYSTEMLOCATOR_NULL_HANDLE == npvr_cont_id) ||
            (SYSTEMLOCATOR_ILLEGAL_HANDLE == npvr_cont_id))
        {
            PPM_LOG_ERROR(("Invalid system loc hdl"));
            break;
        }

        /* Additional 1 byte is required for string terminator as system
           locator doesn't truncate with string terminator. */
        sys_status = SYSTEMLOCATOR_GetStringProperty(npvr_cont_id,
                                                     SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                     SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                                                     sys_content_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            PPM_LOG_ERROR(("Failed to get sysloc string property"));
            break;
        }

        p_content_id = (uint8_t *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (NULL == p_content_id)
        {
            PPM_LOG_ERROR(("Failed to alloc content id memory"));
            break;
        }

        pps_content.prog_id_ref = (unsigned long *)&prog_id;
        pps_content.uri = sys_content_id;
        cu_status =
            CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS, CU_CONTENT_TYPE_PVR,
                                       (void *)&pps_content, p_content_id,
                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to create content identifier cu_status 0x%x",
                           cu_status));
            ppm_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        PPM_LOG_INFO(("content_id = [%s]", p_content_id));

        *pp_content_identifier = p_content_id;
        ppm_status = PPM_INT_STATUS_OK;
    } while(false);

    /* Free content identifier memory incase of failure. Otherwise this will be freed
       after performing request with PPSC. */
    if (PPM_INT_STATUS_OK != ppm_status)
    {
        PPM_SAFE_FREE(p_content_id);
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentUpdateRespExtraInfo
*
******************************************************************************/
/*!
*  \brief         This function will update additional information of PPM response
*                 based on additional type set by caller.
*
*  \param[in]     addt_data - Reference to response addtional info.
*  \param[in]     prog_id   - Row id in PVR DB.
*  \param[out]    p_addt_info - Reference to PPM additional info.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentUpdateRespExtraInfo(
                                void                           *addt_data,
                                uint32_t                        prog_id,
                                PPM_API_RESPONSE_EXTRA_INFO    *p_addt_info)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_CONTENT_IDENTIFIER *ppsc_cont_id = NULL;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentUpdateRespExtraInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL != p_addt_info)
    {
        if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == p_addt_info->type)
        {
            ppsc_cont_id = (PPSC_API_CONTENT_IDENTIFIER *)addt_data;
            if (NULL != ppsc_cont_id)
            {
                p_addt_info->info.dest_identifier = NULL;
                ppm_status =
                    PPM_nPVRAgentCreateContentIdentifier(ppsc_cont_id->identifier.locator,
                                                         prog_id,
                                                         &(p_addt_info->info.dest_identifier));
            }
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentUpdateGetExtraInfo
*
******************************************************************************/
/*!
*  \brief         This function will update additional information of PPM response
*                 based on PPSC get response
*
*  \param[in]     json_resp - PPS JSON response.
*  \param[out]    p_addt_info - Reference to PPM additional info.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentUpdateGetExtraInfo(
                                PPSC_API_JSON_RESPONSE          *json_resp,
                                PPM_API_RESPONSE_EXTRA_INFO     *p_addt_info)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint32_t ui_index = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentUpdateGetExtraInfo"));
    PPM_LOG_FN_ENTRY();

    status = JSON_PARSER_UTIL_API_ReadObject(json_resp->json_body,
                                             json_resp->json_length,
                                             &ui_index,
                                             &(p_addt_info->info.disk_details),
                                             PPM_nPVRAgentJSONParseFillDiskDetails);

    if (SYSTEM_STATUS_OK == status)
    {
        ppm_status = PPM_INT_STATUS_OK;
    }
    else
    {
        PPM_LOG_ERROR(("Failed to parse PPSC PVR json rsponse"));
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgentJSONParseFillDiskDetails
******************************************************************************/
/*!
*  \brief         This function will parse PPSC disk quota details
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]value - Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS PPM_nPVRAgentJSONParseFillDiskDetails(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value)
{
    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
    PPM_API_DISK_DETAILS            *disk_details = (((PPM_API_DISK_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if (JVT_NUMBER == value_type)
    {
        if (strcmp((const char *)key, (const char *)"freeDiskSpace") == 0)
        {
            *value = &(disk_details->free_duration);
        }
        else if (strcmp((const char *)key, (const char *)"totalDiskSpace") == 0)
        {
            *value = &(disk_details->total_duration);
        }
        else if (strcmp((const char *)key, (const char *)"futureUsedDiskSpace") == 0)
        {
            *value = &(disk_details->booked_duration);
        }
        else
        {
            *skip_value = TRUE;
        }
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentDestroyRespExtraInfo
*
******************************************************************************/
/*!
*  \brief         This function will destroy response additional information
*                 allocated previously.
*
*  \param[in]     p_addt_info - Reference of Response additional info.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentDestroyRespExtraInfo(PPM_API_RESPONSE_EXTRA_INFO *p_addt_info)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentDestroyRespExtraInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL != p_addt_info)
    {
        ppm_status = PPM_INT_STATUS_OK;

        if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == p_addt_info->type)
        {
            PPM_SAFE_FREE(p_addt_info->info.dest_identifier);
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdatePPMErrorRespStatus
*
******************************************************************************/
/*!
*  \brief         This function will return PPM Error status based on PPSC error
*                 status.
*
*  \param[in]     ppsc_error_status - PPSC Error status.
*
*  \return        PPM error status values based on PPSC error status.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPMErrorRespStatus(PPSC_API_ERROR_STATUS ppsc_error_status)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdatePPMErrorRespStatus"));
    PPM_LOG_FN_ENTRY();

    switch (ppsc_error_status)
    {
        case PPSC_API_ERROR_STATUS_INTERNAL_ERROR:
            ppm_status = PPM_INT_STATUS_NOT_OK;
        break;

        case PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR:
            ppm_status = PPM_INT_STATUS_COMMUNICATION_ERROR;
        break;

        case PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR:
            ppm_status = PPM_INT_STATUS_INTERNAL_SERVER_ERROR;
        break;

        case PPSC_API_ERROR_STATUS_SERVER_NOT_IMPLEMENTED:
            ppm_status = PPM_INT_STATUS_NOT_IMPLEMENTED;
        break;

        case PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE:
            ppm_status = PPM_INT_STATUS_SERVICE_UNAVAILABLE;
        break;

        case PPSC_API_ERROR_STATUS_BAD_REQUEST:
            ppm_status = PPM_INT_STATUS_BAD_REQUEST;
        break;

        case PPSC_API_ERROR_STATUS_NOT_AUTHORIZED:
            ppm_status = PPM_INT_STATUS_NOT_AUTHORIZED;
        break;

        case PPSC_API_ERROR_STATUS_BOOKING_NOT_AUTHORIZED:
            ppm_status = PPM_INT_STATUS_BOOKING_NOT_AUTHORIZED;
        break;

        case PPSC_API_ERROR_STATUS_RECORDING_NOT_AUTHORIZED:
            ppm_status = PPM_INT_STATUS_RECORDING_NOT_AUTHORIZED;
        break;

        case PPSC_API_ERROR_STATUS_CHANNEL_NOT_AUTHORIZED:
            ppm_status = PPM_INT_STATUS_CHANNEL_NOT_AUTHORIZED;
        break;

        case PPSC_API_ERROR_STATUS_DISK_SPACE_CONFLICT_DETECTED:
            ppm_status = PPM_INT_STATUS_DISK_SPACE_CONFLICT_DETECTED;
        break;

        case PPSC_API_ERROR_STATUS_TUNER_CONFLICT_DETECTED:
            ppm_status = PPM_INT_STATUS_TUNER_CONFLICT_DETECTED;
        break;

        case PPSC_API_ERROR_STATUS_PVR_CONFLICTS:
            ppm_status = PPM_INT_STATUS_PVR_CONFLICTS;
        break;

        case PPSC_API_ERROR_STATUS_PRIVACY_CHECK_FAILED:
            ppm_status = PPM_INT_STATUS_PRIVACY_CHECK_FAILED;
        break;

        case PPSC_API_ERROR_STATUS_FORBIDDEN:
            ppm_status = PPM_INT_STATUS_FORBIDDEN;
        break;

        case PPSC_API_ERROR_STATUS_RESOURCE_ALREADY_EXISTS:
            ppm_status = PPM_INT_STATUS_ALREADY_BOOKED;
        break;

        case PPSC_API_ERROR_STATUS_CDS_OBJECT_ID_DOES_NOT_EXIST:
            ppm_status =PPM_INT_STATUS_OBJECT_ID_DOES_NOT_EXIST;
        break;

        case PPSC_API_ERROR_STATUS_RESOURCE_DOES_NOT_EXIST:
            ppm_status = PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST;
        break;

        case PPSC_API_ERROR_STATUS_INVALID_ACCEPT_HEADER:
            ppm_status = PPM_INT_STATUS_INVALID_HEADER;
        break;

        case PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT:
            ppm_status = PPM_INT_STATUS_TRANSACTION_TIMEOUT;
        break;

        case PPSC_API_ERROR_STATUS_MISSING_METADATA:
            ppm_status = PPM_INT_STATUS_METADATA_MISSING;
        break;

        default:
            ppm_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgentPPSResponseHandler
*
******************************************************************************/
/*!
*  \brief         This handler function will process response received for PPS
*                 request.
*
*  \param[in]     payload - Payload for the handler.
*  \param[in]     payload_length - Payload Length for the handler.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgentPPSResponseHandler(const void *payload, uint32_t payload_length)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_RESPONSE *resp_payload = (PPSC_API_RESPONSE *)payload;
    PPM_NPVR_AGENT_REQUEST_SESSION *npvr_agent_session = NULL;
    PPM_API_RESPONSE_EXTRA_INFO addt_info;
    PPM_API_RESPONSE_EXTRA_INFO *p_addt_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgentPPSResponseHandler"));
    PPM_LOG_FN_ENTRY();

    if (NULL != resp_payload)
    {
        npvr_agent_session = PPM_nPVRAgentGetSessionByPPSReqHdl(resp_payload->request_handle);

        if (NULL != npvr_agent_session)
        {
            npvr_agent_session->num_active_ppsc_requests--;

            memset(&addt_info, 0x00, sizeof(PPM_API_RESPONSE_EXTRA_INFO));

            /* PPSC Response status is being mapped to PPM status */
            if (PPSC_API_STATUS_OK == resp_payload->status)
            {
                if (PPSC_API_REQUEST_TYPE_ADD_BOOKING == resp_payload->request_type)
                {
                    ppm_status = PPM_INT_STATUS_OK;
                    if (NULL != resp_payload->response_info.locator)
                    {
                        addt_info.type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                        addt_info.info.dest_identifier = NULL;

                        ppm_status =
                            PPM_nPVRAgentUpdateRespExtraInfo((void *)resp_payload->response_info.locator,
                                                              (uint32_t)resp_payload->user_data,
                                                             &addt_info);

                        /* Destroy the cloned response locator provided by PPSC. */
                        if ((SYSTEMLOCATOR_NULL_HANDLE != resp_payload->response_info.locator->identifier.locator) &&
                            (SYSTEMLOCATOR_ILLEGAL_HANDLE != resp_payload->response_info.locator->identifier.locator))
                        {
                            SYSTEMLOCATOR_Delete(resp_payload->response_info.locator->identifier.locator);
                            resp_payload->response_info.locator->identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
                        }
                        PPM_FREE(resp_payload->response_info.locator);

                        if (PPM_INT_STATUS_OK == ppm_status)
                        {
                            p_addt_info = &addt_info;
                        }
                    }
                }
                else if ((PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM == resp_payload->request_type) ||
                         (PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM == resp_payload->request_type))
                {
                    /* p_addt_info will be NULL for update and delete operations. */
                    ppm_status = PPM_INT_STATUS_OK;
                }
                else if (PPSC_API_REQUEST_TYPE_GET_PVRS == resp_payload->request_type)
                {
                    if (NULL != resp_payload->response_info.json_resp)
                    {

                        addt_info.type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS;
                        memset(&(addt_info.info.disk_details), 0x00, sizeof(PPM_API_DISK_DETAILS));
                        ppm_status = PPM_nPVRAgentUpdateGetExtraInfo(resp_payload->response_info.json_resp,
                                                                     &addt_info);
                        if (PPM_INT_STATUS_OK == ppm_status)
                        {
                            /* used duration calculated in agent level as it is being done in XTV for local */
                            addt_info.info.disk_details.used_duration = addt_info.info.disk_details.total_duration - addt_info.info.disk_details.free_duration;
                            p_addt_info = &addt_info;
                        }
                    }
                    (void)PPSC_API_DestroyJSONResponse(resp_payload->response_info.json_resp->json_body);
                    PPM_FREE(resp_payload->response_info.json_resp);
                }
            }
            else
            {

                if (PPSC_API_STATUS_BOOKING_CONFLICT == resp_payload->status)
                {
                    ppm_status = PPM_INT_STATUS_RESOURCE_CONFLICT;
                }
                else
                {
                    ppm_status = PPM_INT_STATUS_NOT_OK;
                }

                if (NULL != resp_payload->response_info.error_info)
                {
                    ppm_status = PPM_nPVRAgent_UpdatePPMErrorRespStatus(resp_payload->response_info.error_info->error_status);

                    PPM_FREE(resp_payload->response_info.error_info);
                }
            }

            /* Overide reponse status only if resp status is OK(initialized vlaue)
               and new status is other than OK. */
            if ((PPM_INT_STATUS_OK == npvr_agent_session->resp_status) &&
                (PPM_INT_STATUS_OK != ppm_status))
            {
                npvr_agent_session->resp_status = ppm_status;
            }

            if(!npvr_agent_session->num_active_ppsc_requests)
            {
                PPM_LOG_INFO(("Notify client about resp status 0x%x for req hdl 0x%x",
                              ppm_status, npvr_agent_session->req_handle));

                PPM_nPVRAgent_ProcessPPSResponse(npvr_agent_session->req_handle,
                                                 npvr_agent_session->resp_status,
                                                 p_addt_info);

                PPM_Agent_RequestExecResponse(npvr_agent_session->req_handle, PPM_AGENT_NPVR_MASK,
                                              npvr_agent_session->resp_status, p_addt_info);
            }

            if (NULL != p_addt_info)
            {
                (void)PPM_nPVRAgentDestroyRespExtraInfo(p_addt_info);
            }
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return(ppm_status);
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_MsgCb
******************************************************************************/
/*!
*  \brief         NS callback for new TMS message.
*
*  \param[in]     event_msg - TMS message payload.
*  \param[in]     msg_size  - TMS message payload size.
*  \param[in]     prv_data  - cookie / tag used when registering with NS.
*
*  \return        None.
*
******************************************************************************/
static void PPM_nPVRAgent_TMS_MsgCb(
                                void                           *event_msg,
                         uint32_t                               msg_size,
                         uint32_t                               prv_data)
{
    PPM_TMS_EVENT_PAYLOAD tms_pl = { 0 };
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_MsgCb"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("event_msg = [%s], msg_size = [%x], prv_data = [%d]",
                  event_msg, msg_size, prv_data));

    do
    {
        /* 1. Validate event */
        if ((NULL == event_msg) || (msg_size == 0))
        {
            PPM_LOG_ERROR(("Received invalid event_msg"));
            break;
        }

        /* 2. Allocate memory to POST received event to PMM task */
        tms_pl.tms_msg = PPM_Malloc(msg_size);

        if (NULL == tms_pl.tms_msg)
        {
            PPM_LOG_ERROR(("PPM_Malloc failed for size = [%d]", msg_size));
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        memcpy(tms_pl.tms_msg, event_msg, msg_size);
        tms_pl.msg_size = msg_size;

        /* 3. POST TMS event to PMM task */
        int_status =
            PPM_PostEventToPPMTask(PPM_NPVR_AGENT_TMS_MSG_EVENT, &tms_pl,
                                   sizeof(PPM_TMS_EVENT_PAYLOAD));
    } while (false);

    if (PPM_INT_STATUS_OK != int_status)
    {
        /* Incase of failure cleanup memory */
        PPM_SAFE_FREE(tms_pl.tms_msg);
    }

    PPM_LOG_FN_EXIT(int_status);
}
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

