/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_npvr_agent_db.c
 *       Author       : Shrinivas Kamath,
 *       Created      : 10/28/2014 03:03:48 PM
 *       Originated   :
 *       Description  : nPVR DB interactions.
 *
 ******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

#include "x37_ctlg.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apippm.h"
#include "ppsc_api.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "locator.h"
#include "content_util.h"

#include "json_parser_util_api.h"
#include "pvr_parse_catalog_item_util.h"

#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_client.h"
#include "ppm_dp.h"
#include "ppm_dp_param_map.h"
#include "ppm_npvr_agent.h"

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */
#include "json_parse_catalogitem.h"
#include "ppm_npvr_agent_util.h"
#include "ppm_npvr_agent_db.h"

/* Maximum Number of DBP_CONTENT_PROPERTY params that can be set with EMD DBP for gateway booking. */
#define MAX_BOOKING_PROPERTY                        (50)

/* SQL query size for getting prog id given event referance and uri */
#define PPM_FILTER_STR_QUERY_SZ          (128 + MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)

/* @brief : Update pvr db, with pps content uri, & temp boking as FALSE */
static PPM_INT_STATUS PPM_nPVRAgent_UpdateDBEntry(
                                uint32_t                        prog_id,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info);

/* @brief : Process Add booking response from PPS => update planner show and URI */
static PPM_INT_STATUS PPM_nPVRAgent_ProcessAddBookingResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info);

/* @brief : Process Cancel booking response from PPS => delete from PVR DB on SUCCESS */
static PPM_INT_STATUS PPM_nPVRAgent_ProcessCancelBookingResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status);

/* @brief : Process update response from PPS => update property in the DB on SUCCESS */
static PPM_INT_STATUS PPM_nPVRAgent_ProcessUpdateResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status);

static PPM_INT_STATUS PPM_nPVRAgent_UpdateDBEntryForUpdateParams(
                                uint32_t                        prog_id,
                                uint32_t                        update_mask,
                                PPM_INT_PARAMS                 *int_params);

extern uint32_t MDM_UtilsGetHash(const char* string);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_AddDBEntry
******************************************************************************/
/*!
*  \brief         Add entry / row to PVR DB
*
*  \param[in]     int_params    - PPM internal structure containing all params.
*  \param[out]    prog_id       - Inserted row id in PVR DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_AddDBEntry(
                                PPM_INT_PARAMS                 *int_params,
                                uint32_t                       *prog_id)
{
    DBP_CONTENT_PROPERTY content_property[MAX_BOOKING_PROPERTY] =
                                {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    LOCATOR locator = {0};
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_AddDBEntry"));
    PPM_LOG_FN_ENTRY();

    do {
        content_element.content_property = content_property;

        /* 1. Map PPM Params to DB param bag */
        int_status =
            PARAMMAP_2DPBookingParams(int_params, &content_element, &locator);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed map DBP content from PPM params"));
            break;
        }

        /* 2. Temp Booking is true, connfirm booking on PPS response */
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                    EMD_PLANNER_PROP_IS_SHOW,
                                    FALSE, content_element.num_of_properties);

        /* Update the record status and content status to default value */
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                    EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                    DBP_BOOKING_STATUS_BOOKED, content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                    EMD_PLANNER_PROP_CONTENT_STATUS,
                                    DBP_CONTENT_STATUS_NO_CONTENT, content_element.num_of_properties);

        /* 3. Insert row to DB */
        sstatus = DBP_InsertDVRContent(&content_element, 1, (ULONG *)prog_id);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PPM_LOG_ERROR(("Failed to add content with DB"));
            break;
        }

        int_status = PPM_INT_STATUS_OK;
    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_ProcessBookingResponse
