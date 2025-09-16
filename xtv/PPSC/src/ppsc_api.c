/***************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC(Personal Planner Server - Client)
*  File Name         : ppsc_api.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This file contains the implementation of the PPSC public
*                      interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <string.h>
#include "memman.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_int.h"
#include "ppsc_init.h"
#include "ppsc_task.h"
#include "ppsc_store.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define IS_INVALID_CONFIG_TYPE(cfg)          \
        ((cfg <= PPSC_API_CONFIG_INFO_PARAM_TYPE_START) || (cfg >= PPSC_API_CONFIG_INFO_PARAM_TYPE_END))
#define IS_INVALID_REQUEST_TYPE(req)         \
        ((req <= PPSC_API_REQUEST_TYPE_START) || (req >= PPSC_API_REQUEST_TYPE_END))
#define IS_INAVLID_BOOKING_TYPE(btype)       \
        ((btype <= PPSC_API_BOOKING_TYPE_START) || (btype >= PPSC_API_BOOKING_TYPE_END))
#define IS_INAVLID_BOOK_RECC_TYPE(b_recc)     \
        ((b_recc <= PPSC_API_BOOKING_RECURRENCE_TYPE_START) || (b_recc >= PPSC_API_BOOKING_RECURRENCE_TYPE_END))
#define IS_INAVLID_BOOK_STRATEGY_TYPE(b_st)  \
        ((b_st <= PPSC_API_BOOKING_STRATEGY_TYPE_START) || (b_st >= PPSC_API_BOOKING_STRATEGY_TYPE_END))
#define IS_INAVLID_CONTENT_ID_TYPE(cid_type)  \
        ((cid_type <= PPSC_API_CONTENT_IDENTIFIER_TYPE_START) || (cid_type >= PPSC_API_CONTENT_IDENTIFIER_TYPE_END))

#define IS_NULL(x)                      (x == NULL)
#define PPSC_INVALID_NUMBER_OF_PROPERTIES   0U

static PPSC_INT_STATUS ValidateBookingInfo(PPSC_API_BOOKING_INFO *booking_info);

static PPSC_INT_STATUS SetRequestParamsToRequestNode(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                     PPSC_API_REQUEST_PARAMETERS *req_params,
                                                     PPSC_REQUEST_STATE request_state);

static PPSC_INT_STATUS PPSC_ValidateContentIDList(PPSC_API_CONTENT_IDENTIFIER_LIST *content_id_list);

static PPSC_INT_STATUS PPSC_ValidateBookingRequest(PPSC_API_BOOKING_REQUEST *booking_request);
static PPSC_INT_STATUS PPSC_ValidateUpdateRequest(PPSC_API_UPDATE_REQUEST *update_request);
static PPSC_INT_STATUS PPSC_ValidateDeleteRequest(PPSC_API_DELETE_REQUEST *delete_request);
static PPSC_INT_STATUS PPSC_ValidateQueryPlannerRequest(PPSC_API_QUERY_PLANNER_REQUEST *query_planner_request);

static PPSC_INT_STATUS PPSC_SetBookingRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                    PPSC_API_REQUEST_PARAMETERS *req_params);
static PPSC_INT_STATUS PPSC_SetUpdateRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                   PPSC_API_REQUEST_PARAMETERS *req_params);
static PPSC_INT_STATUS PPSC_SetDeleteRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                   PPSC_API_REQUEST_PARAMETERS *req_params);
static PPSC_INT_STATUS PPSC_SetQueryPlannerRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                   PPSC_API_REQUEST_PARAMETERS *req_params);

static PPSC_INT_STATUS CopyRequestParam(PPSC_API_REQUEST_PARAM *src_req_param,
                                        PPSC_API_REQUEST_PARAM *dest_req_param);
static PPSC_INT_STATUS CopyRequestParams(PPSC_API_REQUEST_PARAM *src_req_params,
                                         uint32_t num_src_params,
                                         PPSC_API_REQUEST_PARAM *dest_req_params,
                                                          uint32_t *num_dest_params);

static PPSC_INT_STATUS UpdateQueryPlannerRequestQueryparam(PPSC_API_REQUEST_PARAM *src_req_param,
                                                          PPSC_API_REQUEST_PARAM *dest_req_param);
static PPSC_INT_STATUS CopyQueryPlannerRequestPagedQueryparams(PPSC_API_REQUEST_PARAM *src_req_params,
                                                               uint32_t num_src_params,
                                                               PPSC_INT_QUERY_PLANNER_REQUEST **pp_query_req);
static PPSC_INT_STATUS PPSC_ValidatePersonalCatalogItemRequest(PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST  *personal_catalog_item_request);

static PPSC_INT_STATUS PPSC_ValidatePVRQuery(PPSC_API_GET_PVR_REQUEST *get_pvr_request);

static PPSC_INT_STATUS PPSC_SetPersonalCatalogItemParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                         PPSC_API_REQUEST_PARAMETERS *req_params);

static PPSC_INT_STATUS PPSC_SetPVRQueryParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                              PPSC_API_REQUEST_PARAMETERS *req_params);

extern SYSTEMUTIL_DLIST_List_t g_ppsc_request_list;

static bool f_ppsc_api_initialized = false;
static uint8_t f_num_api_inits = 0;

/*******************************************************************************
 *  Function Name : ValidateBookingInfo
 *  Description   : Validates the booking info passed for booking
 *
 *  Parameters    : [in] booking_info => Booking info
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Booking info proper
 *                  PPSC_INT_STATUS_NOT_OK => Booking info not proper.
 ******************************************************************************/
