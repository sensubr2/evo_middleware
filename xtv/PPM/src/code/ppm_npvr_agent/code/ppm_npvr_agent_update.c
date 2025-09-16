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
 *  File Name           : ppm_npvr_agent_update.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM nPVR Agent Update implementation
 *
 ******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <nds/xstd.h>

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

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_npvr_agent.h"
#include "ppm_npvr_agent_int.h"
#include "ppm_npvr_agent_update.h"

#include "json_parser_util_api.h"
#include "ppm_npvr_agent_util.h"

#define PPM_PPS_NUM_UPDATE_PARAMS             (2U)    /* Maximum Number of update operation params to be set with PPSC.
                                                         The property which needs to be udpated and content id are required. */
#define PPM_PPS_INVALID_NUM_UPDATE_PARAMS     (0U)    /* Invalid number of update operation PPSC params. */

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ConverttoPPSCUpdateParams
*
******************************************************************************/
/*!
*  \brief         This function will convert PPM update params to PPSC request
*                 parameters.
*
*  \param[in]     int_params - Reference to Internal params.
*  \param[out]    ppsc_req_params - Reference to PPSC request parameters.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_ConverttoPPSCUpdateParams(PPM_INT_PARAMS   *int_params,
                                                              PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_UPDATE_MASK update_mask = PPM_UPDATE_MASK_NONE;
    PPSC_API_UPDATE_REQUEST *p_update_request = NULL;
    PPSC_API_REQUEST_PARAM *p_update_param = NULL;
    PPSC_API_UPDATE_PROPERTY *p_update_prop = NULL;
    uint32_t pps_param_count = PPM_PPS_INVALID_NUM_UPDATE_PARAMS;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ConverttoPPSCUpdateParams"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == ppsc_req_params)
        {
            PPM_LOG_ERROR(("Invalid PPSC req params"));
            break;
        }

        ppsc_req_params->request.update_request = NULL;

        (void)PPM_UTIL_GetUpdateMask(int_params, &update_mask);

        if (PPM_UPDATE_MASK_NONE == update_mask)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid update property"));
            break;
        }

        p_update_request = (PPSC_API_UPDATE_REQUEST *)PPM_Malloc(sizeof(PPSC_API_UPDATE_REQUEST));

        if (NULL == p_update_request)
        {
            PPM_LOG_ERROR(("Failed to alloc booking req"));
            break;
        }

        p_update_request->update_type = PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY;

        p_update_prop = (PPSC_API_UPDATE_PROPERTY *)PPM_Malloc(sizeof(PPSC_API_UPDATE_PROPERTY));

        if (NULL == p_update_prop)
        {
            PPM_LOG_ERROR(("Failed to alloc update prop"));
            break;
        }

        p_update_param = (PPSC_API_REQUEST_PARAM *)PPM_Malloc(PPM_PPS_NUM_UPDATE_PARAMS * sizeof(PPSC_API_REQUEST_PARAM));

        if (NULL == p_update_param)
        {
            PPM_LOG_ERROR(("Failed to alloc update param"));
            break;
        }

        int_status = PPM_nPVRAgent_SetPPSContentIdentifierList(int_params->content_identifier,
                                                               &p_update_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set content identifier list"));
            break;
        }

        pps_param_count++;

        pps_param_count += PPM_nPVRAgent_SetPPSCParamsFromCommonParams(int_params,
                                                                       &p_update_param[pps_param_count]);
    } while (loop_out_condition);

    PPM_LOG_INFO(("PPS param count %u", pps_param_count));

    if ((NULL != p_update_request)&&
        (pps_param_count != PPM_PPS_INVALID_NUM_UPDATE_PARAMS))
    {
        int_status = PPM_INT_STATUS_OK;
        p_update_prop->update_param = p_update_param;
        p_update_prop->num_params = pps_param_count;
        p_update_request->update.update_prop = p_update_prop;
        ppsc_req_params->request.update_request = p_update_request;
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_update_request);
        PPM_SAFE_FREE(p_update_param);
        PPM_SAFE_FREE(p_update_prop);
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdateBooking
*
******************************************************************************/
/*!
*  \brief         This function will convert PPM update params to PPSC request
*                 parameters.
*
*  \param[in/out] p_npvr_agent_req_sess - Reference to NPVR agent session.
*  \param[in]     request_count - Requests count.
*  \param[out]    int_params_arr - Reference to Array of Internal Params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_UpdateBooking(PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_req_sess,
                                           uint32_t request_count,
                                           PPM_INT_PARAMS_ARR *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
    PPSC_API_REQUEST_PARAMETERS ppsc_req_params;
    uint32_t req_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateBooking"));
    PPM_LOG_FN_ENTRY();

    p_npvr_agent_req_sess->p_ppsc_req_hdl = PPM_Malloc(request_count*sizeof(PPSC_API_REQUEST_HANDLE));

    if(NULL != p_npvr_agent_req_sess->p_ppsc_req_hdl)
    {
        /* Initialise response status to PPM_INT_STATUS_OK. */
        p_npvr_agent_req_sess->resp_status = PPM_INT_STATUS_OK;

        for (req_indx = 0; req_indx < request_count; req_indx++)
        {
            p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx] = PPSC_API_INVALID_REQUEST_HANDLE;
        }

        for (req_indx = 0; req_indx < request_count; req_indx++)
        {
            ppsc_status = PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM,
                                                 &(p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx]));

            if(PPSC_API_STATUS_OK == ppsc_status)
            {
                memset(&ppsc_req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));
                ppsc_req_params.request_type = PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM;
                ppsc_req_params.request.update_request = NULL;

                ppsc_req_hdl = p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx];

                int_status = PPM_nPVRAgent_convertToPPSURI(int_params_arr[req_indx]);

                if (PPM_INT_STATUS_OK == int_status)
                {
                    int_status = PPM_nPVRAgent_ConverttoPPSCUpdateParams(int_params_arr[req_indx],
                                                                      &ppsc_req_params);
                }
                if (PPM_INT_STATUS_OK == int_status)
                {
                    ppsc_status = PPSC_API_SetRequestParameters (ppsc_req_hdl, &ppsc_req_params);

                    if (PPSC_API_STATUS_OK == ppsc_status)
                    {
                        ppsc_status = PPSC_API_PerformRequest(ppsc_req_hdl, (PPSC_TAG)ppsc_req_hdl,
                                                              PPM_nPVRAgentPPSRequestCb);
                    }
                    else
                    {
                        PPM_LOG_ERROR(("Failed to set PPSC params ppsc_status - 0x%x", ppsc_status));
                    }

                    if (PPSC_API_STATUS_OK != ppsc_status)
                    {
                        PPM_LOG_ERROR(("Failed to add event booking ppsc_status - 0x%x", ppsc_status));
                        int_status = PPM_INT_STATUS_NOT_OK;
                    }

                    (void)PPM_nPVRAgent_DestroyPPSCReqparams(&ppsc_req_params);
                }
                else
                {
                    PPM_LOG_ERROR(("Failed to convert to PPSC params ppsc_status - 0x%x", ppsc_status));
                }
            }

            if (PPM_INT_STATUS_OK != int_status)
            {
                p_npvr_agent_req_sess->resp_status = int_status;
                PPM_LOG_ERROR(("Failed to update booking for item indx %u", req_indx));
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
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