******************************************************************************/
/*!
*  \brief         Process PPS response and update DB dependng on request type.
*
*  \param[in]     request_handle        - PPM request handle
*  \param[in]     pps_resp_status       - PPM status (mapped from PPS response status)
*  \param[in]     ppm_resp_extra_info   - Extra info related to PPS booking
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_ProcessPPSResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_REQUEST_OPERATION_TYPE operation_type = PPM_API_REQUEST_OPERATION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ProcessPPSResponse"));
    PPM_LOG_FN_ENTRY();

    do {
        /* 1. Get PPM request / operation type */
        int_status = PPM_GetOperationType(request_handle, &operation_type);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to request operation type"));
            break;
        }

        /* 2. Based on PPM request / operation type process response */
        switch (operation_type)
        {
         case PPM_API_REQUEST_OPERATION_TYPE_ADD:
            int_status =
                PPM_nPVRAgent_ProcessAddBookingResponse(request_handle,
                                                        pps_resp_status,
                                                        ppm_resp_extra_info);
            break;

         case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
            int_status =
                 PPM_nPVRAgent_ProcessCancelBookingResponse(request_handle,
                                                            pps_resp_status);
            break;

         case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
            int_status =
                 PPM_nPVRAgent_ProcessUpdateResponse(request_handle,
                                                     pps_resp_status);
            break;

         /*For PPSC get operation no DB update is required.*/
         case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
            int_status = PPM_INT_STATUS_OK;
            break;

         default:
            /* invalid operation type */
            PPM_LOG_ERROR(("Invalid operation type"));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* @brief : Process Cancel booking response from PPS => delete from PVR DB on SUCCESS */
static PPM_INT_STATUS PPM_nPVRAgent_ProcessCancelBookingResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAMS *int_params = NULL;
    DBP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ProcessCancelBookingResponse"));
    PPM_LOG_FN_ENTRY();

    /* Multi request is not yet supported, default param index = 0 */
    int_status = PPM_GetRequestParams(request_handle, 0, &int_params);

    if (PPM_INT_STATUS_OK != int_status)
    {
        /* Request was successfully triggered, however when processing response */
        /* request params retrieval failed, execution should not reach here */
        PPM_LOG_FATAL(("Corruption in request params"));
    }
    else if (PPM_INT_STATUS_OK == pps_resp_status)
    {
        /* PPS deletion is successfull, next step delete from PVR DB */
        int_status = PPM_nPVRAgent_DelDBEntry(int_params);
    }
    else
    {
        content_element.content_property = &content_property;
        /* PPS deletion failed, revert / update planner show property TRUE */
        if (PPM_INT_STATUS_OK ==
            PPM_DP_GetProgIDFromReqParams(int_params, &prog_id))
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        prog_id, content_element.num_of_properties);

            int_status = PPM_DP_SetPlannerShowProp(&content_element, TRUE);
        }
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* @brief : Process Add booking response from PPS => update planner show and URI */
static PPM_INT_STATUS PPM_nPVRAgent_ProcessAddBookingResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAMS *int_params = NULL;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ProcessAddBookingResponse"));
    PPM_LOG_FN_ENTRY();

    do {
        /* 1. Get PPM request params.                                            */
        /*    ADD request does not support multiple param set => param index = 0 */
        int_status = PPM_GetRequestParams(request_handle, 0, &int_params);

        if (PPM_INT_STATUS_OK != int_status)
        {
            /* Request was successfully triggered, however when processing response */
            /* request params retrieval failed, execution should not reach here     */
            PPM_LOG_FATAL(("Corruption in request params"));
            break;
        }

        /* 2. Get prog id from request params */
        int_status = PPM_DP_GetProgIDFromReqParams(int_params, &prog_id);

        if (int_status != PPM_INT_STATUS_OK)
        {
            PPM_LOG_ERROR(("Unable to fetch program ID"));
            break;
        }

        if (pps_resp_status == PPM_INT_STATUS_OK)
        {
            /* 3.1. PPS booking confirmation (HTTP : 200 OK)    */
            /*      Update pvr db, with pps content uri, & temp */
            /*      booking as FALSE                            */

            int_status =
                PPM_nPVRAgent_UpdateDBEntry(prog_id, ppm_resp_extra_info);
        }
        else if (pps_resp_status == PPM_INT_STATUS_PPS_ACCEPTED)
        {
            /* 3.2. PPS booking accepted (HTTP : 202 ACCEPTED) */
            /*      Update pvr db, with pps transaction ID     */

            /* Complete this case in future iterations */
            int_status = PPM_INT_STATUS_NOT_OK;
        }
        else
        {
            /* 3.3. Failure response for PPS booking request.   */
            /*      Delete pvr db entry                         */
            int_status = PPM_UTIL_DeleteDVRContent (prog_id);
            PPM_LOG_INFO(("Del status = [%d]", int_status));
        }
    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_ProcessUpdateResponse
******************************************************************************/
/*!
*  \brief         Process PPS update response.
*
*  \param[in]     request_handle        - PPM request handle
*  \param[in]     pps_resp_status       - PPM status (mapped from PPS response status)
*  \param[in]     ppm_resp_extra_info   - Extra info related to update
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_ProcessUpdateResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAMS *int_params = NULL;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;
    uint32_t update_mask = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ProcessUpdateResponse"));
    PPM_LOG_FN_ENTRY();

    do {
            if (pps_resp_status == PPM_INT_STATUS_OK)
            {
                int_status = PPM_INT_STATUS_OK;

                /* Return status is OK as the response is OK. In case of series, some of
                   the events may not be part of DB, hence DB updation may fail. Hence
                   ignoring the DB update status */
                if (PPM_INT_STATUS_OK != PPM_GetRequestParams(request_handle, 0, &int_params))
                {
                    PPM_LOG_ERROR(("Failed to get PPM Request params"));
                    int_status = PPM_INT_STATUS_NOT_OK;
                    break;
                }

                if (PPM_INT_STATUS_OK != PPM_DP_GetProgIDFromReqParams(int_params, &prog_id))
                {
                    PPM_LOG_ERROR(("Unable to fetch program ID"));
                    break;
                }

                if (DBP_INVALID_PROGRAM_ID == prog_id)
                {
                    PPM_LOG_INFO(("Invalid prog id, content unavailable in DB for the given PPS Uri"));
                    break;
                }

                if ((PPM_INT_STATUS_OK != PPM_UTIL_GetUpdateMask(int_params, &update_mask))
                                                                || (update_mask == 0))
                {
                    PPM_LOG_ERROR(("Unable to fetch update mask, or no updates available"));
                    break;
                }

                int_status = PPM_nPVRAgent_UpdateDBEntryForUpdateParams(prog_id, update_mask, int_params);
            }

        } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_DelEMDEntry
