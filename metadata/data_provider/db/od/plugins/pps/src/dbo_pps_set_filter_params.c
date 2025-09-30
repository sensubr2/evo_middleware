/*****************************************************************************
*  Copyright (c) 2015  : CISCO Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dbo_pps_set_filter_params.c
*  Author              : Dilip K
*  Creation Date       : 20/01/2015
*
*  Description         : Implementation of PPPS Filter setting functions.
*
******************************************************************************/
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "sqlite3.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "dp_api.h"

#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_pps_task.h"
#include "dbo_cfg.h"
#include "dbo_pps_log.h"
#include "ppsc_api.h"
#include "dbo_pps_search.h"

/**
 * local defines
 */
/* Max number of initial query parameters set with PPSC.
 * This needs to be changed in case new query parameters introduced */
#define DBO_PPS_NUM_INITIAL_REQ_PARAMS          9

/* Max number of paged query parameters set with PPSC.
 * This needs to be changed in case new query parameters introduced */
#define DBO_PPS_NUM_PAGED_REQ_PARAMS            3
/* Max number of sort parameter level supported by PPSC */
#define DBO_PPS_MAX_SORT_LEVEL_SUPPORTED        1

#define DBO_PPS_INVALID_REQUEST_COUNT           0  /* Invalid value of PPS request count. */
#define DBO_PPS_INITIAL_REQUEST_OFFSET          0  /* Offset value of initial PPS request. */


#define DBO_PPS_NUM_CATALOG_ITEM_REQ_PARAMS        4  /* Max number of catalog item request parameters set with PPSC. */
#define DBO_PPS_NUM_CATALOG_ITEM_REQ_IDENTIFIERS   1  /* Max number of catalog item request identifiers set with PPSC. */

#define IS_BIT_SET(a, b)                        ((a & b) == b)
#define IS_FILTER_SET(high_mask, low_mask, filter)   (\
                        ((FILTER_MASK(high_mask, low_mask) & filter) == filter) \
                     )
/*
* Group6 content properties :
* synopsis
* videoFormat
* aspectRatio
* longSynopsis
* audioType
* userNibbles
* channel
* productionYear
* eventId
* adult
* isCatchUp
* audioLanguages
* Id
* instanceId
* parentalRating
* genres
* title
* seriesId
*/
#define DBO_PPS_PSET_GROUP6                           "Group6"                     /* CMDC PSET Group for PPSC request. */
#define DBO_PPS_PSET_SERVICE_GROUP1                   "ServiceGroup1"                     /* CMDC PSET Group for PPSC request. */
#define DBO_PPS_NUM_PPSC_CONTENT_IDENTIFIERS           2                           /* Maximum number of PPSC content identifiers to be set with PPSC. */
#define DBO_PPS_NUM_DVB_EVENT_REF_CONTENT_ID_FORMAT    "dvb://%04X.%04X.%04X;%04X" /* Sprintf format string for DVB event reference based content id. */

/**
 * Static functions
 */
static SYSTEM_STATUS DBO_PPS_MapEventStatus(ULONG event_status_mask, PPSC_API_CATALOG_ITEM_STATE *catalog_item_state);

static SYSTEM_STATUS DBO_PPS_MapGSABookingInfoFromDVRFilter(DVR_FILTER                  *dvr_filter,
                                                            PPSC_API_CATALOG_ITEM_TYPE  *catalog_item_type,
                                                            PPSC_API_CATALOG_ITEM_STATE *catalog_item_state
                                                            );

static SYSTEM_STATUS DBO_PPS_MapDVRFilters(
                                            DVR_FILTER_LIST             *dvr_filter_list,
                                            PPSC_API_CATALOG_ITEM_TYPE  *catalog_item_type,
                                            PPSC_API_CATALOG_ITEM_STATE *catalog_item_state
                                          );

static SYSTEM_STATUS DBO_PPS_MapSortCriteria(
                                              GSA_SORT_CRITERION                    *gsa_sort_info,
                                              PPSC_API_LIST_SORT_CRITERIA           *ppsc_sort_criteria
                                            );

static SYSTEM_STATUS DBO_PPS_SetQueryPlannerFilterSortParams(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        GSA_SORT_CRITERIA_LIST      *gsa_sort_criteria,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        );

static SYSTEM_STATUS DBO_PPS_SetCatalogItemRequestFilterParams(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        );

static SYSTEM_STATUS DBO_PPS_CheckForValidLinearLocator(GLOBAL_SEARCH_FILTER   *gs_filter);

static SYSTEM_STATUS DBO_PPS_CheckForValidPVRLocator(GLOBAL_SEARCH_FILTER   *gs_filter);

static SYSTEM_STATUS DBO_PPS_SetScheduleInstance(uint8_t                           *content_id,
                                                 uint8_t                           *instance_id,
                                                 PPSC_API_CONTENT_IDENTIFIER_LIST  *p_cid_list,
                                                 uint32_t                          *p_num_cids);

static SYSTEM_STATUS DBO_PPS_UpdatePPSCContentIdentifierList(GLOBAL_SEARCH_FILTER              *gs_filter,
                                                             PPSC_API_CONTENT_IDENTIFIER_LIST  *p_cid_list);

