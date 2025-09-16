/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_cancel.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM nPVR Agent cancel (Delete) implementation
 *
 ******************************************************************************/

/* Standard Includes */
#include <stdint.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

/* General Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API Includes */
#include "apippm.h"
#include "ppsc_api.h"
#include "content_util.h"
#include "dp_db_planner.h"
#include "locator.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_dp.h"
#include "ppm_npvr_agent.h"
#include "ppm_npvr_agent_int.h"
#include "ppm_npvr_agent_cancel.h"

#define PPM_PPS_NUM_DELETE_PARAMS                (1U)   /* Maximum Number of Delete operation params to be set with PPSC.
                                                           The content id is only param required for deletion. */
#define PPM_PPS_INVALID_NUM_DELETE_PARAMS        (0U)   /* Invalid number of Delete operation PPSC params. */

static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPSCDeletionType(PPSC_API_DELETION_TYPE *p_ppsc_deletion_type, PPM_API_CANCELLATION_TYPE cancel_type);

static PPM_INT_STATUS PPM_nPVRAgent_SetDeleteReqParams(PPM_INT_PARAMS   *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *p_ppsc_req_params,
                                                       PPM_API_CANCELLATION_TYPE cancel_type);

static PPM_INT_STATUS PPM_nPVRAgent_ConverttoPPSCDeleteParams(PPM_INT_PARAMS   *int_params,
                                                              PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

/* @brief : Update planner DB with planner show property as false & then trigger
            delete request with PPS client */
static PPM_INT_STATUS PPM_nPVRAgent_HandleCancelBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl);

