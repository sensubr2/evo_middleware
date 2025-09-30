/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


#include <string.h>
#include <stdlib.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <http_api.h>
#include <systemutil_thread.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_encoder_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"
#include "cmdc_hep_req_perf.h"
#include "cmdc_hep_encoder.h"

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the filter parameters for the request handle.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP Client
 * @param[in]
 * filter_info      - Filter param of the type 'CMDC_HEP_API_Filter_Params_t' & corresponding filter values
 *                  - if the request_handle already holds the Filter_type & value and the same filter type is given again in the next API call:
 *                    it'll be overwritten with the given latest value.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the filter parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the filter parameter is failed due to invalid / NULL values for request_handle, filter_info 
 */
SYSTEM_STATUS CMDC_HEP_API_Set_FilterParam(
                                            CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Filter_Info_t*     filter_info)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_FilterParam");

    if (filter_info == NULL)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (false == CMDC_HEP_IsInitialized())
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_RCM_Set_FilterParams(request_handle,filter_info))
    {
        CMDC_HEP_LOG_ERROR(("setting filter params failed"));
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the filter parameter for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_API_STATUS_FAILED.
 * 2) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_API_STATUS_OK.
 * 3) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP
 * @param[in]
 * filter_params    - filter params of the type 'CMDC_HEP_API_Filter_Params_t'
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Clearing filter parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing filter parameter failed
 *
*/
SYSTEM_STATUS CMDC_HEP_API_Clear_Filter(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Filter_Params_t filter_param)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Clear_Filter");

    if (false == CMDC_HEP_IsInitialized())
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_Clear_Filter( request_handle,filter_param))
    {
       CMDC_HEP_LOG_ERROR(("Clear Filter Failed"));
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the sort parameters for the request handle.
 *
 * @param[in]
 * request_handle       - Client's request Handle registered with HEP
 * @param[in]
 * sort_info            - List of sort params of the type 'CMDC_HEP_API_Sort_Parameters_t' & corresponding sort values.
 *                      - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *                        it'll be overwritten with the given latest value.
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the sort parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_info 
 */
SYSTEM_STATUS CMDC_HEP_API_Set_SortParam(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Sort_Info_t *sort_info)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_SortParam");

    if (sort_info == NULL)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (false == CMDC_HEP_IsInitialized())
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_RCM_Set_SortParams(request_handle,sort_info))
    {
        CMDC_HEP_LOG_ERROR(("Setting sort params failed"));
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the sort parameter provided parameter for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_HEP_API_STATUS_FAILED.
 * 2) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_HEP_API_STATUS_OK.
 * 4) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 *
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP
 * @param[in]
 * sort_param       - sort param of the type 'CMDC_HEP_API_Sort_Type_t'
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Clearing all filter parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing atleast one filter params failed
 *
*/
SYSTEM_STATUS CMDC_HEP_API_Clear_Sort(CMDC_HEP_API_RequestHandle_t request_handle,
                                      CMDC_HEP_API_Sort_Type_t    sort_param)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Clear_Sort");

    if (false == CMDC_HEP_IsInitialized())
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_RCM_Clear_Sort(request_handle,sort_param))
    {
        CMDC_HEP_LOG_ERROR(("Clearing sort params failed"));
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
    }
    CMDC_HEP_FN_EXIT(status);
    return status;
}