******************************************************************************/
/*!
*  \brief         Delete entry from PVR DB, given the PPM request params
*
*  \param[in]     int_params    - PPM internal structure containing all params.
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_DelDBEntry(
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_DelDBEntry"));
    PPM_LOG_FN_ENTRY();

    do {
        /* Get program id from dvb loc and start time (present in req params) */
        int_status = PPM_DP_GetProgIDFromReqParams(int_params, &prog_id);

        if (int_status != PPM_INT_STATUS_OK)
        {
            PPM_LOG_ERROR(("Unable to fetch program ID"));
            break;
        }

        if (DBP_INVALID_PROGRAM_ID == prog_id)
        {
            PPM_LOG_INFO(("Invalid prog id, content unavailable in DB for the given PPS Uri"));
            break;
        }

        int_status = PPM_UTIL_DeleteDVRContent(prog_id);

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* @brief : Update pvr db, with pps content uri, & temp boking as FALSE */
static PPM_INT_STATUS PPM_nPVRAgent_UpdateDBEntry(
                                uint32_t                        prog_id,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    DBP_CONTENT_PROPERTY filter_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT filter = INITIALIZE_DBP_CONTENT_ELEMENT;

    DBP_CONTENT_PROPERTY update_property[3] = { INITIALIZE_DBP_CONTENT_PROPERTY };
    DBP_CONTENT_ELEMENT update_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    uint8_t uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateEMDEntry"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Filter */
        filter_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        filter_property.property_value.integer_value = prog_id;
        filter.content_property = &filter_property;
        filter.num_of_properties = 1;

        update_element.content_property = update_property;

        if ((NULL != ppm_resp_extra_info) &&
            (ppm_resp_extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER))
        {
            status =
                CU_GetContentReference(ppm_resp_extra_info->info.dest_identifier,
                                       CU_GET_REF_TYPE_PVR_ITEM_URI, uri,
                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if (OK != status)
            {
                PPM_LOG_ERROR(("Failed to get PVR_ITEM_URI from CI"));
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                break;
            }

            PPM_LOG_INFO(("PPS CI = [%s] & Uri = [%s]",
                          ppm_resp_extra_info->info.dest_identifier, uri));

            /* Update 1 : PPS content URI */
            DBP_UPDATE_CHAR_CONTENT_PROP(update_element.content_property,
                                         EMD_PLANNER_PROP_CONTENT_URI, uri,
                                         strlen((char *)uri), update_element.num_of_properties);
        }

        /* Update 2 : planner show = TRUE */
        DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                    EMD_PLANNER_PROP_IS_SHOW,
                                    TRUE, update_element.num_of_properties);

        /* Update 3 : Record booking status */
        DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                    EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                    DBP_BOOKING_STATUS_BOOKED, update_element.num_of_properties);

        /* Update DB entry */
        sstatus = DBP_UpdateDVRContent(&filter, &update_element, 1);

        int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);
    } while(false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

static PPM_INT_STATUS PPM_nPVRAgent_UpdateDBEntryForUpdateParams(
                        uint32_t                        prog_id,
                        uint32_t                        update_mask,
                        PPM_INT_PARAMS                 *int_params)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY filter_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT filter = { 0 };
    DBP_CONTENT_ELEMENT update_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    uint32_t l_indx = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    bool update_item_found = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateDBEntryForUpdateParams"));
    PPM_LOG_FN_ENTRY();

    /* Filter */
    filter_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_property.property_value.integer_value = prog_id;
    filter.content_property = &filter_property;
    filter.num_of_properties = 1;

    update_element.content_property = &update_property;

    for (l_indx = PPM_UPDATE_MASK_BOOKING;
                l_indx < PPM_UPDATE_MASK_LAST_VALUE  && !update_item_found;
                l_indx <<= 1)
    {
        if (!(update_mask & l_indx))
        {
            /* This mask is not set, so continue */
            continue;
        }
        switch (update_mask & l_indx)
        {
            case PPM_UPDATE_MASK_KEEP_FLAG:
                if ((NULL != int_params->common_params)
                    && (PPM_PMASK_CHECK(int_params->pmask,
                                    PPM_UPDATE_MASK_KEEP_FLAG)))
                {
                    DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property, EMD_PLANNER_PROP_KEEP_FLAG,
                         int_params->common_params->keep, update_element.num_of_properties);
                    update_item_found = true;
                    PPM_LOG_INFO(("PPM_UPDATE_MASK_KEEP_FLAG : %d", int_params->common_params->keep));
                }
                break;

            case PPM_UPDATE_MASK_LOCK_FLAG:
                if ((NULL != int_params->common_params)
                    && (PPM_PMASK_CHECK(int_params->pmask,
                                    PPM_UPDATE_MASK_LOCK_FLAG)))
                {
                    DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property, EMD_PLANNER_PROP_KEEP_FLAG,
                         int_params->common_params->lock, update_element.num_of_properties);
                    update_item_found = true;
                    PPM_LOG_INFO(("PPM_UPDATE_MASK_LOCK_FLAG : %d", int_params->common_params->lock));
                }
                break;

            default:
                PPM_LOG_ERROR(("UPDATE type [%x], is not supported for NETWORK",
                                (update_mask & l_indx)));
                break;
        }
    }

    if (true == update_item_found)
    {
        sstatus = DBP_UpdateDVRContent(&filter, &update_element, 1);
    }
    int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);

    PPM_LOG_FN_EXIT((int_status));
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_DP_GetProgIDFromPPSCatalogItem
******************************************************************************/
/*!
*  \brief         Fetch program id from cache DB, matching PPS content uri and
*                 event referance.
*
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    prog_id - prog id from cache DB, fetched by matching PPS uri.

*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_GetProgIDFromPPSCatalogItem(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                       *prog_id)
{
    PPM_INT_STATUS      int_status = PPM_INT_STATUS_OK;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    UBYTE               filter_stmt[PPM_FILTER_STR_QUERY_SZ] = { 0 };
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id = INITIALIZE_EMD_PLANNER_PROP;
    DVB_EVENT_REF       event_ref = { 0 };
    DBP_CONTENT_PROPERTY        ppvr_property[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    uint8_t uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_DP_GetProgIDFromPPSCatalogItem"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_property[0];
        filter_content_element.num_of_properties = 0;

        /* copy uri */
        memcpy(uri, &(json[catalog_item->uri.start_index]), catalog_item->uri.length);

        /* Get DVB event referance */
        status =
            JSON_PARSE_GetEventReference(json, catalog_item, &event_ref);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            PPM_LOG_ERROR(("Failed to get event referance from PPS Catalog Item"));
            break;
        }

        DBP_UPDATE_CHAR_CONTENT_PROP(filter_content_element.content_property,
                                     EMD_PLANNER_PROP_CONTENT_URI, uri,
                                     catalog_item->uri.length, filter_content_element.num_of_properties);

        DBP_UPDATE_PRIV_CONTENT_PROP(filter_content_element.content_property,
                                     EMD_PLANNER_PROP_EVENT_REF,
                                     &event_ref, sizeof(DVB_EVENT_REF),
                                     filter_content_element.num_of_properties);

        DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER,
                                &filter_content_element,
                                (UBYTE *)SQL_EQUALS,
                                                   (UBYTE *)SQL_OR,
                                                   &filter_stmt[0]);

        content_request.filter_str = &filter_stmt[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = (ULONG *)prog_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            PPM_LOG_ERROR(("Failed to fetch prog_id"));
            break;
        }

        int_status = PPM_INT_STATUS_OK;
    } while (false);

    PPM_LOG_INFO(("uri = [%s], prog_id = [%d], int_status = [%d]",
                  uri, *prog_id, int_status));

    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_DP_UTIL_GetPVRCIFromPPSCatalogItem
