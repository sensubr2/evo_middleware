/*****************************************************************************
 *  Copyright (c) 2015  : CISCO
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
 *  File Name           : ppm_npvr_agent_fetch.c
 *  Author              : Raviteja K
 *  Originated          :
 *
 *  Description         : PPM nPVR Agent get disk quota implementation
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

/* Internal Includes */
#include "json_parser_util_api.h"
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_npvr_agent_util.h"
#include "ppm_npvr_agent.h"
#include "ppm_npvr_agent_int.h"
#include "ppm_npvr_agent_fetch.h"

/*PVR source to be set with PPSC*/
#define PPM_NPVRAGENT_PVRID  "nPVR"

static PPM_INT_STATUS PPM_nPVRAgent_RequestPPSCFetch(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_Fetch
******************************************************************************/
/*!
*  \brief         This function will fetch the individual PVR
*
*  \param[in]     p_npvr_agent_req_sess - Reference to NPVR agent session.
*  \param[in]     request_count - Number of bookings.
*  \param[in]     int_params_arr - Reference to array of PPM internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_Fetch(
                                PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_req_sess,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t       req_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_Fetch"));
    PPM_LOG_FN_ENTRY();

    /* Multi PVR is not yet supported, fail the request */
    if (request_count > 1)
    {
        PPM_LOG_ERROR(("Multi PVR is not yet supported"));
        return (PPM_INT_STATUS_INVALID_PARAMETER);
    }

    p_npvr_agent_req_sess->p_ppsc_req_hdl =
                    (PPSC_API_REQUEST_HANDLE *)PPM_Malloc(request_count*sizeof(PPSC_API_REQUEST_HANDLE));

    if (NULL != p_npvr_agent_req_sess->p_ppsc_req_hdl)
    {
        /* Initialise response status to PPM_INT_STATUS_OK. */
        p_npvr_agent_req_sess->resp_status = PPM_INT_STATUS_OK;

        for (req_indx = 0; req_indx < request_count; req_indx++)
        {
            p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx] =
                                            PPSC_API_INVALID_REQUEST_HANDLE;

            if (PPM_PMASK_CHECK(int_params_arr[req_indx]->pmask,
                                PPM_API_PARAMETER_TYPE_FETCH))
            {
                if (NULL != int_params_arr[req_indx]->req_params.fetch)
                {
                    switch (int_params_arr[req_indx]->req_params.fetch->fetch_type)
                    {
                        case PPM_API_FETCH_TYPE_DISK_SPACE:
                            int_status =
                                PPM_nPVRAgent_RequestPPSCFetch(
                                        int_params_arr[req_indx],
                                        &p_npvr_agent_req_sess->p_ppsc_req_hdl[req_indx]);
                            break;
                        default:
                            break;
                    }
                }
            }

            if (PPM_INT_STATUS_OK != int_status)
            {
                p_npvr_agent_req_sess->resp_status = int_status;
                PPM_LOG_ERROR(("Failed to Get data for item indx [%d]",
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

/******************************************************************************
*  Function Name : PPM_nPVRAgent_RequestPPSCFetch
******************************************************************************/
/*!
*  \brief         This function will create and trigger PPS get request
*                 setting all request param
*
*  \param[in]     int_params - PPM internal param.
*  \param[in]     p_ppsc_req_hdl - PPSC request handle.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_RequestPPSCFetch(
                                PPM_INT_PARAMS                 *int_params,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_FAILED;
    PPSC_API_REQUEST_PARAMETERS ppsc_req_params;
    PPSC_API_GET_PVR_REQUEST get_pvr_request;
    PPSC_API_REQUEST_PARAM get_pvr_params;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_RequestPPSCFetch"));
    PPM_LOG_FN_ENTRY();

    memset(&ppsc_req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));
    memset(&get_pvr_request, 0x00, sizeof(PPSC_API_GET_PVR_REQUEST));
    memset(&get_pvr_params, 0x00, sizeof(PPSC_API_REQUEST_PARAM));

    do {
        /* 1. Create PPS request */
        ppsc_status =
            PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_GET_PVRS,
                                   p_ppsc_req_hdl);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("PPS request creation failed"));
            break;
        }

        ppsc_req_params.request_type = PPSC_API_REQUEST_TYPE_GET_PVRS;

        /* 2.Map request params */
        /*Presently hardcoded the PVRID to nPVR*/
        sys_status = SYSTEMSTRING_Create((const uint8_t *)PPM_NPVRAGENT_PVRID,
                                         strlen((char *)PPM_NPVRAGENT_PVRID),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(get_pvr_params.param.pvr_source));

        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != get_pvr_params.param.pvr_source))
        {
            get_pvr_params.param_type = PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE;
            get_pvr_request.num_get_pvr_params = 1U;
            get_pvr_request.get_pvr_params = &get_pvr_params;
            ppsc_req_params.request.get_pvr_request = &get_pvr_request;
            /* 3. Set request params */
            ppsc_status =
                PPSC_API_SetRequestParameters(*p_ppsc_req_hdl, &ppsc_req_params);
        }

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to set PPSC params ppsc_status - 0x%x",
                           ppsc_status));
            break;
        }

        /* 4. Execute Request */
        ppsc_status =
            PPSC_API_PerformRequest(*p_ppsc_req_hdl, (PPSC_TAG)*p_ppsc_req_hdl,
                                    PPM_nPVRAgentPPSRequestCb);

        /* Destroy PPS request params to free the request params set to PPSC*/
        (void)PPM_nPVRAgent_DestroyPPSCReqparams(&ppsc_req_params);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to get PVR data, pps_req_hndl = [0x%x], status = [0x%x]",
                           *p_ppsc_req_hdl, ppsc_status));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