/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_PPS_MapEventStatus
 *  Description   : This function will map event status of GSA filter into corresponding 
                    PPS client filter state
 *  Parameters    : [in]event_status_mask - event status mask from GSA filter
 *                  [out]catalog_item_state - corresponding PPS client equivalent
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if mapping is succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/ 
static SYSTEM_STATUS DBO_PPS_MapEventStatus(ULONG event_status_mask, PPSC_API_CATALOG_ITEM_STATE *catalog_item_state)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_LOG_INFO3(("MapEventStatus: [Entry] event_status_mask[%lu]" ,event_status_mask));

    if (IS_BIT_SET(event_status_mask, EVENT_STATUS_BOOKED_FOR_RECORDING_MASK))
    {
        *catalog_item_state |= PPSC_API_CATALOG_ITEM_STATE_BOOKED;
    }

    if (IS_BIT_SET(event_status_mask, EVENT_STATUS_RECORDING_IN_PROGRESS_MASK))
    {
        *catalog_item_state |= PPSC_API_CATALOG_ITEM_STATE_RECORDING;
    }

    if (IS_BIT_SET(event_status_mask, EVENT_STATUS_RECORDED_MASK))
    {
        *catalog_item_state |= PPSC_API_CATALOG_ITEM_STATE_RECORDED;
    }

    if (IS_BIT_SET(event_status_mask, EVENT_STATUS_FAILED_RECORDING_MASK))
    {
        *catalog_item_state |= PPSC_API_CATALOG_ITEM_STATE_FAILED;
    }

    DBO_PPS_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_MapGSABookingInfoFromDVRFilter
 *  Description   : This function maps dvr filter of GSA filters into 
                    corresponding PPSC state and type filter
 *  Parameters    : [in]dvr_filter - DVR GSA filter
 *                  [out]catalog_item_type - corresponding PPS client equivalent type
 *                  [out]catalog_item_state - corresponding PPS client equivalent state
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if mapping is succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/ 
static SYSTEM_STATUS DBO_PPS_MapGSABookingInfoFromDVRFilter(DVR_FILTER                  *dvr_filter,
                                                            PPSC_API_CATALOG_ITEM_TYPE  *catalog_item_type,
                                                            PPSC_API_CATALOG_ITEM_STATE *catalog_item_state)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SHORT num_of_masks = 0;
    ULONG event_status_mask = 0;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_LOG_INFO3(("booking type[%lu], event_status_mask[%u]" \
                                           "num_of_masks [%d]", dvr_filter->booking_type,
                                                                dvr_filter->event_status_mask,
                                                                dvr_filter->nb_event_status_masks));

    num_of_masks = dvr_filter->nb_event_status_masks;
    event_status_mask = dvr_filter->event_status_mask;

    switch (dvr_filter->booking_type)
    {
        case CONTENT_BOOKING_TYPE_EXPLICIT:
        case CONTENT_BOOKING_TYPE_SINGLE_TBR:
        case CONTENT_BOOKING_TYPE_RECURRING_TBR:
        case CONTENT_BOOKING_TYPE_REMOTE_RECORD:
        case CONTENT_BOOKING_TYPE_SERIES_LINKED:
            *catalog_item_type = PPSC_API_CATALOG_ITEM_TYPE_LINEAR_RECORDING;
            break;

        case CONTENT_BOOKING_TYPE_REMINDER:
        case CONTENT_BOOKING_TYPE_REMOTE_REMINDER:
            *catalog_item_type = PPSC_API_CATALOG_ITEM_TYPE_REMINDER;
            break;

        default:
            status = DP_API_STATUS_NOT_OK;
            break;
    }

    if ((DP_API_STATUS_OK == status) && (dvr_filter->nb_event_status_masks))
    {
        status = DBO_PPS_MapEventStatus(event_status_mask, catalog_item_state);
    }

    DBO_PPS_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_MapDVRFilters
 *  Description   : This function will map dvr filters of GSA filter into corresponding 
                    PPS client filter state and type
 *  Parameters    : [in]dvr_filter - DVR GSA filter
 *                  [out]catalog_item_type - corresponding PPS client equivalent type
 *                  [out]catalog_item_state - corresponding PPS client equivalent state
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if mapping is succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/ 
static SYSTEM_STATUS DBO_PPS_MapDVRFilters(
                                            DVR_FILTER_LIST             *dvr_filter_list,
                                            PPSC_API_CATALOG_ITEM_TYPE  *catalog_item_type,
                                            PPSC_API_CATALOG_ITEM_STATE *catalog_item_state
                                          )
{
    SYSTEM_STATUS       ret_status = DP_API_STATUS_OK;
    USHORT              count = 0;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    while ((count < dvr_filter_list->num_of_filters) && (DP_API_STATUS_OK == ret_status))
    {
        ret_status = DBO_PPS_MapGSABookingInfoFromDVRFilter(&(dvr_filter_list->dvr_filters[count]), catalog_item_type, catalog_item_state);
        count++;
    }

    /* Update catalog item types with PPS plugin supported catalog items */
    if (*catalog_item_type > PPSC_API_CATALOG_ITEM_TYPE_START)
    {
        (*catalog_item_type) &= DBO_PLUGIN_GET_PPS_CATALOG_ITEM_TYPES();
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_MapSortCriteria
 *  Description   : This function will map GSA sort info into corresponding 
                    PPS client sort criteria
 *  Parameters    : [in]gsa_sort_info - GSA sort
 *                  [out]ppsc_sort_criteria - corresponding PPS client equivalent sort type
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if mapping is succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/ 
static SYSTEM_STATUS DBO_PPS_MapSortCriteria(
                                      GSA_SORT_CRITERION                    *gsa_sort_info,
                                      PPSC_API_LIST_SORT_CRITERIA           *ppsc_sort_criteria
                                      )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    PPSC_API_LIST_SORT_TYPE     sort_type = PPSC_API_LIST_SORT_TYPE_START;
    PPSC_API_LIST_SORT_ORDER    sort_order = PPSC_API_LIST_SORT_ORDER_START;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    switch (gsa_sort_info->field_type)
    {
        case GSA_RESULT_SORT_FIELD_START_TIME:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_START_TIME;
            break;
        }

        case GSA_RESULT_SORT_FIELD_SORT_NAME:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_TITLE;
            break;
        }

        case GSA_RESULT_SORT_FIELD_EXPIRATION_TIME:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_EXPIRATION_TIME;
            break;
        }

        case GSA_RESULT_SORT_FIELD_GENRE:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_GENRE;
            break;
        }

        case GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_LOGICAL_CHANNEL_NUMBER;
            break;
        }

        default:
        {
            sort_type = PPSC_API_LIST_SORT_TYPE_START;
            DBO_PPS_LOG_ERROR(("Invalid / Unhandled sort_type requested , "
                                "sort_type = %d", gsa_sort_info->field_type));
            break;
        }
    }

    DBO_PPS_LOG_INFO1(("GSA sort_type = %d, PPSC sort_type = %d",
                        gsa_sort_info->field_type, sort_type));

    switch (gsa_sort_info->order_type)
    {
        case GSA_SORT_ORDER_ASCENDING:
        {
            sort_order = PPSC_API_LIST_SORT_ORDER_ASCENDING;
            break;
        }

        case GSA_SORT_ORDER_DESCENDING:
        {
            sort_order = PPSC_API_LIST_SORT_ORDER_DESCENDING;
            break;
        }

        default:
        {
            sort_order = PPSC_API_LIST_SORT_ORDER_START;
            DBO_PPS_LOG_ERROR(("Invalid sort_order specified, "
                                "order_type = %d, sort_type = %d",
                                gsa_sort_info->order_type,
                                gsa_sort_info->field_type));
            break;
        }
    }

    DBO_PPS_LOG_INFO1(("GSA order_type = %d, PPS sort_direction = %d",
                        gsa_sort_info->order_type, sort_order));

    if ((PPSC_API_LIST_SORT_TYPE_START != sort_type) &&
       (PPSC_API_LIST_SORT_ORDER_START != sort_order))
    {
        ppsc_sort_criteria->sort_type = sort_type;
        ppsc_sort_criteria->sort_order = sort_order;
        ret_status = DP_API_STATUS_OK;
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_GetInitialRequestCount
 *  Description   : This function will get request count to be used for initial.
 *                  request which rely on cache page size config and result 
 *                  window size filter.
 *
 *  Parameters    : [IN]filter - Reference to Global Search filter structure.
 *
 *  Changes       :
 *  Returns       : request_count.
 *
 ******************************************************************************/
uint32_t DBO_PPS_GetInitialRequestCount(GLOBAL_SEARCH_FILTER    *filter)
{
    uint32_t     request_count = 0;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (DBO_PLUGIN_GET_PPS_CACHE_PAGE_SIZE() > 0)
    {
        request_count = DBO_PLUGIN_GET_PPS_CACHE_PAGE_SIZE();
    }
    else if (filter->result_window_size > 0)
    {
        request_count = filter->result_window_size;
    }

    DBO_PPS_LOG_FN_EXIT(request_count);
    return request_count;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_SetQueryPlannerFilterSortParams
 *  Description   : This function will set PPS filter and sort parameters depending on 
 *                  filter masks set for each global search filter and sort param list
 *                  for PPSC Query Planner Items request.
 *
 *  Parameters    : [IN]filter - Reference to Global Search filter structure.
                    [IN]gsa_sort_criteria -  GSA sort parameter
 *                  [IN]pps_search_info - Reference to PPS search info
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if filters and sort is set to PPS successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filters and sort.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_SetQueryPlannerFilterSortParams(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        GSA_SORT_CRITERIA_LIST      *gsa_sort_criteria,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        )
{
    SYSTEM_STATUS                       ret_status = DP_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_PARAM              request_params[DBO_PPS_NUM_INITIAL_REQ_PARAMS];
    PPSC_API_CONTENT_IDENTIFIER         ppsc_content_ids[DBO_PPS_NUM_PPSC_CONTENT_IDENTIFIERS];
    PPSC_API_REQUEST_PARAMETERS         req_params;
    PPSC_API_QUERY_PLANNER_REQUEST      planner_req;
    PPSC_API_LIST_SORT_CRITERIA         ppsc_sort_criteria;
    PPSC_API_CONTENT_IDENTIFIER_LIST    cid_list;
    uint32_t                            cid_indx;
    PPSC_API_STATUS                     ppsc_status = PPSC_API_STATUS_NOT_OK;
    uint32_t                            num_req_params = 0;
    PPSC_API_CATALOG_ITEM_TYPE          catalog_item_type = PPSC_API_CATALOG_ITEM_TYPE_START;
    PPSC_API_CATALOG_ITEM_STATE         catalog_item_state = PPSC_API_CATALOG_ITEM_STATE_START;
    uint32_t                            request_count = 0;
    SYSTEM_STATUS                       sys_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle                 pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
     SYSTEMSTRING_Handle                channel_pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    do
    {
        cid_list.num_identifiers = 0;
        cid_list.identifier_list = (PPSC_API_CONTENT_IDENTIFIER *)(&ppsc_content_ids[0]);

        request_count = DBO_PPS_GetInitialRequestCount(filter);

        if (DBO_PPS_INVALID_REQUEST_COUNT == request_count)
        {
            DBO_PPS_LOG_FATAL(("Failed to get Request count"));
            break;
        }

        DBO_PPS_LOG_INFO3(("filter->low = 0x%08X, filter->high = 0x%08X",
                                                        filter->filter_mask_lo,
                                                        filter->filter_mask_hi));
        if (!IS_FILTER_SET(filter->filter_mask_hi,
                          filter->filter_mask_lo,
                          FILTER_MASK_DVR_FILTERS))
        {
            DBO_PPS_LOG_FATAL(("DVR_FILTERS is not set"));
            break;
        }

        if (IS_FILTER_SET(filter->filter_mask_hi,
                          filter->filter_mask_lo,
                          FILTER_MASK_CONTENT_LOCATOR_LIST))
        {
            ret_status = DBO_PPS_UpdatePPSCContentIdentifierList(filter, &cid_list);

            if (DP_API_STATUS_OK != ret_status)
            {
                DBO_PPS_LOG_ERROR(("Failed to set PPSC content ids status 0x%x", ret_status));
                break;
            }

            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID;
            request_params[num_req_params].param.content_id_list = &cid_list;
            num_req_params++;
        }

        ret_status = DBO_PPS_MapDVRFilters(&(filter->dvr_filter_list),
                                            &catalog_item_type,
                                            &catalog_item_state);

        if (DP_API_STATUS_OK != ret_status)
        {
            DBO_PPS_LOG_ERROR(("Failed to map DVR filters status 0x%x", ret_status));
            break;
        }

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE;
        request_params[num_req_params].param.catalog_item_type = catalog_item_type;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE;
        request_params[num_req_params].param.catalog_item_state = catalog_item_state;
        num_req_params++;

        memset(&req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));
        memset(&planner_req, 0x00, sizeof(PPSC_API_QUERY_PLANNER_REQUEST));

        req_params.request_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
        req_params.request.query_planner_request = (PPSC_API_QUERY_PLANNER_REQUEST *)&planner_req;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA;
        request_params[num_req_params].param.include_metadata = true;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL;
        request_params[num_req_params].param.query_item_total = true;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT;
        request_params[num_req_params].param.query_item_limit = request_count;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET;
        request_params[num_req_params].param.query_item_offset = DBO_PPS_INITIAL_REQUEST_OFFSET;
        num_req_params++;

        sys_status = SYSTEMSTRING_Create((const uint8_t *)DBO_PPS_PSET_GROUP6,
                                         strlen((char *)DBO_PPS_PSET_GROUP6),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(pset_str_hdl));

        if ((SYSTEMSTRING_STATUS_OK != sys_status) ||
            (SYSTEMSTRING_NULL_HANDLE == pset_str_hdl))
        {
            DBO_PPS_LOG_ERROR(("Failed to create Pset Sys string 0x%x", sys_status));
            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP;
        request_params[num_req_params].param.pset_string = pset_str_hdl;
        num_req_params++;

        sys_status = SYSTEMSTRING_Create((const uint8_t *)DBO_PPS_PSET_SERVICE_GROUP1,
                                         strlen((char *)DBO_PPS_PSET_SERVICE_GROUP1),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(channel_pset_str_hdl));

        if ((SYSTEMSTRING_STATUS_OK != sys_status) ||
            (SYSTEMSTRING_NULL_HANDLE == channel_pset_str_hdl))
        {
            DBO_PPS_LOG_ERROR(("Failed to create Channel Pset Sys string 0x%x", sys_status));
            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP;
        request_params[num_req_params].param.pset_channel_string = channel_pset_str_hdl;
        num_req_params++;

        memset(&ppsc_sort_criteria, 0x00, sizeof(PPSC_API_LIST_SORT_CRITERIA));

        if (gsa_sort_criteria->num_sort_criterion >= DBO_PPS_MAX_SORT_LEVEL_SUPPORTED)
        {
            if (DP_API_STATUS_OK == DBO_PPS_MapSortCriteria(gsa_sort_criteria->criteria,
                                                                &ppsc_sort_criteria))
            {
                planner_req.query.initial.sort_param.num_sort_criterias = 1;
            }
        }

        planner_req.query_mode = PPSC_API_QUERY_PLANNER_MODE_INITIAL;
        planner_req.query.initial.sort_param.sort_criterias = &ppsc_sort_criteria;
        planner_req.query.initial.query_params = (PPSC_API_REQUEST_PARAM *)&request_params;
        planner_req.query.initial.num_query_params = num_req_params;

        ppsc_status = PPSC_API_SetRequestParameters(pps_search_info->pps_request_handle,
                                                    &req_params);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            DBO_PPS_LOG_ERROR(("Failed to set request params 0x%x", ppsc_status));
            ret_status = DP_API_STATUS_NOT_OK;
        }

    } while(FALSE);

    for (cid_indx = 0;cid_indx < cid_list.num_identifiers;cid_indx++)
    {
        if ((SYSTEMLOCATOR_NULL_HANDLE != cid_list.identifier_list[cid_indx].identifier.locator) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != cid_list.identifier_list[cid_indx].identifier.locator))
        {
            (void)SYSTEMLOCATOR_Delete(cid_list.identifier_list[cid_indx].identifier.locator);
            cid_list.identifier_list[cid_indx].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
        }
    }

    if (SYSTEMSTRING_NULL_HANDLE != pset_str_hdl)
    {
        SYSTEMSTRING_Destroy(pset_str_hdl);
        pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }
    if (SYSTEMSTRING_NULL_HANDLE != channel_pset_str_hdl)
    {
        SYSTEMSTRING_Destroy(channel_pset_str_hdl);
        channel_pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_SetCatalogItemRequestFilterParams
 *  Description   : This function will set PPS filter based on global search
 *                  Locator filter for PPSC personal Catalog Item request.
 *
 *  Parameters    : [IN]filter - Reference to Global Search filter structure.
 *                  [IN]pps_search_info - Reference to PPS search info
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if filters and sort is set to PPS successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filters and sort.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_SetCatalogItemRequestFilterParams(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        )
{
    PPSC_API_REQUEST_PARAM                  request_params[DBO_PPS_NUM_CATALOG_ITEM_REQ_PARAMS];
    PPSC_API_REQUEST_PARAMETERS             req_params;
    PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST  catalog_item_req;
    PPSC_API_CONTENT_IDENTIFIER             ppsc_identifier;
    PPSC_API_CONTENT_IDENTIFIER_LIST        identifier_list;
    PPSC_API_STATUS                         ppsc_status = PPSC_API_STATUS_NOT_OK;
    uint32_t                                num_req_params = 0;
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                           sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMSTRING_Handle                     pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle                     pset_channel_str_hdl = SYSTEMSTRING_NULL_HANDLE;


    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_LOG_INFO3(("filter->low = 0x%08X, filter->high = 0x%08X",
                                                    filter->filter_mask_lo,
                                                    filter->filter_mask_hi));

    memset(&req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));
    memset(&catalog_item_req, 0x00, sizeof(PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST));

    identifier_list.identifier_list = &ppsc_identifier;
    identifier_list.num_identifiers = 0;

    ret_status = DBO_PPS_UpdatePPSCContentIdentifierList(filter, &identifier_list);

    if ((DP_API_STATUS_OK == ret_status) &&
        (DBO_PPS_NUM_CATALOG_ITEM_REQ_IDENTIFIERS == identifier_list.num_identifiers))
    {
        request_params[num_req_params].param.content_id_list = &identifier_list;
        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA;
        request_params[num_req_params].param.include_metadata = true;
        num_req_params++;

        sys_status = SYSTEMSTRING_Create((const uint8_t *)DBO_PPS_PSET_GROUP6,
                                         strlen((char *)DBO_PPS_PSET_GROUP6),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(pset_str_hdl));

        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != pset_str_hdl))
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP;
            request_params[num_req_params].param.pset_string = pset_str_hdl;
            num_req_params++;
        }

        sys_status = SYSTEMSTRING_Create((const uint8_t *)DBO_PPS_PSET_SERVICE_GROUP1,
                                         strlen((char *)DBO_PPS_PSET_SERVICE_GROUP1),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(pset_channel_str_hdl));

        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != pset_channel_str_hdl))
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP;
            request_params[num_req_params].param.pset_channel_string = pset_channel_str_hdl;
            num_req_params++;
        }

        catalog_item_req.num_item_params = num_req_params;
        catalog_item_req.catalog_item_params = &request_params[0];

        req_params.request.personal_catalog_item_request = &catalog_item_req;
        req_params.request_type = PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM;

        ppsc_status = PPSC_API_SetRequestParameters(pps_search_info->pps_request_handle,
                                                    &req_params);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            DBO_PPS_LOG_ERROR(("Failed to set parameters status 0x%x", ppsc_status));
            ret_status = DP_API_STATUS_NOT_OK;
        }
        (void)SYSTEMLOCATOR_Delete(ppsc_identifier.identifier.locator);
        ppsc_identifier.identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
    }

    if (SYSTEMSTRING_NULL_HANDLE != pset_str_hdl)
    {
        SYSTEMSTRING_Destroy(pset_str_hdl);
        pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    if (SYSTEMSTRING_NULL_HANDLE != pset_channel_str_hdl)
    {
        SYSTEMSTRING_Destroy(pset_channel_str_hdl);
        pset_channel_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_SetFilterSortParameters
 *  Description   : This function will set PPS filter and sort parameters depending on 
 *                  filter masks set for each global search filter and sort param list.
 *
 *  Parameters    : [IN]filter - Reference to Global Search filter structure.
                    [IN]gsa_sort_criteria -  GSA sort parameter
 *                  [IN]pps_search_info - Reference to PPS search info
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if filters and sort is set to PPS successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filters and sort.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_SetFilterSortParameters(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        GSA_SORT_CRITERIA_LIST      *gsa_sort_criteria,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        )
{
    SYSTEM_STATUS    ret_status = DP_API_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM == pps_search_info->request_type)
    {
        ret_status = DBO_PPS_SetCatalogItemRequestFilterParams(filter,
                                                               pps_search_info);
    }
    else if (PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS == pps_search_info->request_type)
    {

        ret_status = DBO_PPS_SetQueryPlannerFilterSortParams(filter,
                                                             gsa_sort_criteria,
                                                             pps_search_info);
    }
    else
    {
        DBO_PPS_LOG_ERROR(("Invalid request type %lu",pps_search_info->request_type));
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_SetPagedFilterParameters
 *  Description   : This function will set PPS Page URL filter for paged query
 *                  planner item request with 
 *
 *  Parameters    : [IN]pps_request_handle - Handle of PPS request.
 *                  [IN]pagination_params - Parameters for pagination.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the filters are set successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filters.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_SetPagedFilterParameters(PPSC_API_REQUEST_HANDLE  pps_request_handle,
                                               DBO_PPS_PAGINATION_PARAMS  *pagination_params)
{
    PPSC_API_REQUEST_PARAM          request_params[DBO_PPS_NUM_PAGED_REQ_PARAMS];
    SYSTEM_STATUS                   ret_status = DP_API_STATUS_NOT_OK;
    PPSC_API_STATUS                 ppsc_status = PPSC_API_STATUS_NOT_OK;
    uint32_t                        num_req_params = 0;
    PPSC_API_REQUEST_PARAMETERS     req_params;
    PPSC_API_QUERY_PLANNER_REQUEST  planner_req;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    memset(&req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));
    memset(&planner_req, 0x00, sizeof(PPSC_API_QUERY_PLANNER_REQUEST));

    /* Set page URL for either new page URL or resetting previous Page URL param. */
    request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL;
    request_params[num_req_params].param.query_item_page_url = pagination_params->page_url;
    num_req_params++;

    if (pagination_params->count > 0)
    {
        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT;
        request_params[num_req_params].param.query_item_limit = pagination_params->count;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET;
        request_params[num_req_params].param.query_item_offset = pagination_params->expected_result_indx;
        num_req_params++;
    }

    planner_req.query_mode = PPSC_API_QUERY_PLANNER_MODE_PAGED;
    planner_req.query.paged.query_params = request_params;
    planner_req.query.paged.num_query_params = num_req_params;

    req_params.request_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
    req_params.request.query_planner_request = (PPSC_API_QUERY_PLANNER_REQUEST *)&planner_req;

    ppsc_status = PPSC_API_SetRequestParameters(pps_request_handle,
                                                &req_params);

    if (PPSC_API_STATUS_OK == ppsc_status)
    {
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_PPS_LOG_ERROR(("Failed to set paged params status 0x%x",ppsc_status));
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_UpdatePPSCRequestType
 *  Description   : This function will update PPSC request type based on provided
 *                  global search filters.
 *
 *  Parameters    : [IN]filter - Reference to Global Search filter structure.
 *                  [OUT]p_pps_req_type - Reference to PPSC request type.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the request type is updated.
 *                  DP_API_STATUS_NOT_OK - if failed to update request type.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_UpdatePPSCRequestType(GLOBAL_SEARCH_FILTER   *gs_filter,
                                            PPSC_API_REQUEST_TYPE  *p_pps_req_type)
{
    PPSC_API_REQUEST_TYPE       ppsc_req_type = PPSC_API_REQUEST_TYPE_START;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    PPSC_API_CATALOG_ITEM_TYPE  catalog_item_type = PPSC_API_CATALOG_ITEM_TYPE_START;
    PPSC_API_CATALOG_ITEM_STATE catalog_item_state = PPSC_API_CATALOG_ITEM_STATE_START;
    USHORT                      count = 0;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    /* Check for Content locator list filter */
    if (IS_FILTER_SET(gs_filter->filter_mask_hi,
                      gs_filter->filter_mask_lo,
                      FILTER_MASK_CONTENT_LOCATOR_LIST))
    {
        /* Check if any valid PVR locator of PPS is present. */
        ret_status = DBO_PPS_CheckForValidPVRLocator(gs_filter);

        if (DP_API_STATUS_OK == ret_status)
        {
            ppsc_req_type = PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM;
        }
    }

    /* If request type is not personal catalog item. */
    if (DP_API_STATUS_OK != ret_status)
    {
        /* Check if any valid Linear locator is available. */
        if (IS_FILTER_SET(gs_filter->filter_mask_hi,
                          gs_filter->filter_mask_lo,
                          FILTER_MASK_DVR_FILTERS))
        {
            ret_status = DP_API_STATUS_OK;

            if (IS_FILTER_SET(gs_filter->filter_mask_hi,
                              gs_filter->filter_mask_lo,
                              FILTER_MASK_CONTENT_LOCATOR_LIST))
            {
                /* Check if any valid Linear locator is available. */
                ret_status = DBO_PPS_CheckForValidLinearLocator(gs_filter);
            }

            if (DP_API_STATUS_OK == ret_status)
            {
                while (count < gs_filter->dvr_filter_list.num_of_filters)
                {
                    DBO_PPS_MapGSABookingInfoFromDVRFilter(&(gs_filter->dvr_filter_list.dvr_filters[count]),
                                                           &catalog_item_type,
                                                           &catalog_item_state);
                    count++;
                }
                DBO_PPS_LOG_INFO3(("catalog_item_type %lu",catalog_item_type));

                /* Check for PPS plugin supported catalog item types for Query planner items
                   request type.
                   If provided item types are invalid, search will be aborted. */
                if ((catalog_item_type > PPSC_API_CATALOG_ITEM_TYPE_START) &&
                    (catalog_item_type & DBO_PLUGIN_GET_PPS_CATALOG_ITEM_TYPES()))
                {
                    ppsc_req_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
                }
            }
        }
    }

    DBO_PPS_LOG_INFO3(("ppsc_req_type %lu",ppsc_req_type));

    (*p_pps_req_type) = ppsc_req_type;

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_CheckForValidPVRLocator
 *  Description   : This function will check for valid PVR locator either of
 *                  PPS content source from provided lcoator list.
 *  Parameters    : [in]gs_filter - Global search filters information
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to valid PVR locator.
 *                  DP_API_STATUS_NOT_OK - failed to valid PVR locator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_CheckForValidPVRLocator(GLOBAL_SEARCH_FILTER   *gs_filter)
{
    ULONG                       loc_indx = 0;
    CU_CONTENT_SOURCE           loc_source = CU_CONTENT_SOURCE_INVALID;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    STATUS                      cu_status = NOT_OK;
    CU_CONTENT_TYPE             content_type = CU_CONTENT_TYPE_INVALID;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((gs_filter->no_of_loc) &&
        (NULL != gs_filter->locator))
    {
        for (loc_indx = 0;loc_indx < gs_filter->no_of_loc;loc_indx++)
        {
            content_type = CU_CONTENT_TYPE_INVALID;

            cu_status = CU_GetContentType((UBYTE *)&(gs_filter->locator[loc_indx].content_identifier[0]),
                                          &content_type);

            if ((OK == cu_status) &&
                ((CU_CONTENT_TYPE_PVR == content_type) ||
                 (CU_CONTENT_TYPE_GROUP == content_type)))
            {
                loc_source = CU_CONTENT_SOURCE_INVALID;

                cu_status = CU_GetContentSource((UBYTE *)&(gs_filter->locator[loc_indx].content_identifier[0]),
                                                &loc_source);

                /* validate locator's content source(should be PPS)
                   for Personal catalog item request type */
                if ((OK == cu_status) &&
                    (CU_CONTENT_SOURCE_PPS == loc_source))
                {
                    ret_status = DP_API_STATUS_OK;
                    break;
                }
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_CheckForValidLinearLocator
 *  Description   : This function will check for valid linear locator either of
 *                  LOCAL or CMDC content source from provided lcoator list.
 *  Parameters    : [in]gs_filter - Global search filters information
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to valid linear locator.
 *                  DP_API_STATUS_NOT_OK - failed to valid linear locator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_CheckForValidLinearLocator(GLOBAL_SEARCH_FILTER   *gs_filter)
{
    ULONG                       loc_indx = 0;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    STATUS                      cu_status = NOT_OK;
    CU_CONTENT_TYPE             content_type = CU_CONTENT_TYPE_INVALID;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((gs_filter->no_of_loc) &&
        (NULL != gs_filter->locator))
    {
        for (loc_indx = 0;loc_indx < gs_filter->no_of_loc;loc_indx++)
        {
            content_type = CU_CONTENT_TYPE_INVALID;

            cu_status = CU_GetContentType((UBYTE *)&gs_filter->locator[loc_indx].content_identifier[0],
                                          &content_type);

            if ((OK == cu_status) &&
                (CU_CONTENT_TYPE_LINEAR == content_type))
            {
                ret_status = DP_API_STATUS_OK;
                break;
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_SetScheduleInstance
 *  Description   : This function will set both content id and instance id
 *                  identifiers (schedule instance)into identifier list.
 *  Parameters    : [in]content_id - Content id of schedule instance
 *                  [in]instance_id - Instance id of schedule instance
 *                  [out]p_cid_list - Reference to Content identifier list
 *                  [out]p_num_cids - Reference to Number of Content identifiers
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to set schedule instance.
 *                  DP_API_STATUS_NOT_OK - failed to set schedule instance.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_SetScheduleInstance(uint8_t                           *content_id,
                                                 uint8_t                           *instance_id,
                                                 PPSC_API_CONTENT_IDENTIFIER_LIST  *p_cid_list,
                                                 uint32_t                          *p_num_cids)
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle        content_id_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle        instance_id_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    ULONG                       cid_indx = 0;
    SYSTEM_STATUS               sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    cid_indx = *p_num_cids;

    if (NULL != content_id)
    {
        if (SYSTEMLOCATOR_STATUS_OK != (sys_status = SYSTEMLOCATOR_CreateEmpty(
                                                                    SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                                    SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                                    &content_id_loc_hdl)))
        {
            DBO_PPS_LOG_ERROR(("Failed to create sys locator status 0x%x", sys_status));
        }
        else if ((SYSTEMLOCATOR_NULL_HANDLE == content_id_loc_hdl) ||
                 (SYSTEMLOCATOR_ILLEGAL_HANDLE == content_id_loc_hdl))
        {
            DBO_PPS_LOG_ERROR(("Invalid sys_loc_hdl 0x%x", content_id_loc_hdl));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != (sys_status = SYSTEMLOCATOR_SetStringProperty(
                                                                     content_id_loc_hdl,
                                                                     SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                     content_id)))
        {
            DBO_PPS_LOG_ERROR(("Failed to set sys loc property status 0x%x", sys_status));
        }
        else
        {
            p_cid_list->identifier_list[cid_indx].identifier.locator = content_id_loc_hdl;
            p_cid_list->identifier_list[cid_indx].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_CONTENT_ID;
            cid_indx++;
            ret_status = DP_API_STATUS_OK;
        }

        /* Create Instance id system locator only if instance id string is present.
           For Local linear event, instance id will not be available. */
        if ((DP_API_STATUS_OK == ret_status) &&
            (NULL != instance_id))
        {
            ret_status = DP_API_STATUS_NOT_OK;

            if (SYSTEMLOCATOR_STATUS_OK != (sys_status = SYSTEMLOCATOR_CreateEmpty(
                                                                        SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                                        SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                                        &instance_id_loc_hdl)))
            {
                DBO_PPS_LOG_ERROR(("Failed to create sys locator status 0x%x", sys_status));
            }
            else if ((SYSTEMLOCATOR_NULL_HANDLE == instance_id_loc_hdl) ||
                     (SYSTEMLOCATOR_ILLEGAL_HANDLE == instance_id_loc_hdl))
            {
                DBO_PPS_LOG_ERROR(("Invalid sys_loc_hdl 0x%x", instance_id_loc_hdl));
            }
            else if (SYSTEMLOCATOR_STATUS_OK != (sys_status = SYSTEMLOCATOR_SetStringProperty(
                                                                         instance_id_loc_hdl,
                                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                         instance_id)))
            {
                DBO_PPS_LOG_ERROR(("Failed to set sys loc property status 0x%x", sys_status));
            }
            else
            {
                p_cid_list->identifier_list[cid_indx].identifier.locator = instance_id_loc_hdl;
                p_cid_list->identifier_list[cid_indx].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_INSTANCE_ID;
                cid_indx++;
                ret_status = DP_API_STATUS_OK;
            }
        }
    }

    *p_num_cids = cid_indx;

    if (DP_API_STATUS_OK != ret_status)
    {
        if ((SYSTEMLOCATOR_NULL_HANDLE != content_id_loc_hdl) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != content_id_loc_hdl))
        {
            (void)SYSTEMLOCATOR_Delete(content_id_loc_hdl);
            content_id_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
        }

        if ((SYSTEMLOCATOR_NULL_HANDLE != instance_id_loc_hdl) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != instance_id_loc_hdl))
        {
            (void)SYSTEMLOCATOR_Delete(instance_id_loc_hdl);
            instance_id_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_UpdatePPSCContentIdentifierList
 *  Description   : This function will set PPSC content identifiers list with 
 *                  identifiers depending on Locator list filter.
 *  Parameters    : [in]gs_filter - Global search filters information
 *                  [in]instance_id - Instance id of schedule instance
 *                  [out]p_cid_list - Reference to Content identifier list
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to update content id list.
 *                  DP_API_STATUS_NOT_OK - failed to update content id list.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_PPS_UpdatePPSCContentIdentifierList(GLOBAL_SEARCH_FILTER              *gs_filter,
                                                             PPSC_API_CONTENT_IDENTIFIER_LIST  *p_cid_list)
{
    uint8_t                     content_uri[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};
    uint8_t                     instance_id[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};
    CU_DVB_EVENT_REF            dvb_event_ref = {0};
    ULONG                       loc_indx = 0;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    STATUS                      cu_status = NOT_OK;
    CU_CONTENT_TYPE             content_type = CU_CONTENT_TYPE_INVALID;
    uint32_t                    num_cids = 0;
    CU_CONTENT_SOURCE           loc_source = CU_CONTENT_SOURCE_INVALID;
    UBYTE                       *p_content_identifier = NULL;
    SYSTEMLOCATOR_Handle        sys_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS               sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    for (loc_indx = 0;loc_indx < gs_filter->no_of_loc;loc_indx++)
    {
        ret_status = DP_API_STATUS_NOT_OK;
        content_type = CU_CONTENT_TYPE_INVALID;
        p_cid_list->identifier_list[num_cids].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
        p_cid_list->identifier_list[num_cids].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_START;

        p_content_identifier = (UBYTE *)&(gs_filter->locator[loc_indx].content_identifier[0]);

        (void)CU_GetContentType(p_content_identifier,
                                &content_type);

        /* Fetch catalog item URI from Content util and update it to PPSC content id list */
        if (CU_CONTENT_TYPE_PVR == content_type)
        {
            cu_status = CU_GetContentReference(p_content_identifier,
                                               CU_GET_REF_TYPE_PVR_ITEM_URI,
                                               (void *)content_uri,
                                               SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID);

            if (OK != cu_status)
            {
                DBO_PPS_LOG_ERROR(("Failed to get catalog item URI status 0x%x", cu_status));
                break;
            }

            sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                   SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                   &sys_loc_hdl);

            if (SYSTEMLOCATOR_STATUS_OK != sys_status)
            {
                DBO_PPS_LOG_ERROR(("Failed to create sys locator status 0x%x", sys_status));
                break;
            }

            if ((SYSTEMLOCATOR_NULL_HANDLE == sys_loc_hdl) ||
                (SYSTEMLOCATOR_ILLEGAL_HANDLE == sys_loc_hdl))
            {
                DBO_PPS_LOG_ERROR(("Invalid sys_loc_hdl 0x%x", sys_loc_hdl));
                break;
            }

            sys_status = SYSTEMLOCATOR_SetStringProperty(sys_loc_hdl,
                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                         content_uri);

            if (SYSTEMLOCATOR_STATUS_OK != sys_status)
            {
                DBO_PPS_LOG_ERROR(("Failed to set sys loc property status 0x%x", sys_status));
                break;
            }

            ret_status = DP_API_STATUS_OK;
            p_cid_list->identifier_list[num_cids].identifier.locator = sys_loc_hdl;
            p_cid_list->identifier_list[num_cids].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI;
            num_cids++;
        }
        else if (CU_CONTENT_TYPE_LINEAR == content_type)
        {
            /* PPS supports booking with contentID & content instance id for CMDC Linear event,
               similar to booking using DVB event reference for Local linear event. */

            loc_source = CU_CONTENT_SOURCE_INVALID;
            (void)CU_GetContentSource(p_content_identifier,
                                      &loc_source);

            /* Fetch Event ref from Content util and frame content id using event reference
               and update to PPSC content identifier list. */
            if (CU_CONTENT_SOURCE_LOCAL == loc_source)
            {
                cu_status = CU_GetContentReference(p_content_identifier,
                                                   CU_GET_REF_TYPE_EVENT_REF,
                                                   (void *)&dvb_event_ref,
                                                   sizeof(dvb_event_ref));

                if (OK == cu_status)
                {
                    snprintf((char *)content_uri,
                             SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                             DBO_PPS_NUM_DVB_EVENT_REF_CONTENT_ID_FORMAT,
                             dvb_event_ref.original_network_id,
                             dvb_event_ref.transport_stream_id,
                             dvb_event_ref.service_id,
                             dvb_event_ref.event_id);

                    ret_status = DBO_PPS_SetScheduleInstance(content_uri,
                                                             NULL,
                                                             p_cid_list,
                                                             &num_cids);
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("Failed to get CU Event ref 0x%x", cu_status));
                }
            }
            else if (CU_CONTENT_SOURCE_CMDC == loc_source)
            {
                /* Fetch content id and instance id from Content util
                   and update to PPSC content identifier list. */
                cu_status = CU_GetContentReference(p_content_identifier,
                                                   CU_GET_REF_TYPE_CONTENT_ID,
                                                   (void *)&content_uri,
                                                   SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID);

                if (OK == cu_status)
                {
                    cu_status = CU_GetContentReference(p_content_identifier,
                                                       CU_GET_REF_TYPE_CONTENT_INST_ID,
                                                       (void *)&instance_id,
                                                       SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID);
                    if (OK == cu_status)
                    {
                        ret_status = DBO_PPS_SetScheduleInstance(content_uri,
                                                                 instance_id,
                                                                 p_cid_list,
                                                                 &num_cids);
                    }
                    else
                    {
                        DBO_PPS_LOG_ERROR(("Failed to get CU instance id 0x%x", cu_status));
                    }
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("Failed to get CU content id 0x%x", cu_status));
                }
            }

            if (DP_API_STATUS_OK != ret_status)
            {
                DBO_PPS_LOG_ERROR(("Failed to set ScheduleInstanceId 0x%x", ret_status));
                break;
            }
        }
    }

    if (DP_API_STATUS_OK != ret_status)
    {
        if ((SYSTEMLOCATOR_NULL_HANDLE != sys_loc_hdl) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != sys_loc_hdl))
        {
            (void)SYSTEMLOCATOR_Delete(sys_loc_hdl);
            sys_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
        }
    }

    p_cid_list->num_identifiers = num_cids;

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