/* @brief : Create and trigger PPS delete request setting all request param */
static PPM_INT_STATUS PPM_nPVRAgent_RequestPPSCancelBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl);

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdatePPSCDeletionType
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC deletion type based on PPM
*                 cancellation type.
*
*  \param[out]    p_ppsc_deletion_type - Reference to PPSC deletion type.
*  \param[in]     cancel_type - PPM cancellation type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPSCDeletionType(PPSC_API_DELETION_TYPE *p_ppsc_deletion_type,
                                                           PPM_API_CANCELLATION_TYPE cancel_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_DELETION_TYPE deletion_type = PPSC_API_DELETION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdatePPSCDeletionType"));
    PPM_LOG_FN_ENTRY();

    if (NULL != p_ppsc_deletion_type)
    {
        int_status = PPM_INT_STATUS_OK;

        switch (cancel_type)
        {
            /* As 'Stop recording' not supported from HE(PPS), deleting the complete entry itself.
             * 'Stop reording' will be supported in future PHASES.
             */
            case PPM_API_CANCELLATION_TYPE_STOP_ITEM:
            case PPM_API_CANCELLATION_TYPE_DELETE_ITEM:
                deletion_type = PPSC_API_DELETION_TYPE_ITEM;
            break;

            case PPM_API_CANCELLATION_TYPE_DELETE_SERIES:
                deletion_type = PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_EPISODES;
            break;

            case PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS:
                deletion_type = PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_BOOKINGS;
            break;

            default:
                int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
        *p_ppsc_deletion_type = deletion_type;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetDeleteReqParams
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC delete request parameters.
*
*  \param[in]     int_params - Reference to PPM internal parameters.
*  \param[in]     p_ppsc_req_params - Reference to PPSC request params.
*  \param[in]     cancel_type - PPM cancellation type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetDeleteReqParams(PPM_INT_PARAMS   *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *p_ppsc_req_params,
                                                       PPM_API_CANCELLATION_TYPE cancel_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t pps_param_count = PPM_PPS_INVALID_NUM_DELETE_PARAMS;
    PPSC_API_DELETE_REQUEST *p_delete_request = NULL;
    PPSC_API_REQUEST_PARAM *p_delete_param = NULL;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetDeleteReqParams"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == p_ppsc_req_params)
        {
            PPM_LOG_ERROR(("Invalid PPSC req params"));
            break;
        }

        p_ppsc_req_params->request.delete_request = NULL;

        p_delete_request = (PPSC_API_DELETE_REQUEST *)PPM_Malloc(sizeof(PPSC_API_DELETE_REQUEST));

        if (NULL == p_delete_request)
        {
            PPM_LOG_ERROR(("Failed to alloc booking req"));
            break;
        }

        int_status = PPM_nPVRAgent_UpdatePPSCDeletionType(&(p_delete_request->deletion_type), cancel_type);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to update deletion type"));
            break;
        }

        int_status = PPM_INT_STATUS_NOT_OK;

        p_delete_param = (PPSC_API_REQUEST_PARAM *)PPM_Malloc(PPM_PPS_NUM_DELETE_PARAMS * sizeof(PPSC_API_REQUEST_PARAM));

        if (NULL == p_delete_param)
        {
            PPM_LOG_ERROR(("Failed to alloc booking param"));
            break;
        }

        int_status = PPM_nPVRAgent_SetPPSContentIdentifierList(int_params->content_identifier,
                                                               &p_delete_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set Content Identifier list"));
            break;
        }

        pps_param_count++;
    } while (loop_out_condition);

    PPM_LOG_INFO(("PPS param count [%d]", pps_param_count));

    if ((NULL != p_delete_request)&&
        (pps_param_count != PPM_PPS_INVALID_NUM_DELETE_PARAMS))
    {
        int_status = PPM_INT_STATUS_OK;
        p_delete_request->num_params = pps_param_count;
        p_delete_request->delete_params = p_delete_param;
        p_ppsc_req_params->request.delete_request = p_delete_request;
        p_ppsc_req_params->request_type = PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM;
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_delete_request);
        PPM_SAFE_FREE(p_delete_param);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_ConverttoPPSCDeleteParams
******************************************************************************/
/*!
*  \brief         This function will convert PPM booking params to PPSC request
*                 parameters.
*
*  \param[in]     int_params - Reference to PPM internal params.
*  \param[in]     ppsc_req_params - Reference to PPSC request params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_ConverttoPPSCDeleteParams(PPM_INT_PARAMS   *int_params,
                                                              PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ConverttoPPSCDeleteParams"));
    PPM_LOG_FN_ENTRY();

    if (NULL == int_params->req_params.cancel)
    {
        PPM_LOG_ERROR(("ERROR retrieving cancellation type"));
    }
    else if ((int_params->req_params.cancel->cancellation_type > PPM_API_CANCELLATION_TYPE_START) &&
             (int_params->req_params.cancel->cancellation_type < PPM_API_CANCELLATION_TYPE_END))
    {
        int_status = PPM_nPVRAgent_SetDeleteReqParams(int_params, ppsc_req_params,
                                                      int_params->req_params.cancel->cancellation_type);
    }
    else
    {
        PPM_LOG_ERROR(("ERROR Invalid cancellation type"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_CancelBooking
******************************************************************************/
/*!
*  \brief         This function will cancel the booking by parsing parameters
*                 and initiate PPSC delete request with required set of parameters.
*
*  \param[in]     p_npvr_agent_req_sess - Reference to NPVR agent session.
*  \param[in]     request_count - Number of bookings.
*  \param[in]     int_params_arr - Reference to array of PPM internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_CancelBooking(
                                PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_req_sess,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t req_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_CancelBooking"));
    PPM_LOG_FN_ENTRY();

    /* Multi event deletion is not yet supported, fail the request */
    if (request_count > 1)
    {
        PPM_LOG_ERROR(("Multi event deletion is not yet supported"));
        return (PPM_INT_STATUS_INVALID_PARAMETER);
    }

    p_npvr_agent_req_sess->p_ppsc_req_hdl =
                    PPM_Malloc(request_count*sizeof(PPSC_API_REQUEST_HANDLE));

    if (NULL != p_npvr_agent_req_sess->p_ppsc_req_hdl)
    {
        /* Initialise response status to PPM_INT_STATUS_OK. */
        p_npvr_agent_req_sess->resp_status = PPM_INT_STATUS_OK;

        for (req_indx = 0; req_indx < request_count; req_indx++)
        {
            p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx] =
                                            PPSC_API_INVALID_REQUEST_HANDLE;

            int_status =
                PPM_nPVRAgent_HandleCancelBooking(int_params_arr[req_indx],
                                                  &p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx]);

            if (PPM_INT_STATUS_OK != int_status)
            {
                p_npvr_agent_req_sess->resp_status = int_status;
                PPM_LOG_ERROR(("Failed to cancel booking for item indx [%d]",
                               req_indx));
                break;
            }
            p_npvr_agent_req_sess->num_active_ppsc_requests++;
        }

        /* In case of non zero ppsc requests and less than request count, callback
           should be provided only after receiving responses for ppsc requests. */
        if ((p_npvr_agent_req_sess->num_active_ppsc_requests) &&
            (request_count != p_npvr_agent_req_sess->num_active_ppsc_requests))
        {
            int_status = PPM_INT_STATUS_DEFER_EXEC_RESPONSE;
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to allocate PPSC hdls memory"));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/* @brief : Create and trigger PPS delete request setting all request param */
static PPM_INT_STATUS PPM_nPVRAgent_RequestPPSCancelBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_PARAMETERS ppsc_req_params = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_RequestPPSCancelBooking"));
    PPM_LOG_FN_ENTRY();

    do {
        /* 1. Create PPS request */
        ppsc_status =
            PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM,
                                   p_ppsc_req_hdl);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("PPS request creation failed"));
            break;
        }

        ppsc_req_params.request_type = PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM;

        /* 2.Map request params */
        int_status =
            PPM_nPVRAgent_ConverttoPPSCDeleteParams(int_params, &ppsc_req_params);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to convert to PPSC params ppsc_status - 0x%x",
                           ppsc_status));
            break;
        }

        /* 3. Set request params */
        ppsc_status =
            PPSC_API_SetRequestParameters(*p_ppsc_req_hdl, &ppsc_req_params);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to set PPSC params ppsc_status - 0x%x",
                           ppsc_status));
        }

        /* 4. Execute Request */
        ppsc_status =
            PPSC_API_PerformRequest(*p_ppsc_req_hdl, (PPSC_TAG)*p_ppsc_req_hdl,
                                    PPM_nPVRAgentPPSRequestCb);

        /* Destroy PPS request params */
        (void)PPM_nPVRAgent_DestroyPPSCReqparams(&ppsc_req_params);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to delete PPS booking pps_req_hndl = [0x%x], status = [0x%x]",
                           *p_ppsc_req_hdl, ppsc_status));
        }
    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* @brief : Update planner DB with planner show property as false & then trigger
            delete request with PPS client */