static PPSC_INT_STATUS ValidateBookingInfo(PPSC_API_BOOKING_INFO *booking_info)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    PPSC_FN_ENTRY("ValidateBookingInfo");

    if (IS_INAVLID_BOOKING_TYPE(booking_info->booking_type)||
        IS_INAVLID_BOOK_STRATEGY_TYPE(booking_info->booking_strategy))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Booking info invalid"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidateContentIDList
 *  Description   : Validates the PPSC Content ID list.
 *
 *  Parameters    : [in] content_id_list => PPSC Content ID list
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Delete request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Delete request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidateContentIDList(PPSC_API_CONTENT_IDENTIFIER_LIST *content_id_list)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t list_idx = 0;

    PPSC_FN_ENTRY("PPSC_ValidateContentIDList");

    if ((content_id_list == NULL)||(content_id_list->num_identifiers == 0)||
        (content_id_list->identifier_list == NULL))
    {
        status = PPSC_INT_STATUS_NOT_OK;
    }
    else
    {
        for (list_idx = 0;list_idx < content_id_list->num_identifiers;list_idx++)
        {
            if ((IS_INAVLID_CONTENT_ID_TYPE(content_id_list->identifier_list[list_idx].identifier_type))||
               (content_id_list->identifier_list[list_idx].identifier.locator == SYSTEMLOCATOR_NULL_HANDLE)||
               (content_id_list->identifier_list[list_idx].identifier.locator == SYSTEMLOCATOR_ILLEGAL_HANDLE))
            {
                status = PPSC_INT_STATUS_NOT_OK;
                break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidateBookingRequest
 *  Description   : Validates the booking request parameters passed for booking
 *
 *  Parameters    : [in] booking_request => Booking request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Booking request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Booking request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidateBookingRequest(PPSC_API_BOOKING_REQUEST *booking_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t book_param_idx = 0;
    PPSC_API_REQUEST_PARAM *booking_params = NULL;

    PPSC_FN_ENTRY("PPSC_ValidateBookingRequest");

    if (IS_NULL(booking_request)||
        (ValidateBookingInfo(&(booking_request->booking_info)) == PPSC_INT_STATUS_NOT_OK)||
        (booking_request->no_of_params == 0)||(booking_request->booking_params == NULL))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Booking params invalid"));
    }
    else
    {
        PPSC_DBG_INFO(("Num params %lu ", booking_request->no_of_params));

        for (;((book_param_idx < booking_request->no_of_params)&&(status == PPSC_INT_STATUS_OK));book_param_idx++)
        {
            booking_params = &(booking_request->booking_params[book_param_idx]);

            PPSC_DBG_INFO(("param type 0x%x ", booking_params->param_type));

            switch (booking_params->param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    status = PPSC_ValidateContentIDList(booking_params->param.content_id_list);
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_S_TITLE:
                    if (booking_params->param.title == SYSTEMSTRING_NULL_HANDLE)
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                    if (booking_params->param.pvr_source == SYSTEMSTRING_NULL_HANDLE)
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;

                case PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME:
                case PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME:
                case PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME:
                    if (booking_params->param.start_time == SYSTEMTIME_TIMEDATE_INVALID)
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME:
                    if (booking_params->param.end_time == SYSTEMTIME_TIMEDATE_INVALID)
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_I_RECURRENCE:
                    if ((PPSC_API_BOOKING_RECURRENCE_TYPE_START == booking_params->param.recurrence_type) || 
                        (PPSC_API_BOOKING_RECURRENCE_TYPE_END <= booking_params->param.recurrence_type))
                    {
                        status = PPSC_INT_STATUS_NOT_OK;                  
                    }
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_I_LINK_EPISODE_TYPE:
                    if ((PPSC_API_LINK_EPISODE_TYPE_START == booking_params->param.link_episode_type) || 
                        (PPSC_API_LINK_EPISODE_TYPE_END <= booking_params->param.link_episode_type))
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_I_LINK_CHANNEL_TYPE:
                    if ((PPSC_API_LINK_CHANNEL_TYPE_START == booking_params->param.link_channel_type) || 
                        (PPSC_API_LINK_CHANNEL_TYPE_END <= booking_params->param.link_channel_type))
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;
                    
                case PPSC_API_REQUEST_PARAM_TYPE_B_KEEP:
                case PPSC_API_REQUEST_PARAM_TYPE_B_LOCK:
                case PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS:
                case PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS:
                case PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP:
                case PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID:
                case PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_EVENT_START_TIME:
                    break;

                default:
                    /*For unhandled request types*/
                    status = PPSC_INT_STATUS_NOT_OK;
                    break;
            }

            if (PPSC_INT_STATUS_OK != status)
            {
                break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidateUpdateRequest
 *  Description   : Validates the update request parameters passed for booking
 *
 *  Parameters    : [in] update_request => Update request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Update request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Update request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidateUpdateRequest(PPSC_API_UPDATE_REQUEST *update_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t updt_param_idx = 0;
    PPSC_API_REQUEST_PARAM *update_params = NULL;

    PPSC_FN_ENTRY("PPSC_ValidateUpdateRequest");

    if (IS_NULL(update_request) || IS_NULL(update_request->update.update_prop) ||
         /* Update property is only update type supported currently. */
        (update_request->update_type != PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY)||
        (update_request->update.update_prop->num_params == 0) ||
        (update_request->update.update_prop->update_param == NULL))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Update params invalid"));
    }
    else
    {
        PPSC_DBG_INFO(("update type %lu Num params %lu", update_request->update_type, update_request->update.update_prop->num_params));

        for (;((updt_param_idx < update_request->update.update_prop->num_params)&&(status == PPSC_INT_STATUS_OK));updt_param_idx++)
        {
            update_params = &(update_request->update.update_prop->update_param[updt_param_idx]);

            PPSC_DBG_INFO(("param type 0x%x ", update_params->param_type));

            switch (update_params->param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    status = PPSC_ValidateContentIDList(update_params->param.content_id_list);
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_B_KEEP:
                case PPSC_API_REQUEST_PARAM_TYPE_B_LOCK:
                case PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION:
                    break;

                default:
                    /*For unhandled request types*/
                    status = PPSC_INT_STATUS_NOT_OK;
                    break;
            }

            if (PPSC_INT_STATUS_OK != status)
            {
                break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidateDeleteRequest
 *  Description   : Validates the delete request parameters passed for booking
 *
 *  Parameters    : [in] delete_request => Delete request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Delete request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Delete request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidateDeleteRequest(PPSC_API_DELETE_REQUEST *delete_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t param_idx = 0;
    PPSC_API_REQUEST_PARAM *delete_params = NULL;

    PPSC_FN_ENTRY("PPSC_ValidateDeleteRequest");

    if (IS_NULL(delete_request)||
        ((delete_request->deletion_type <= PPSC_API_DELETION_TYPE_START)||
         (delete_request->deletion_type >= PPSC_API_DELETION_TYPE_END))||
        (delete_request->num_params == 0)||
        (delete_request->delete_params == NULL))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Delete params invalid"));
    }
    else
    {
        PPSC_DBG_INFO(("Del type %lu Num params %lu", delete_request->deletion_type, delete_request->num_params));

        for (;((param_idx < delete_request->num_params)&&(status == PPSC_INT_STATUS_OK));param_idx++)
        {
            delete_params = &(delete_request->delete_params[param_idx]);

            PPSC_DBG_INFO(("param type 0x%x ", delete_params->param_type));

            switch (delete_params->param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    status = PPSC_ValidateContentIDList(delete_params->param.content_id_list);
                    break;

                default:
                    /*For unhandled request types*/
                    status = PPSC_INT_STATUS_NOT_OK;
                    break;
            }

            if (PPSC_INT_STATUS_OK != status)
            {
                break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidateQueryPlannerRequest
 *  Description   : Validates the Query planner request parameters
 *
 *  Parameters    : [in] query_planner_request => Query Planner request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Query Planner request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Query Planner request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidateQueryPlannerRequest(PPSC_API_QUERY_PLANNER_REQUEST *query_planner_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_ValidateQueryPlannerRequest");

    if (IS_NULL(query_planner_request)||
        ((query_planner_request->query_mode <= PPSC_API_QUERY_PLANNER_MODE_START)||
        (query_planner_request->query_mode >= PPSC_API_QUERY_PLANNER_MODE_END)))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Query Planner params invalid"));
    }
    else if ((PPSC_API_QUERY_PLANNER_MODE_INITIAL == query_planner_request->query_mode) &&
             ((0 == query_planner_request->query.initial.num_query_params) ||
              IS_NULL(query_planner_request->query.initial.query_params) ||
             ((0 != query_planner_request->query.initial.sort_param.num_sort_criterias) &&
              IS_NULL(query_planner_request->query.initial.sort_param.sort_criterias))))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Query Planner Initial request invalid"));
    }
    else if ((PPSC_API_QUERY_PLANNER_MODE_PAGED == query_planner_request->query_mode) &&
             ((0 == query_planner_request->query.paged.num_query_params) ||
              IS_NULL(query_planner_request->query.paged.query_params)))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Query Planner Paged request invalid"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidatePersonalCatalogItemRequest
 *  Description   : Validates the personal catalog item request parameters passed
 *
 *  Parameters    : [in] personal_catalog_item_request => personal catalog item request parameters
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request params valid
 *                  PPSC_INT_STATUS_NOT_OK => request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidatePersonalCatalogItemRequest(PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST  *personal_catalog_item_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t param_idx = 0;
    PPSC_API_REQUEST_PARAM *params = NULL;

    PPSC_FN_ENTRY("PPSC_ValidateUpdateRequest");

    if (IS_NULL(personal_catalog_item_request) || IS_NULL(personal_catalog_item_request->catalog_item_params) ||
        (personal_catalog_item_request->num_item_params == 0))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Invalid params"));
    }
    else
    {
        PPSC_DBG_INFO(("Num params %lu", personal_catalog_item_request->num_item_params));

        for (;((param_idx < personal_catalog_item_request->num_item_params)&&(status == PPSC_INT_STATUS_OK));param_idx++)
        {
            params = &(personal_catalog_item_request->catalog_item_params[param_idx]);

            PPSC_DBG_INFO(("param type 0x%x ", params->param_type));

            switch (params->param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    status = PPSC_ValidateContentIDList(params->param.content_id_list);
                    break;

                case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA:
                case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS:
                case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS:
                case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA:
                case PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP:
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE:
                case PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP:
                case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP:
                    break;

                default:
                    /*For unhandled request types*/
                    status = PPSC_INT_STATUS_NOT_OK;
                    break;
            }

            if (PPSC_INT_STATUS_OK != status)
            {
                break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ValidatePVRQuery
 *  Description   : Validates the get PVR request parameters passed
 *
 *  Parameters    : [in] get_pvr_request => get PVR request parameters
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request params valid
 *                  PPSC_INT_STATUS_NOT_OK => request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_ValidatePVRQuery(PPSC_API_GET_PVR_REQUEST *get_pvr_request)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    uint32_t param_idx = 0;
    PPSC_API_REQUEST_PARAM *params = NULL;

    PPSC_FN_ENTRY("PPSC_ValidatePVRQuery");

    if (IS_NULL(get_pvr_request) || IS_NULL(get_pvr_request->get_pvr_params) ||
        (get_pvr_request->num_get_pvr_params == 0))
    {
        status = PPSC_INT_STATUS_NOT_OK;
        PPSC_DBG_ERROR(("Invalid params"));
    }
    else
    {
        PPSC_DBG_INFO(("Num params %lu", get_pvr_request->num_get_pvr_params));

        for (;((param_idx < get_pvr_request->num_get_pvr_params)&&(status == PPSC_INT_STATUS_OK));param_idx++)
        {
            params = &(get_pvr_request->get_pvr_params[param_idx]);

            PPSC_DBG_INFO(("param type 0x%x ", params->param_type));

            switch (params->param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                    if (params->param.pvr_source == SYSTEMSTRING_NULL_HANDLE)
                    {
                        status = PPSC_INT_STATUS_NOT_OK;
                    }
                    break;

                default:
                    /*For unhandled request types*/
                    status = PPSC_INT_STATUS_NOT_OK;
                    break;
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ValidateRequestParams
 *  Description   : Validates the request parameters passed for a request
 *
 *  Parameters    : [in] request_params => Request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request params valid
 *                  PPSC_INT_STATUS_NOT_OK => Request params invalid.
 ******************************************************************************/
static PPSC_INT_STATUS ValidateRequestParams(PPSC_API_REQUEST_PARAMETERS *request_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("ValidateRequestParams");

    if (!IS_NULL(request_params) && !IS_INVALID_REQUEST_TYPE(request_params->request_type))
    {
        switch (request_params->request_type)
        {
            case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
                status = PPSC_ValidateBookingRequest(request_params->request.booking_request);
                break;

            case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
                status = PPSC_ValidateUpdateRequest(request_params->request.update_request);
                break;

            case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
                status = PPSC_ValidateDeleteRequest(request_params->request.delete_request);
                break;

            case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
                status = PPSC_ValidateQueryPlannerRequest(request_params->request.query_planner_request);
                break;

            case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
                status = PPSC_ValidatePersonalCatalogItemRequest(request_params->request.personal_catalog_item_request);
                break;

            case PPSC_API_REQUEST_TYPE_GET_PVRS:
                status = PPSC_ValidatePVRQuery(request_params->request.get_pvr_request);
                break;

            default:
                break;
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetBookingRequestParams
 *  Description   : Stores the booking request params passed for booking in the
 *                  request node for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Booking params stored
 *                  PPSC_INT_STATUS_NOT_OK => Booking params not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetBookingRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                    PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    uint32_t memory_required = 0;
    uint32_t book_param_idx = 0;
    uint8_t *memory_pointer = NULL;
    PPSC_API_BOOKING_REQUEST *src_book_req = req_params->request.booking_request;
    PPSC_API_BOOKING_REQUEST *dest_book_req = NULL;
    uint32_t cid_idx = 0;

    PPSC_FN_ENTRY("PPSC_SetBookingRequestParams");

    /*Calculate the total memory required for storing request params*/
    memory_required += sizeof(*src_book_req);
    memory_required += (src_book_req->no_of_params * sizeof(*(src_book_req->booking_params)));
    for (book_param_idx = 0;book_param_idx < src_book_req->no_of_params;book_param_idx++)
    {
        if (src_book_req->booking_params[book_param_idx].param_type == PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID)
        {
            memory_required += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);
            memory_required += (sizeof(PPSC_API_CONTENT_IDENTIFIER) *
                                (src_book_req->booking_params[book_param_idx].param.content_id_list->num_identifiers));
        }
    }

    PPSC_DBG_INFO(("Total memory required for storing the request params: %u",memory_required));

    if (req_node_params->request.booking_request != NULL)
    {
        PPSC_DBG_INFO(("Freeing the previous booking request on the same request node"));
        PPSC_FreeBookingRequest(req_node_params->request.booking_request);
    }

    req_node_params->request.booking_request = (PPSC_API_BOOKING_REQUEST *)PPSC_MALLOC(memory_required);

    if (req_node_params->request.booking_request != NULL)
    {
        PPSC_DBG_INFO(("Memory allocated for request node"));

        req_node_params->request_type = req_params->request_type;

        memset(req_node_params->request.booking_request,0x0,memory_required);

        dest_book_req = req_node_params->request.booking_request;
        memory_pointer = (uint8_t *)dest_book_req;

        dest_book_req->booking_info = src_book_req->booking_info;
        memory_pointer += sizeof(*dest_book_req);

        dest_book_req->booking_params = (PPSC_API_REQUEST_PARAM *)memory_pointer;
        memory_pointer += (src_book_req->no_of_params * sizeof(*(dest_book_req->booking_params)));

        for (book_param_idx = 0;(book_param_idx < src_book_req->no_of_params)&& SYSTEM_STATUS_IS_OK(sys_status);book_param_idx++)
        {
            dest_book_req->booking_params[book_param_idx].param_type = src_book_req->booking_params[book_param_idx].param_type;
            switch (dest_book_req->booking_params[book_param_idx].param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_S_TITLE:
                    sys_status = SYSTEMSTRING_Clone(src_book_req->booking_params[book_param_idx].param.title,
                                                   &(dest_book_req->booking_params[book_param_idx].param.title));
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                    sys_status = SYSTEMSTRING_Clone(src_book_req->booking_params[book_param_idx].param.pvr_source,
                                                   &(dest_book_req->booking_params[book_param_idx].param.pvr_source));
                    break;
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                {
                    dest_book_req->booking_params[book_param_idx].param.content_id_list =
                                                                    (PPSC_API_CONTENT_IDENTIFIER_LIST *)memory_pointer;

                    memory_pointer += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);

                    dest_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list =
                                                                    (PPSC_API_CONTENT_IDENTIFIER *)memory_pointer;
                    for (cid_idx = 0;cid_idx < src_book_req->booking_params[book_param_idx].param.content_id_list->num_identifiers;cid_idx++)
                    {
                        dest_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type =
                                src_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type;

                        sys_status = SYSTEMLOCATOR_Clone(src_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator,
                                            &(dest_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator));

                        if (!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            break;
                        }
                        else
                        {
                            PPSC_DBG_INFO(("Cloned handle: %#x",dest_book_req->booking_params[book_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator));
                        }
                    }
                    dest_book_req->booking_params[book_param_idx].param.content_id_list->num_identifiers = cid_idx;
                    memory_pointer += (cid_idx * sizeof(PPSC_API_CONTENT_IDENTIFIER));
                    break;
                }
                default:
                    dest_book_req->booking_params[book_param_idx].param = src_book_req->booking_params[book_param_idx].param;
                    break;
            }
        }
        dest_book_req->no_of_params = book_param_idx;

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = PPSC_INT_STATUS_OK;
        }
        else
        {
            PPSC_DBG_ERROR(("Copying request params to request node failed for booking param: %d",book_param_idx));
            PPSC_FreeBookingRequest(req_node_params->request.booking_request);
            req_node_params->request.booking_request = NULL;
        }
    }
    else
    {
        PPSC_DBG_FATAL(("Memory allocation failed"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetUpdateRequestParams
 *  Description   : Stores the update request params passed in the request node
 *                  for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Update request params stored
 *                  PPSC_INT_STATUS_NOT_OK => Update request not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetUpdateRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                   PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    uint32_t memory_required = 0;
    uint32_t updt_param_idx = 0;
    uint8_t *memory_pointer = NULL;
    PPSC_API_UPDATE_REQUEST *src_update_req = req_params->request.update_request;
    PPSC_API_UPDATE_REQUEST *dest_update_req = NULL;
    uint32_t cid_idx = 0;

    PPSC_FN_ENTRY("PPSC_SetUpdateRequestParams");

    req_node_params->request_type = req_params->request_type;
    /*Calculate the total memory required for storing request params*/
    memory_required += sizeof(*src_update_req);

    if (PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY == src_update_req->update_type)
    {
        memory_required += sizeof(*(src_update_req->update.update_prop));
        memory_required += (src_update_req->update.update_prop->num_params * sizeof(*(src_update_req->update.update_prop->update_param)));

        for (updt_param_idx = 0;updt_param_idx < src_update_req->update.update_prop->num_params;updt_param_idx++)
        {
            if (src_update_req->update.update_prop->update_param[updt_param_idx].param_type == PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID)
            {
                memory_required += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);
                memory_required += (sizeof(PPSC_API_CONTENT_IDENTIFIER) *
                                           (src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->num_identifiers));
            }
        }
    }

    if (req_node_params->request.update_request != NULL)
    {
        PPSC_FreeUpdateRequestData(req_node_params->request.update_request);
        req_node_params->request.update_request = NULL;
    }

    if (memory_required > 0)
    {
        req_node_params->request.update_request = (PPSC_API_UPDATE_REQUEST *)PPSC_MALLOC(memory_required);
    }

    if (req_node_params->request.update_request != NULL)
    {
        memset(req_node_params->request.update_request,0x0,memory_required);

        dest_update_req = req_node_params->request.update_request;
        memory_pointer = (uint8_t *)dest_update_req;

        dest_update_req->update_type = src_update_req->update_type;
        memory_pointer += sizeof(*dest_update_req);

        if (PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY == src_update_req->update_type)
        {
            dest_update_req->update.update_prop = (PPSC_API_UPDATE_PROPERTY *)memory_pointer;
            memory_pointer += sizeof(*(src_update_req->update.update_prop));

            dest_update_req->update.update_prop->update_param = (PPSC_API_REQUEST_PARAM *)memory_pointer;

            memory_pointer += (src_update_req->update.update_prop->num_params * sizeof(*(src_update_req->update.update_prop->update_param)));

            for (updt_param_idx = 0;(updt_param_idx < src_update_req->update.update_prop->num_params)&& SYSTEM_STATUS_IS_OK(sys_status);updt_param_idx++)
            {
                dest_update_req->update.update_prop->update_param[updt_param_idx].param_type = src_update_req->update.update_prop->update_param[updt_param_idx].param_type;

                if (PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID == dest_update_req->update.update_prop->update_param[updt_param_idx].param_type)
                {
                    dest_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list =
                                                                    (PPSC_API_CONTENT_IDENTIFIER_LIST *)memory_pointer;

                    memory_pointer += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);

                    dest_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list =
                                                                    (PPSC_API_CONTENT_IDENTIFIER *)memory_pointer;
                    for (cid_idx = 0;cid_idx < src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->num_identifiers;cid_idx++)
                    {
                        dest_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type =
                                src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type;

                        if ((SYSTEMLOCATOR_NULL_HANDLE != src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator) &&
                            (SYSTEMLOCATOR_ILLEGAL_HANDLE != src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator))
                        {
                            sys_status = SYSTEMLOCATOR_Clone(src_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator,
                                                &( dest_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator));
                            if (!SYSTEM_STATUS_IS_OK(sys_status))
                            {
                                break;
                            }
                        }
                    }
                    dest_update_req->update.update_prop->update_param[updt_param_idx].param.content_id_list->num_identifiers = cid_idx;
                    memory_pointer += (cid_idx * sizeof(PPSC_API_CONTENT_IDENTIFIER));
                }
                else
                {
                    dest_update_req->update.update_prop->update_param[updt_param_idx].param = src_update_req->update.update_prop->update_param[updt_param_idx].param;
                }
            }
            dest_update_req->update.update_prop->num_params = updt_param_idx;
        }

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = PPSC_INT_STATUS_OK;
        }
        else
        {
            PPSC_FreeUpdateRequestData(req_node_params->request.update_request);
            req_node_params->request.update_request = NULL;
        }
    }
    else
    {
        PPSC_DBG_FATAL(("Memory allocation failed"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetDeleteRequestParams
 *  Description   : Stores the delete request params passed in the request node
 *                  for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Delete request params stored
 *                  PPSC_INT_STATUS_NOT_OK => Delete request not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetDeleteRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                   PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    uint32_t memory_required = 0;
    uint32_t updt_param_idx = 0;
    uint8_t *memory_pointer = NULL;
    PPSC_API_DELETE_REQUEST *src_delete_req = req_params->request.delete_request;
    PPSC_API_DELETE_REQUEST *dest_delete_req = NULL;
    uint32_t cid_idx = 0;

    PPSC_FN_ENTRY("PPSC_SetDeleteRequestParams");

    req_node_params->request_type = req_params->request_type;
    /*Calculate the total memory required for storing request params*/
    memory_required += sizeof(*src_delete_req);

    memory_required += (src_delete_req->num_params * sizeof(*(src_delete_req->delete_params)));

    for (updt_param_idx = 0;updt_param_idx < src_delete_req->num_params;updt_param_idx++)
    {
        if (src_delete_req->delete_params[updt_param_idx].param_type == PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID)
        {
            memory_required += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);
            memory_required += (sizeof(PPSC_API_CONTENT_IDENTIFIER) *
                                       (src_delete_req->delete_params[updt_param_idx].param.content_id_list->num_identifiers));
        }
    }

    if (req_node_params->request.delete_request != NULL)
    {
        PPSC_FreeDeleteRequestData(req_node_params->request.delete_request);
        req_node_params->request.delete_request = NULL;
    }

    if (memory_required > 0)
    {
        req_node_params->request.delete_request = (PPSC_API_DELETE_REQUEST *)PPSC_MALLOC(memory_required);
    }

    if (req_node_params->request.delete_request != NULL)
    {
        memset(req_node_params->request.delete_request,0x0,memory_required);

        dest_delete_req = req_node_params->request.delete_request;
        memory_pointer = (uint8_t *)dest_delete_req;

        dest_delete_req->deletion_type = src_delete_req->deletion_type;
        memory_pointer += sizeof(*dest_delete_req);

        dest_delete_req->delete_params = (PPSC_API_REQUEST_PARAM *)memory_pointer;

        memory_pointer += (src_delete_req->num_params * sizeof(*(src_delete_req->delete_params)));

        for (updt_param_idx = 0;(updt_param_idx < src_delete_req->num_params)&& SYSTEM_STATUS_IS_OK(sys_status);updt_param_idx++)
        {
            dest_delete_req->delete_params[updt_param_idx].param_type = src_delete_req->delete_params[updt_param_idx].param_type;

            if (PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID == dest_delete_req->delete_params[updt_param_idx].param_type)
            {
                dest_delete_req->delete_params[updt_param_idx].param.content_id_list =
                                                                (PPSC_API_CONTENT_IDENTIFIER_LIST *)memory_pointer;

                memory_pointer += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);

                dest_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list =
                                                                (PPSC_API_CONTENT_IDENTIFIER *)memory_pointer;
                for (cid_idx = 0;cid_idx < src_delete_req->delete_params[updt_param_idx].param.content_id_list->num_identifiers;cid_idx++)
                {
                    dest_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type =
                            src_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier_type;

                    if ((SYSTEMLOCATOR_NULL_HANDLE != src_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator) &&
                        (SYSTEMLOCATOR_ILLEGAL_HANDLE != src_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator))
                    {
                        sys_status = SYSTEMLOCATOR_Clone(src_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator,
                                            &( dest_delete_req->delete_params[updt_param_idx].param.content_id_list->identifier_list[cid_idx].identifier.locator));
                        if (!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            break;
                        }
                    }
                }
                dest_delete_req->delete_params[updt_param_idx].param.content_id_list->num_identifiers = cid_idx;
                memory_pointer += (cid_idx * sizeof(PPSC_API_CONTENT_IDENTIFIER));
            }
            else
            {
                dest_delete_req->delete_params[updt_param_idx].param = src_delete_req->delete_params[updt_param_idx].param;
            }
        }
        dest_delete_req->num_params = updt_param_idx;

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = PPSC_INT_STATUS_OK;
        }
        else
        {
            PPSC_FreeDeleteRequestData(req_node_params->request.delete_request);
            req_node_params->request.delete_request = NULL;
        }
    }
    else
    {
        PPSC_DBG_FATAL(("Memory allocation failed"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CopyRequestParam
 *  Description   : This function copies request param from source
 *                  to destination.
 *
 *  Parameters    : [in] src_req_param => Source request param
 *                  [in] dest_req_param => Destination quest param
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request param copied
 *                  PPSC_INT_STATUS_NOT_OK => request not copied
 ******************************************************************************/
static PPSC_INT_STATUS CopyRequestParam(PPSC_API_REQUEST_PARAM *src_req_param,
                                        PPSC_API_REQUEST_PARAM *dest_req_param)
{
    PPSC_INT_STATUS                             status = PPSC_INT_STATUS_OK;
    SYSTEM_STATUS                               sys_status = SYSTEMSTRING_STATUS_FAILED;
    uint32_t                                    memory_required = 0;
    uint8_t                                     *memory_pointer = NULL;
    uint32_t                                    cid_idx = 0U;

    PPSC_FN_ENTRY("CopyRequestParam");

    switch (src_req_param->param_type)
    {
        case PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE:
            dest_req_param->param.request_lang = src_req_param->param.request_lang ;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT:
            dest_req_param->param.query_item_limit = src_req_param->param.query_item_limit;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET:
            dest_req_param->param.query_item_offset = src_req_param->param.query_item_offset;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL:
            dest_req_param->param.query_item_total = src_req_param->param.query_item_total;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE:
            dest_req_param->param.catalog_item_type = src_req_param->param.catalog_item_type;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE:
            dest_req_param->param.catalog_item_state = src_req_param->param.catalog_item_state;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP:
            dest_req_param->param.metadata_pset_group = src_req_param->param.metadata_pset_group;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_COLLAPSE:
            dest_req_param->param.collapse = src_req_param->param.collapse;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_IS_PLAYED:
            dest_req_param->param.is_played = src_req_param->param.is_played;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_BOOKING_PENDING:
            dest_req_param->param.booking_pending = src_req_param->param.booking_pending;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_ADULT:
            dest_req_param->param.adult = src_req_param->param.adult;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA:
            dest_req_param->param.include_metadata = src_req_param->param.include_metadata;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS:
            dest_req_param->param.include_fragments = src_req_param->param.include_fragments;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA:
            dest_req_param->param.include_private_data = src_req_param->param.include_private_data;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS:
            dest_req_param->param.include_conflicted_items = src_req_param->param.include_conflicted_items;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_B_LIST_ONLY_CONFLICTED_ITEMS:
            dest_req_param->param.list_only_conflicted_items = src_req_param->param.list_only_conflicted_items;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_I_PARENTAL_RATING:
            dest_req_param->param.parental_rating = src_req_param->param.parental_rating;
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_SERIES_ID:
            dest_req_param->param.series_id = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.series_id)
            {
                sys_status = SYSTEMSTRING_Clone(src_req_param->param.series_id,
                                         &(dest_req_param->param.series_id));
                if (SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL:
            dest_req_param->param.query_item_page_url = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.query_item_page_url)
            {
                sys_status = SYSTEMSTRING_Clone(src_req_param->param.query_item_page_url,
                                         &(dest_req_param->param.query_item_page_url));
                if (SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
            break;

        case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
        {
            memory_required += sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST);
            memory_required += (sizeof(PPSC_API_CONTENT_IDENTIFIER) *
                               (src_req_param->param.content_id_list->num_identifiers));

            memory_pointer = (uint8_t *)PPSC_MALLOC(memory_required);

            if (NULL != memory_pointer)
            {
                memset(memory_pointer, 0x00, memory_required);

                dest_req_param->param.content_id_list = (PPSC_API_CONTENT_IDENTIFIER_LIST *)memory_pointer;
                dest_req_param->param.content_id_list->identifier_list = (PPSC_API_CONTENT_IDENTIFIER *)(memory_pointer + sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST));

                for (cid_idx = 0;cid_idx < src_req_param->param.content_id_list->num_identifiers;cid_idx++)
                {
                    dest_req_param->param.content_id_list->identifier_list[cid_idx].identifier_type =
                            src_req_param->param.content_id_list->identifier_list[cid_idx].identifier_type;
                    dest_req_param->param.content_id_list->identifier_list[cid_idx].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;

                    if (SYSTEMLOCATOR_NULL_HANDLE != src_req_param->param.content_id_list->identifier_list[cid_idx].identifier.locator)
                    {
                        sys_status = SYSTEMLOCATOR_Clone(src_req_param->param.content_id_list->identifier_list[cid_idx].identifier.locator,
                                                         &(dest_req_param->param.content_id_list->identifier_list[cid_idx].identifier.locator));
                        if (!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            status = PPSC_INT_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            PPSC_DBG_INFO(("Cloned handle: %#x",dest_req_param->param.content_id_list->identifier_list[cid_idx].identifier.locator));
                        }
                    }
                }
                dest_req_param->param.content_id_list->num_identifiers = cid_idx;
            }
            else
            {
                status = PPSC_INT_STATUS_NOT_OK;
            }
        }
        break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE:
            dest_req_param->param.notification_handle = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.notification_handle)
            {
                sys_status = SYSTEMSTRING_Clone(src_req_param->param.notification_handle,
                                         &(dest_req_param->param.notification_handle));
                if (SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
        break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP:
            dest_req_param->param.pset_string = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.pset_string)
            {
                sys_status = SYSTEMSTRING_Clone(src_req_param->param.pset_string,
                                         &(dest_req_param->param.pset_string));
                if (SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
        break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP:
            dest_req_param->param.pset_channel_string = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.pset_channel_string)
            {
               sys_status = SYSTEMSTRING_Clone(src_req_param->param.pset_channel_string,
                                              &(dest_req_param->param.pset_channel_string));
               if (SYSTEMSTRING_STATUS_OK != sys_status)
               {
                  status = PPSC_INT_STATUS_NOT_OK;
               }
            }
        break;

        case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
            dest_req_param->param.pvr_source = SYSTEMSTRING_NULL_HANDLE;
            if (SYSTEMSTRING_NULL_HANDLE != src_req_param->param.pvr_source)
            {
                sys_status = SYSTEMSTRING_Clone(src_req_param->param.pvr_source,
                                         &(dest_req_param->param.pvr_source));
                if (SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
        break;

        default:
            status = PPSC_INT_STATUS_NOT_OK;
            break;
    }

    if (PPSC_INT_STATUS_OK == status)
    {
        dest_req_param->param_type = src_req_param->param_type;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CopyRequestParams
 *  Description   : This function copies list request params from
 *                  source list to destination list.
 *
 *  Parameters    : [in] src_req_param => Source request param list
 *                  [in] num_src_params => Number of source params
 *                  [in] dest_req_param => Destination request param list
 *                  [in-out] num_dest_params => Reference to number of dest params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request param list copied
 *                  PPSC_INT_STATUS_NOT_OK => request list not copied
 ******************************************************************************/
static PPSC_INT_STATUS CopyRequestParams(PPSC_API_REQUEST_PARAM *src_req_params,
                                          uint32_t num_src_params,
                                          PPSC_API_REQUEST_PARAM *dest_req_params,
                                          uint32_t *num_dest_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t indx = 0;
    uint32_t dest_indx = *num_dest_params;

    PPSC_FN_ENTRY("CopyRequestParams");

    for (indx = 0; indx < num_src_params;indx++, dest_indx++)
    {
        status = CopyRequestParam(&src_req_params[indx],
                                  &dest_req_params[dest_indx]);

        if (PPSC_INT_STATUS_OK != status)
        {
            break;
        }
    }

    *num_dest_params = dest_indx;

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : UpdateQueryPlannerRequestQueryparam
 *  Description   : This function updates stored query planner request param.
 *
 *  Parameters    : [in] src_req_param => Source Query request param
 *                  [in] dest_req_param => Destination Query request param
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Query planner request param updated
 *                  PPSC_INT_STATUS_NOT_OK => Query planner request param not updated
 ******************************************************************************/
static PPSC_INT_STATUS UpdateQueryPlannerRequestQueryparam(PPSC_API_REQUEST_PARAM *src_req_param,
                                                          PPSC_API_REQUEST_PARAM *dest_req_param)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("UpdateQueryPlannerRequestQueryparam");

    PPSC_FreeRequestParams(dest_req_param, 1U);

    status = CopyRequestParam(src_req_param, dest_req_param);

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CopyQueryPlannerRequestPagedQueryparams
 *  Description   : This function copies list of query planner Paged request param 
 *                  from source list to Internal initial Planner request.
 *
 *  Parameters    : [in] src_req_param => Source Query request param list
 *                  [in] num_src_params => Number of source params
 *                  [in] pp_query_req => pointer to Reference of Query Planner request
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Paged request params copied
 *                  PPSC_INT_STATUS_NOT_OK => Paged request params not copied
 ******************************************************************************/
static PPSC_INT_STATUS CopyQueryPlannerRequestPagedQueryparams(PPSC_API_REQUEST_PARAM *src_req_params,
                                                               uint32_t num_src_params,
                                                               PPSC_INT_QUERY_PLANNER_REQUEST **pp_query_req)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    PPSC_INT_QUERY_PLANNER_REQUEST *realloc_query_req = NULL;
    PPSC_INT_QUERY_PLANNER_REQUEST *curr_query_req = *pp_query_req;
    uint32_t src_indx = 0;
    uint32_t q_indx = 0;
    uint32_t unmatch_indx = 0;
    uint32_t ummatched_param_count = 0;
    uint32_t *unmatched_param_indices = NULL;
    uint32_t memory_required = 0;
    uint8_t *memory_pointer = NULL;

    PPSC_FN_ENTRY("CopyQueryPlannerRequestPagedQueryparams");

    unmatched_param_indices = (uint32_t *)PPSC_MALLOC(num_src_params * sizeof(uint32_t));

    if (NULL != unmatched_param_indices)
    {
        /* Finding matching request params and update them */
        for (src_indx = 0; src_indx < num_src_params;src_indx++)
        {
            status = PPSC_INT_STATUS_OK;

            for (q_indx = 0; q_indx < curr_query_req->num_query_params;q_indx++)
            {
                if (curr_query_req->query_params[q_indx].param_type == src_req_params[src_indx].param_type)
                {
                    status = UpdateQueryPlannerRequestQueryparam(&src_req_params[src_indx],
                                                                 &(curr_query_req->query_params[q_indx]));
                    if (PPSC_INT_STATUS_OK != status)
                    {
                        PPSC_DBG_ERROR(("Failed to update param status [0x%x] type %lu", status,
                                                                        src_req_params[src_indx].param_type));
                    }
                    break;
                }
            }

            if (PPSC_INT_STATUS_OK != status)
            {
                break;
            }

            if (q_indx >= curr_query_req->num_query_params)
            {
                unmatched_param_indices[ummatched_param_count] = src_indx;
                ummatched_param_count++;
            }
        }

        /* Reallocate Query planner request for memory addition for additional params
           and copy current params to newly allocated request and add unmatched params. */
        if ((PPSC_INT_STATUS_OK == status) &&
            (ummatched_param_count))
        {
            memory_required += sizeof(*curr_query_req);
            memory_required += (curr_query_req->sort_param.num_sort_criterias *
                                        sizeof(PPSC_API_LIST_SORT_CRITERIA));
            memory_required += (curr_query_req->num_query_params * sizeof(*(curr_query_req->query_params)));
            memory_required += (ummatched_param_count * sizeof(*src_req_params));

            memory_pointer = (uint8_t *)PPSC_MALLOC(memory_required);

            if (NULL != memory_pointer)
            {
                memset(memory_pointer,0x0,memory_required);

                realloc_query_req = (PPSC_INT_QUERY_PLANNER_REQUEST *)memory_pointer;

                memory_pointer += sizeof(*curr_query_req);

                realloc_query_req->sort_param.num_sort_criterias = curr_query_req->sort_param.num_sort_criterias;
                if (curr_query_req->sort_param.num_sort_criterias > 0)

                {
                    realloc_query_req->sort_param.sort_criterias = (PPSC_API_LIST_SORT_CRITERIA *)memory_pointer;

                    memcpy(realloc_query_req->sort_param.sort_criterias,
                                        curr_query_req->sort_param.sort_criterias,
                                        (curr_query_req->sort_param.num_sort_criterias
                                                *sizeof(PPSC_API_LIST_SORT_CRITERIA)));
                    memory_pointer += (curr_query_req->sort_param.num_sort_criterias
                                                                            *sizeof(PPSC_API_LIST_SORT_CRITERIA));
                }
                else
                {
                    realloc_query_req->sort_param.sort_criterias = NULL;
                }

                realloc_query_req->query_params = (PPSC_API_REQUEST_PARAM *)memory_pointer;
                realloc_query_req->query_mode = curr_query_req->query_mode;
                realloc_query_req->num_query_params = curr_query_req->num_query_params;
                memcpy(realloc_query_req->query_params,
                                    curr_query_req->query_params,
                                    (curr_query_req->num_query_params
                                            *sizeof(*(curr_query_req->query_params))));

                q_indx = realloc_query_req->num_query_params;

                while(unmatch_indx < ummatched_param_count)
                {
                    src_indx = unmatched_param_indices[unmatch_indx];
                    status = CopyRequestParam(&src_req_params[src_indx],
                                                       &realloc_query_req->query_params[q_indx]);

                    if (PPSC_INT_STATUS_OK != status)
                    {
                        PPSC_DBG_ERROR(("Failed to update Unmatched param status [0x%x] type %lu", status, src_req_params[src_indx].param_type));
                        break;
                    }
                    q_indx++;
                    unmatch_indx++;
                }

                if (PPSC_INT_STATUS_OK == status)
                {
                    realloc_query_req->num_query_params = q_indx;

                    /* Free Old planner request information and set with new info. */
                    PPSC_FREE(curr_query_req);
                    curr_query_req = NULL;
                    *pp_query_req = realloc_query_req;
                }
                else
                {
                    /* Free copied unmatched params */
                    if (unmatch_indx > 0)
                    {
                        q_indx = realloc_query_req->num_query_params;
                        PPSC_FreeRequestParams(&realloc_query_req->query_params[q_indx],
                                               unmatch_indx);
                    }
                    PPSC_FREE(realloc_query_req);
                    realloc_query_req = NULL;
                }
            }
        }

        PPSC_FREE(unmatched_param_indices);
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetQueryPlannerRequestParams
 *  Description   : Stores the query planner request params passed in the request node
 *                  for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node parameters
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Query planner request params stored
 *                  PPSC_INT_STATUS_NOT_OK => Query planner request not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetQueryPlannerRequestParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                         PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t memory_required = 0;
    PPSC_API_QUERY_PLANNER_REQUEST *src_query_req = req_params->request.query_planner_request;
    PPSC_INT_QUERY_PLANNER_REQUEST *dest_query_req = req_node_params->request.query_planner_request;
    uint8_t *memory_pointer = NULL;

    PPSC_FN_ENTRY("PPSC_SetQueryPlannerRequestParams");

    req_node_params->request_type = req_params->request_type;

    if (PPSC_API_QUERY_PLANNER_MODE_INITIAL == src_query_req->query_mode)
    {
        PPSC_DBG_INFO(("INITIAL Request Num query params : %d",src_query_req->query.initial.num_query_params));

        /* Calculate the total memory required for storing request params */
        memory_required += sizeof(*dest_query_req);
        memory_required += (src_query_req->query.initial.sort_param.num_sort_criterias *
                                    sizeof(PPSC_API_LIST_SORT_CRITERIA));

        memory_required += (src_query_req->query.initial.num_query_params * sizeof(*(src_query_req->query.initial.query_params)));

        /* Incase request params was set already before invoking Execute() first time. */
        if (NULL != dest_query_req)
        {
            PPSC_FreeQueryPlannerRequestData(dest_query_req);
            req_node_params->request.query_planner_request = NULL;
        }

        memory_pointer = (uint8_t *)PPSC_MALLOC(memory_required);

        if (NULL != memory_pointer)
        {
            memset(memory_pointer,0x0,memory_required);

            dest_query_req = (PPSC_INT_QUERY_PLANNER_REQUEST *)memory_pointer;

            memory_pointer += sizeof(*dest_query_req);

            dest_query_req->sort_param.num_sort_criterias = src_query_req->query.initial.sort_param.num_sort_criterias;

            if (src_query_req->query.initial.sort_param.num_sort_criterias > 0)
            {
                dest_query_req->sort_param.sort_criterias = (PPSC_API_LIST_SORT_CRITERIA *)memory_pointer;

                memcpy(dest_query_req->sort_param.sort_criterias,
                                    src_query_req->query.initial.sort_param.sort_criterias,
                                    (src_query_req->query.initial.sort_param.num_sort_criterias
                                            *sizeof(PPSC_API_LIST_SORT_CRITERIA)));

                memory_pointer += (src_query_req->query.initial.sort_param.num_sort_criterias
                                                                        *sizeof(PPSC_API_LIST_SORT_CRITERIA));
            }
            else
            {
                dest_query_req->sort_param.sort_criterias = NULL;
            }

            dest_query_req->query_params = (PPSC_API_REQUEST_PARAM *)memory_pointer;
            dest_query_req->query_mode = src_query_req->query_mode;

            /* Initialise destination number of query params to 0.
               It will be updated once the params are copied. */
            dest_query_req->num_query_params = 0;

            status = CopyRequestParams(src_query_req->query.initial.query_params,
                                        src_query_req->query.initial.num_query_params,
                                        dest_query_req->query_params,
                                        &(dest_query_req->num_query_params));
        }
    }
    else if (NULL != dest_query_req)
    {
        PPSC_DBG_INFO(("PAGED Request Num query params : %d",src_query_req->query.paged.num_query_params));

        dest_query_req->query_mode = src_query_req->query_mode;
        status = CopyQueryPlannerRequestPagedQueryparams(src_query_req->query.paged.query_params,
                                                         src_query_req->query.paged.num_query_params,
                                                         &dest_query_req);
    }

    if ((PPSC_INT_STATUS_OK != status) &&
        (NULL != dest_query_req))
    {
        PPSC_FreeQueryPlannerRequestData(dest_query_req);
        req_node_params->request.query_planner_request = NULL;
    }
    else if (NULL != dest_query_req)
    {
        req_node_params->request.query_planner_request = dest_query_req;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetPersonalCatalogItemParams
 *  Description   : Stores the personal request params passed in the request node
 *                  for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node parameters
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request params stored
 *                  PPSC_INT_STATUS_NOT_OK => request not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetPersonalCatalogItemParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                         PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t memory_required = 0;
    PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *src_query_req = req_params->request.personal_catalog_item_request;
    PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *dest_query_req = req_node_params->request.personal_catalog_item_request;
    uint8_t *memory_pointer = NULL;

    PPSC_FN_ENTRY("PPSC_SetPersonalCatalogItemParams");

    PPSC_DBG_INFO(("INITIAL Request Num query params : %d",src_query_req->num_item_params));

    memory_required += sizeof(*dest_query_req);
    memory_required += (src_query_req->num_item_params * sizeof(*(src_query_req->catalog_item_params)));

    memory_pointer = (uint8_t *)PPSC_MALLOC(memory_required);

    if (NULL != memory_pointer)
    {
        memset(memory_pointer,0x0,memory_required);

        dest_query_req = (PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *)memory_pointer;
        dest_query_req->catalog_item_params = (PPSC_API_REQUEST_PARAM *)(memory_pointer + sizeof(*dest_query_req));
            
        /* Initialise destination number of query params to 0.
           It will be updated once the params are copied. */
        dest_query_req->num_item_params = 0;

        status = CopyRequestParams(src_query_req->catalog_item_params,
                                   src_query_req->num_item_params,
                                   dest_query_req->catalog_item_params,
                                   &(dest_query_req->num_item_params));
    }

    if ((PPSC_INT_STATUS_OK != status) &&
        (NULL != dest_query_req))
    {
        PPSC_FreePersonalCatalogItemRequestData(dest_query_req);
        req_node_params->request.personal_catalog_item_request = NULL;
    }
    else if (NULL != dest_query_req)
    {
        req_node_params->request.personal_catalog_item_request = dest_query_req;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_SetPVRQueryParams
 *  Description   : Stores the get PVR request params passed in the request node
 *                  for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node parameters
 *                  [in] req_params => Passed request params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => request params stored
 *                  PPSC_INT_STATUS_NOT_OK => request not stored
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetPVRQueryParams(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                              PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t        memory_required = 0;
    PPSC_API_GET_PVR_REQUEST *src_get_pvr_req = req_params->request.get_pvr_request;
    PPSC_API_GET_PVR_REQUEST *dest_get_pvr_req = NULL;
    uint8_t *memory_pointer = NULL;

    PPSC_FN_ENTRY("PPSC_SetPVRQueryParams");

    if (NULL != src_get_pvr_req)
    {
        PPSC_DBG_INFO(("INITIAL Request Num query params : %d",src_get_pvr_req->num_get_pvr_params));

        memory_required += sizeof(PPSC_API_GET_PVR_REQUEST);
        memory_required += (src_get_pvr_req->num_get_pvr_params * sizeof(*(src_get_pvr_req->get_pvr_params)));

        memory_pointer = (uint8_t *)PPSC_MALLOC(memory_required);

        if (NULL != memory_pointer)
        {
            memset(memory_pointer,0x00,memory_required);

            dest_get_pvr_req = (PPSC_API_GET_PVR_REQUEST *)memory_pointer;
            dest_get_pvr_req->get_pvr_params = (PPSC_API_REQUEST_PARAM *)(memory_pointer + sizeof(*dest_get_pvr_req));
                
            /* Initialise destination number of query params to 0.
               It will be updated once the params are copied. */
            dest_get_pvr_req->num_get_pvr_params = 0;

            status = CopyRequestParams(src_get_pvr_req->get_pvr_params,
                                       src_get_pvr_req->num_get_pvr_params,
                                       dest_get_pvr_req->get_pvr_params,
                                       &(dest_get_pvr_req->num_get_pvr_params));
        }

        if ((PPSC_INT_STATUS_OK != status) &&
            (NULL != dest_get_pvr_req))
        {
            PPSC_FreeGetPVRRequestData(dest_get_pvr_req);
            req_node_params->request.get_pvr_request = NULL;
        }
        else if (NULL != dest_get_pvr_req)
        {
            req_node_params->request.get_pvr_request = dest_get_pvr_req;
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : SetRequestParamsToRequestNode
 *  Description   : Stores the booking request params passed for booking in the
 *                  request node for further processing
 *
 *  Parameters    : [in-out] req_node_params => Request node
 *                  [in] req_params => Passed request params
 *                  [in] request_state => PPSC request state
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Booking params stored
 *                  PPSC_INT_STATUS_NOT_OK => Booking params not stored
 ******************************************************************************/
static PPSC_INT_STATUS SetRequestParamsToRequestNode(PPSC_INT_REQUEST_PARAMETERS *req_node_params,
                                                     PPSC_API_REQUEST_PARAMETERS *req_params,
                                                     PPSC_REQUEST_STATE request_state)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("SetRequestParamsToRequestNode");

    switch (req_params->request_type)
    {
        case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
            status = PPSC_SetBookingRequestParams(req_node_params,req_params);
            break;

        case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
            status = PPSC_SetUpdateRequestParams(req_node_params,req_params);
            break;

        case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            status = PPSC_SetDeleteRequestParams(req_node_params,req_params);
            break;

        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            if (((PPSC_REQUEST_STATE_IDLE == request_state) &&
                 (PPSC_API_QUERY_PLANNER_MODE_INITIAL == req_params->request.query_planner_request->query_mode)) ||
                ((PPSC_REQUEST_STATE_IN_PROGRESS != request_state) &&
                 (PPSC_REQUEST_STATE_IDLE != request_state) &&
                 (PPSC_API_QUERY_PLANNER_MODE_PAGED == req_params->request.query_planner_request->query_mode)))
            {
                status = PPSC_SetQueryPlannerRequestParams(req_node_params,req_params);
            }
            else
            {
                PPSC_DBG_INFO(("Invalid Query planner mode is passed"));
            }
            break;

        case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
            status = PPSC_SetPersonalCatalogItemParams(req_node_params,req_params);
            break;

        case PPSC_API_REQUEST_TYPE_GET_PVRS:
            status = PPSC_SetPVRQueryParams(req_node_params,req_params);
            break;

        default:
            break;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_Init
 *  Description   : Initialises the PPSC Interfaces. This should be called first
 *                  by any client before invoking any other interface.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_NOT_OK => Initialization failure
 *                  PPSC_API_STATUS_OK => Initialization success
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_Init()
{
    PPSC_API_STATUS status = PPSC_API_STATUS_NOT_OK;
    PPSC_INIT_LEVEL init_level;

    PPSC_FN_ENTRY("PPSC_API_Init");

    init_level = PPSC_GetInitLevel();
    if (PPSC_INIT_LEVEL_NONE == init_level)
    {
        PPSC_Init();
        init_level = PPSC_GetInitLevel();
    }

    if (init_level >= PPSC_INIT_LEVEL_REQUEST_LIST)
    {
        f_ppsc_api_initialized = true;
        status = PPSC_API_STATUS_OK;
        PPSC_DBG_INFO(("PPSC Initialization success"));
    }
    else
    {
        PPSC_DBG_FATAL(("PPSC Initialization failed"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_Terminate
 *  Description   : Terminates the PPSC component.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_OK => Termination success
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_Terminate()
{
    PPSC_API_STATUS status = PPSC_API_STATUS_UNINTIALIZED;

    PPSC_FN_ENTRY("PPSC_API_Terminate");

    if (f_ppsc_api_initialized == true)
    {
        if (f_num_api_inits > 0)
        {
           f_num_api_inits--;
        }

        if (f_num_api_inits == 0)
        {
            PPSC_Terminate();
            f_ppsc_api_initialized = false;
        }

        status = PPSC_API_STATUS_OK;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_SetConfigInfo
 *  Description   : Interface to set the PPSC configurations, required to communicate to PPS
 *                  and to perform various requests.
 *
 *  Parameters    : [in] config_info => Configuration info passed
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Configuration set successfully
 *                  PPSC_API_STATUS_NOT_OK => Configuration not set successfully
 *                  PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_INVALID_PARAMETER => Config param passed is invalid
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_SetConfigInfo(PPSC_API_CONFIG_INFO *config_info)
{
    PPSC_API_STATUS       ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS         sys_status = SYSTEM_STATUS_NOT_OK;
    PPSC_INT_STATUS       status = PPSC_INT_STATUS_OK;
    PPSC_API_CONFIG_INFO  *l_config_info = NULL;
    uint32_t              cfg_idx = 0;
    PL_PPSC_TASK_MSG      msg;

    PPSC_FN_ENTRY("PPSC_API_SetConfigInfo");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
        PPSC_DBG_ERROR(("PPSC is not initialised. Please initialise PPSC before using this interface"));
    }
    else if (IS_NULL(config_info)||(config_info->no_of_params == 0)||(config_info->config_info_params == NULL))
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
        PPSC_DBG_ERROR(("Invalid Parameter passed"));
    }
    else
    {
        for (cfg_idx = 0;((cfg_idx < config_info->no_of_params)&&(status == PPSC_INT_STATUS_OK));cfg_idx++)
        {
            if (IS_INVALID_CONFIG_TYPE(config_info->config_info_params[cfg_idx].param_type))
            {
                ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
                status = PPSC_INT_STATUS_NOT_OK;
                PPSC_DBG_ERROR(("Invalid config type passed"));
                break;
            }
        }

        if (cfg_idx == config_info->no_of_params)
        {
            l_config_info = (PPSC_API_CONFIG_INFO *)PPSC_MALLOC(sizeof(PPSC_API_CONFIG_INFO));

            status = PPSC_INT_STATUS_NOT_OK;

            if (NULL != l_config_info)
            {
                memset(l_config_info, 0x0, sizeof(PPSC_API_CONFIG_INFO));

                l_config_info->config_info_params = (PPSC_API_CONFIG_INFO_PARAMS *)
                                                PPSC_MALLOC(config_info->no_of_params *sizeof(PPSC_API_CONFIG_INFO_PARAMS));

                if (NULL != l_config_info->config_info_params)
                {

                    memset(l_config_info->config_info_params, 0x0, 
                                (config_info->no_of_params *sizeof(PPSC_API_CONFIG_INFO_PARAMS)));

                    status = PPSC_CopyConfigInfoParams(config_info->config_info_params,
                                                       config_info->no_of_params,
                                                       l_config_info->config_info_params,
                                                       &(l_config_info->no_of_params));
                }
                else
                {
                    PPSC_DBG_ERROR(("Failed to allocate Config info params memory"));
                }
            }
            else
            {
                PPSC_DBG_ERROR(("Failed to allocate Config info memory"));
            }

            if (PPSC_INT_STATUS_OK == status)
            {
                msg.event = PPSC_EV_SET_CONFIG_PARAMS;
                msg.payload = &l_config_info;
                msg.payload_size = sizeof(l_config_info);

                sys_status = PPSC_PostEvent(&msg);
                if(!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                    PPSC_DBG_ERROR(("Failed to post Event"));
                }
            }
        }

        if (PPSC_INT_STATUS_OK == status)
        {
            ppsc_status = PPSC_API_STATUS_OK;
        }
    }

    if ((PPSC_API_STATUS_OK != ppsc_status) &&
        (NULL != l_config_info))
    {
        if (NULL != l_config_info->config_info_params)
        {
            (void)PPSC_DestroyConfigInfoParams(l_config_info->config_info_params,
                                               l_config_info->no_of_params);
            PPSC_FREE(l_config_info->config_info_params);
        }
        PPSC_FREE(l_config_info);
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_CreateRequest
 *  Description   : Interface to initiate a request. On acceptance of the request,
 *                  a request handle would be passed to the client, which should be passed
 *                  by the client as the request identifier in all the other PPSC
 *                  interfaces
 *
 *  Parameters    : [in]  request_typee => Type of the request
 *                  [out] request_handle => Request handle
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Request accepted
 *                  PPSC_API_STATUS_NOT_OK => Request denied
 *                  PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_INVALID_PARAMETER => Invalid params passed
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE request_type,PPSC_API_REQUEST_HANDLE *request_handle)
{
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_API_CreateRequest");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
        PPSC_DBG_ERROR(("PPSC is not initialised. Please initialise PPSC before using this interface"));
    }
    else if (IS_INVALID_REQUEST_TYPE(request_type)||(request_handle == NULL))
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
        PPSC_DBG_ERROR(("Invalid Parameter passed"));
    }
    else
    {
        /*Create a request node in the PPSC requst list and assign an unique handle to it and return*/
        status = PPSC_AddRequest(request_type,request_handle);
        if (status == PPSC_INT_STATUS_OK)
        {
            ppsc_status = PPSC_API_STATUS_OK;
            PPSC_DBG_INFO(("Request added successfully"));
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_SetRequestParameters
 *  Description   : Sets the request params for the request created through
 *                  "PPSC_API_CreateRequest"
 *
 *  Parameters    : [in] request_handle => Request handle
 *                  [in] request_params => Request parameters
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Request params set
 *                  PPSC_API_STATUS_NOT_OK => Request params not set
 *                  PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_INVALID_PARAMETER => Invalid params passed
 *                  PPSC_API_STATUS_INVALID_REQUEST_HANDLE => Invalid request handle
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_SetRequestParameters(PPSC_API_REQUEST_HANDLE request_handle,
                                              PPSC_API_REQUEST_PARAMETERS *request_params)
{
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPS_CLIENT_REQUEST_NODE *request_node = NULL;
    PPSC_REQUEST_STATE request_state;
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_API_SetRequestParameters");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
        PPSC_DBG_ERROR(("PPSC is not initialised. Please initialise PPSC before using this interface"));
    }
    else if ((node = IsValidRequestHandle(request_handle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        ppsc_status = PPSC_API_STATUS_INVALID_REQUEST_HANDLE;
        PPSC_DBG_ERROR(("Invalid request handle passed"));
    }
    else if (ValidateRequestParams(request_params) == PPSC_INT_STATUS_NOT_OK)
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
        PPSC_DBG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(node);
        if (request_node)
        {
            request_state = PPSC_GetRequestState(request_node);
            /* Process this only if the current request state is not in progress.*/
            if (request_state != PPSC_REQUEST_STATE_IN_PROGRESS)
            {
                /* Set Request parameters under mutex protection(sync) */
                PPSC_RequestMutexLock();
                status = SetRequestParamsToRequestNode(&request_node->req_params,request_params, request_state);
                PPSC_RequestMutexUnlock();
                if (status == PPSC_INT_STATUS_OK)
                {
                    ppsc_status = PPSC_API_STATUS_OK;
                    PPSC_DBG_INFO(("Request paramters set successfully to the request node"));
                }
            }
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_PerformRequest
 *  Description   : Performs the request created and configured by "PPSC_API_CreateRequest"
 *                  and "PPSC_API_SetRequestParameters", respectively. The repsonse is notified
 *                  to the caller by the callback passed in 'listener'.
 *
 *  Parameters    : [in] request_handle => Request handle
 *                  [in] user_tag => User tag passed by client.
 *                  [in] listener => Callback to be called for the response
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Request performed successfully
 *                  PPSC_API_STATUS_NOT_OK => Request perform failed/Request not possible in
 *                                            the current state.
 *                  PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_INVALID_PARAMETER => Invalid params passed
 *                  PPSC_API_STATUS_INVALID_REQUEST_HANDLE => Invalid request handle
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_PerformRequest(PPSC_API_REQUEST_HANDLE     request_handle,
                                        PPSC_TAG                    user_tag,
                                         PPSC_API_RESPONSE_LISTENER listener)
{
    PPSC_API_STATUS              ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t  node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPS_CLIENT_REQUEST_NODE      *request_node = NULL;
    PPSC_PERFORM_REQ_PAYLOAD     *req_payload = NULL;
    SYSTEM_STATUS                sys_status;
    PL_PPSC_TASK_MSG             msg;
    bool                         req_server_param_set = false;

    PPSC_FN_ENTRY("PPSC_API_PerformRequest");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
        PPSC_DBG_ERROR(("PPSC is not initialised. Please initialise PPSC before using this interface"));
    }
    else if ((node = IsValidRequestHandle(request_handle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        ppsc_status = PPSC_API_STATUS_INVALID_REQUEST_HANDLE;
        PPSC_DBG_ERROR(("Invalid request handle passed"));
    }
    else if (IS_NULL(listener))
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
        PPSC_DBG_ERROR(("Invalid parameter passed"));
    }
    else
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(node);
        if ((request_node != NULL)&&(request_node->req_params.request.booking_request != NULL))
        {
            req_server_param_set = PPSC_IsPPSServerRequiredParamsSet(request_node->req_params.request_type);
            if (req_server_param_set == true)
            {
                req_payload = (PPSC_PERFORM_REQ_PAYLOAD *)PPSC_MALLOC(sizeof(PPSC_PERFORM_REQ_PAYLOAD));
                if (NULL != req_payload)
                {
                    req_payload->listener = listener;
                    req_payload->user_tag = user_tag;
                    req_payload->request_handle = request_handle;

                    msg.event = PPSC_EV_PERFORM_REQUEST;
                    msg.payload = &req_payload;
                    msg.payload_size = sizeof(req_payload);

                    sys_status = PPSC_PostEvent(&msg);
                    if (SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        ppsc_status = PPSC_API_STATUS_OK;
                        PPSC_DBG_INFO(("Request posted to PPSC Task"));
                    }
                    else
                    {
                        PPSC_DBG_ERROR(("posting to PPSC task failed"));
                    }
                }
                else
                {
                    PPSC_DBG_INFO(("PPSC_MALLOC() failed"));
                }
            }
            else
            {
                PPSC_DBG_WARN(("Required params not set to process this request"));
            }
        }
    }

    if ((PPSC_API_STATUS_OK != ppsc_status) &&
        (NULL != req_payload))
    {
        PPSC_FREE(req_payload);
        req_payload = NULL;
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_DestroyRequest
 *  Description   : Destroys the request performed by "PPSC_API_PerformRequest". this
 *                  interface may be used to cancel and destroy an ongoing request. 
 *                  The cancellation of a request depends on the current request state.
 *
 *  Parameters    : [in] request_handle => Request handle
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Request destroyed successfully
 *                  PPSC_API_STATUS_NOT_OK => Request not destroyed.
 *                  PPSC_API_STATUS_UNINTIALIZED => PPSC is uninitialized
 *                  PPSC_API_STATUS_INVALID_REQUEST_HANDLE => Invalid request handle
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_DestroyRequest(PPSC_API_REQUEST_HANDLE request_handle)
{
    PPSC_API_STATUS              ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS                sys_status;
    SYSTEMUTIL_DLIST_ListNode_t  node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PL_PPSC_TASK_MSG             msg;

    PPSC_FN_ENTRY("PPSC_API_DestroyRequest");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
    }
    else if ((node = IsValidRequestHandle(request_handle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        ppsc_status = PPSC_API_STATUS_INVALID_REQUEST_HANDLE;
    }
    else
    {
        msg.event = PPSC_EV_DESTROY_REQUEST;
        msg.payload = &request_handle;
        msg.payload_size = sizeof(request_handle);

        sys_status = PPSC_PostEvent(&msg);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            ppsc_status = PPSC_API_STATUS_OK;
            PPSC_DBG_INFO(("Destroy request posted to PPSC Task"));
        }
        else
        {
            PPSC_DBG_ERROR(("posting to PPSC task failed"));
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_CancelRequest
 *  Description   : Cancels the request performed by "PPSC_API_PerformRequest". this
 *                  interface may be used to cancel an ongoing request. The cancellation
 *                  of a request depends on the current request state.
 *
 *  Parameters    : [in] request_handle => request handle
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Request cancelled successfully
 *                  PPSC_API_STATUS_NOT_OK => cancel request failed
 *                  PPSC_API_STATUS_UNINITALIZED => if not initialized
 *                  PPSC_API_STATUS_INVALID_REQUEST_HANDLE => if specified handle is not valid.
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_CancelRequest(PPSC_API_REQUEST_HANDLE request_handle )
{
    PPSC_API_STATUS              ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS                sys_status;
    SYSTEMUTIL_DLIST_ListNode_t  node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PL_PPSC_TASK_MSG             msg;

    PPSC_FN_ENTRY("PPSC_API_CancelRequest");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
    }
    else if ((node = IsValidRequestHandle(request_handle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        ppsc_status = PPSC_API_STATUS_INVALID_REQUEST_HANDLE;
    }
    else
    {
        msg.event = PPSC_EV_CANCEL_REQUEST;
        msg.payload = &request_handle;
        msg.payload_size = sizeof(request_handle);

        sys_status = PPSC_PostEvent(&msg);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            ppsc_status = PPSC_API_STATUS_OK;
            PPSC_DBG_INFO(("Cancel request posted to PPSC Task"));
        }
        else
        {
            PPSC_DBG_ERROR(("posting to PPSC task failed"));
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_DestroyJSONResponse
 *  Description   : Destroys JSON response stored
 *
 *  Parameters    : [in] json_resp => JSON Response to be destroyed
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => JSON response freed successfully
 *                  PPSC_API_STATUS_NOT_OK => JSON response freeing  failed
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_DestroyJSONResponse(void    *json_resp)
{
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PL_PPSC_TASK_MSG msg;
    SYSTEM_STATUS sys_status;

    PPSC_FN_ENTRY("PPSC_API_DestroyJSONResponse");

    if (f_ppsc_api_initialized == false)
    {
        ppsc_status = PPSC_API_STATUS_UNINTIALIZED;
        PPSC_DBG_ERROR(("PPSC is not initialised. Please initialise PPSC before using this interface"));
    }
    else if (NULL == json_resp) 
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
        PPSC_DBG_ERROR(("Invalid Parameter passed"));
    }
    else
    {
        msg.event = PPSC_EV_DESTROY_RESPONSE;
            msg.payload = &json_resp;
            msg.payload_size = sizeof(json_resp);

        sys_status = PPSC_PostEvent(&msg);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            ppsc_status = PPSC_API_STATUS_OK;
            PPSC_DBG_INFO(("Destroy request posted to PPSC Task"));
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

/*******************************************************************************
 *  Function Name : PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus
 *  Description   : This function updates PPSC error status information using
 *                  HTTP Error code string.
 *
 *  Parameters    : [in] code_str => HTTP error code string
 *                  [out]error_status => Reference to PPSC error status
 *  Changes       :
 *  Returns       : PPSC_API_STATUS_OK => Error status is udpated
 *                  PPSC_API_STATUS_NOT_OK =>Error status is not udpated
 *                  PPSC_API_STATUS_INVALID_PARAMETER => Invalid params passed
 ******************************************************************************/
PPSC_API_STATUS PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus(
                  uint8_t                  *code_str,
                  PPSC_API_ERROR_STATUS    *error_status)
{
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus");

    if ((NULL == code_str) || (NULL == error_status))
    {
        ppsc_status = PPSC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (PPSC_INT_STATUS_OK ==
                PPSC_ConvertHttpErrorCodeToPPSCErrorStatus(code_str, error_status))
        {
            ppsc_status = PPSC_API_STATUS_OK;
        }
    }

    PPSC_FN_EXIT(ppsc_status);
    return ppsc_status;
}