******************************************************************************/
/*!
*  \brief         Fetch PVR content identifier from PPS catalog item.
*
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    content_identifier - content identifier from cache DB,
*                                      fetched by matching PPS uri.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_GetPVRCIFromPPSCatalogItem(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;
    uint8_t uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_DP_UTIL_GetPVRCIFromPPSCatalogItem"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* copy uri */
        memcpy(uri, &(json[catalog_item->uri.start_index]), catalog_item->uri.length);

        int_status = PPM_DP_GetProgIDFromPPSUri(uri, &prog_id);

        if (OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to fetch prog_id for PPS uri = [%s]", uri));
            break;
        }

        /* Create content identifier */
        int_status =
            PPM_DP_UTIL_CreatePPS_PVRCI(uri, prog_id, content_identifier);

    } while (false);

    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_DP_UTIL_GetPPSContentIdentifier
******************************************************************************/
/*!
*  \brief         Create PVR content identifier from PPS catalog item.
*
*  \param[in]     uri - uri received from PPS catalog item.
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - program id.
*  \param[out]    content_identifier - content identifier that is created by
*                                      assigning INVALID program id and uri from
*                                      PPS catalog item.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_GetPPSContentIdentifier(
                                uint8_t                        *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    bool isCatalogItemValid = true;

    PPM_DECLARE_FUNCTION(("PPM_DP_UTIL_GetPPSContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    if (json_body == NULL || catalog_item == NULL)
    {
        isCatalogItemValid = false;
    }

    if ((prog_id != DBP_INVALID_PROGRAM_ID) && !isCatalogItemValid)
    {
        /* Catalog item is invald, but program id is valid, fetch from cache DB
           and create content identifier */
        int_status = PPM_DP_GetPVRContentIdentifier(prog_id, content_identifier);
    }
    else if (isCatalogItemValid)
    {
        /* use uri from catalog item to create content identifier */
        memcpy(uri, &(json_body[catalog_item->uri.start_index]), catalog_item->uri.length);

        int_status =
            PPM_DP_UTIL_CreatePPS_PVRCI(uri, prog_id, content_identifier);
    }
    else
    {
        /* Catalog item is invalid and prog_id is also invalid,
           cannot create CI in this case */
        PPM_LOG_ERROR(("Both prog_id and catalog_item ate invalid"));
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
/* \brief Get program id given the PPS notification handle */
PPM_INT_STATUS PPM_DP_UTIL_GetProgramIDFromNH(
                                uint8_t                         *notification_handle,
                                uint32_t                        *prog_id)
{
    DBP_CDVR_NH_TB_PROPERTY ip_element_property = {DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY, {0}};
    DBP_CDVR_NH_TB_PROPERTY out_element_property = {DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID, {0}};
    DBP_CDVR_NH_TB_ELEMENT  db_element = {0, NULL};
    PPM_INT_STATUS          int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t                key = 0;

    PPM_DECLARE_FUNCTION(("PPM_DP_UTIL_GetProgramIDFromNH"));
    PPM_LOG_FN_ENTRY();

    key = MDM_UtilsGetHash((const char*)notification_handle);

    ip_element_property.property_value.integer_value = key;

    db_element.element_property = &out_element_property;
    db_element.num_of_properties++;

    /* Look up Notification DB and get prog id */
    if (SYSTEM_STATUS_IS_OK(DBP_CDVR_NH_TB_GetElement(&ip_element_property, &db_element)))
    {
        *prog_id = out_element_property.property_value.integer_value;

        PPM_LOG_INFO(("Found prog_id = [%d] for NH = [%s] ",
                      *prog_id, notification_handle));
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