static PPM_INT_STATUS PPM_nPVRAgent_HandleCancelBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_HandleCancelBooking"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (PPM_INT_STATUS_OK != PPM_nPVRAgent_convertToPPSURI(int_params))
        {
            PPM_LOG_ERROR(("Failed to get PPS URI"));
            break;
        }

        if (OK != CU_GetContentReference(int_params->content_identifier,
                                           CU_GET_REF_TYPE_PROGRAM_ID, &prog_id,
                                           sizeof(prog_id)))
        {
            PPM_LOG_ERROR(("Failed to get program ID"));
            break;
        }

        /* If program ID is invalid, content not present in DB.
             Hence update not required */
        if (DBP_INVALID_PROGRAM_ID != prog_id)
        {
            content_element.content_property = &content_property;

            DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        prog_id, content_element.num_of_properties);

            /* 4. Set planner show property false */
            int_status = PPM_DP_SetPlannerShowProp(&content_element, FALSE);

            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_LOG_ERROR(("Failed to update planner show property to FALSE"));
                break;
            }
        }

        /* 5. Trigger cancel request with PPS client */
        int_status =
            PPM_nPVRAgent_RequestPPSCancelBooking(int_params, p_ppsc_req_hdl);

        /* Clean up, in case of failure roll back planner show property */
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_DP_SetPlannerShowProp(&content_element, TRUE);
        }

    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

