/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider Service Query
*  Task/Module Name    : DP service query
*  File Name           : dpa_json_cmdc_req.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces required by the
*                           clients to interact with the data provider
*
******************************************************************************/
#ifdef METADATA_SIMULATOR

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("CMDC: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("CMDC: "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("CMDC: ERROR "); printf y; printf("\n")

#else

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "sqlite3.h"
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

#include "apirtc.h"
#include "vws_json.h"

#include "service_db_cfg.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dp_internal.h"

#endif /* METADATA_SIMULATOR */

/***************Static Macros*****************************************/

#define MAX_QUERY_LENGTH          (5000)

#define HEAD_COUNT_ZERO_FOR_ERROR       (0)

#define EVENT_ERROR_PARAM_FOR_JSON  "Event Start and End Time"

#define CHECK_ERROR(status, err_msg)     \
    {\
        if (status == DP_API_STATUS_INTERNAL_SERVER_ERROR) \
        { \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, err_msg); \
            strncpy(error_param,INTERNAL_ERROR_SOURCE,INTERNAL_ERROR_SOURCE_LEN); \
            error_param[INTERNAL_ERROR_SOURCE_LEN] = '\0'; \
            break; \
        } \
        else if (status != DP_API_STATUS_OK) \
        { \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, err_msg); \
            strncpy(error_param,param_name,((param_name_len >= MAX_ERROR_LENGTH)? MAX_ERROR_LENGTH : param_name_len)); \
            error_param[(param_name_len >= MAX_ERROR_LENGTH)? MAX_ERROR_LENGTH : param_name_len] = '\0'; \
            break; \
        } \
    }
/***************Enumerations***************************************/
typedef enum _SQL_CONTENT_QUERY_TYPE_
{
    SQL_CONTENT_LOCATOR_QUERY,
    SQL_CONTENT_CONTENT_QUERY,
    SQL_CONTENT_FACET_QUERY

} SQL_CONTENT_QUERY_TYPE;

typedef enum _SQL_QUERY_TYPE_
{
    SQL_SERVICE_QUERY,
    SQL_SERVICE_LOCATOR_QUERY,
    SQL_FACET_QUERY

} SQL_QUERY_TYPE;

/***************Static Constants***************************************/

static UBYTE *group_type[] = {
    GRPUP_TYPE_SHOW,
    GRPUP_TYPE_SERIES,
    GRPUP_TYPE_PRESENTATION,
    GRPUP_TYPE_PUSH,
    GRPUP_TYPE_SPLITEVENT
};

/* Empty strings added to keep this structure sync with CMDC_SORT_TYPE in dpa_json_cmdc.h */
static const UBYTE *sort_by_type_content[] = {
    "",
    "",
    DB_FIELD_EVENT_TYPE,
    DB_FIELD_EVENT_NAME,
    DB_FIELD_EVENT_NAME,
    DB_FIELD_EVENT_CONTENT_ID,
    JSON_FIELD_EVENT_BROADCAST_DATE_TIME
};

/* Empty strings added to keep this structure sync with CMDC_SORT_TYPE in dpa_json_cmdc.h */
static const UBYTE *sort_by_type[] = {
    "",
    "",
    DB_FIELD_TYPE,
    DB_FIELD_DISPLAY_ORDER,
    DB_FIELD_NAME,
    DB_FIELD_LCN
};

static const char *sql_queries[] = {
    "SELECT * FROM (SELECT %s,%s AS SORT_ORDER FROM %s %s ORDER BY SORT_ORDER LIMIT %hu, %hu) ORDER BY SORT_ORDER %s",

    "SELECT %s FROM (SELECT %s,%s FROM %s %s)",

    "SELECT %s FROM %s %s"

};

/***************Static functions Declarations*****************************/
static SYSTEM_STATUS PrepareEventListQuery(CMDC_JSON_RESPONSE_CBK *json,
                                            UBYTE *event_query);

static SYSTEM_STATUS ParseCMDCQuery(DPA_JSON_REQUEST_PARAMS *request_params,
                                    CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                    CMDC_REQUEST *cmdc_req_params,
                                    CMDC_REQUEST_TYPE req_type,
                                            CMDC_CONTENT_QUERY_TYPES *request_query_flags,
                                                UBYTE *error_param);

static SYSTEM_STATUS PrepareContentListQuery(CMDC_PARAMS *cmdc_params, USHORT query_type);

static void PrepareContentListQueryWithOffsets(CMDC_PARAMS *cmdc_params, QUERY_OFFSETS *query_offsets);

static SYSTEM_STATUS AddItemsToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST *cmdc_req_params,
                                            BOOLEAN *cond_flag);

static USHORT AddNumberOfRecordsToServiceQuery(USHORT count,
                                            ULONG locator,
                                            USHORT offset,
                                            UBYTE *service_query);

static USHORT AddServiceIdsToQuery( UBYTE *service_id_list,
                                            UBYTE *query,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS AddFiltersToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST_FILTER *filter_params,
                                            USHORT filter_count,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS AddGenreFiltersToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST_FILTER *filter_params,
                                            USHORT filter_count,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS AddTypeFiltersToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST_FILTER *filter_params,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS AddAdultFiltersToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST_FILTER *filter_params,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS AddThirdPartyFiltersToServiceQuery(UBYTE *service_query,
                                            USHORT *query_count,
                                            CMDC_REQUEST_FILTER *filter_params,
                                            BOOLEAN *cond_flag);

static USHORT AddSearchCriterianToQuery(CMDC_SEARCH_CRITERIA* search_criteria,
                                            UBYTE *query,
                                            BOOLEAN *cond_flag);

static USHORT AddSearchParamToQuery(CMDC_SEARCH_CRITERIA* search_criteria,
                                            UBYTE *parm_name,
                                            UBYTE *service_query,
                                            BOOLEAN *cond_flag);

static USHORT AddServiceDeliveryTypeToQuery(
                                            USHORT service_del_type,
                                            UBYTE *query,
                                            BOOLEAN *cond_flag);

static USHORT AddOrderByToServiceQuery(UBYTE *service_query ,
                                            CMDC_SORT_ORDER *sort_order);

static USHORT AddDirectionToServiceQuery( BOOLEAN ascending,
                                            UBYTE *service_query);

static USHORT AddIsPlayableToServiceQuery(BOOLEAN is_playable,
                                            UBYTE *service_query,
                                            BOOLEAN *cond_flag);

static USHORT AddConditionToQuery(UBYTE *service_query,
                                            BOOLEAN *cond_flag,
                                            BOOLEAN and_or_flag);

static SYSTEM_STATUS GetJsonErrorCodes(CMDC_JSON_ERROR_PARAMS *json_err_msg,
                                            SYSTEM_STATUS cmdc_ret_status);

static SYSTEM_STATUS AddItemsToContentQuery(UBYTE *content_query,
                        USHORT *query_count,
                                            CMDC_REQUEST *cmdc_req_params);

static SYSTEM_STATUS AddFiltersToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                USHORT filter_count,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS AddAdultFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS AddDurationFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS AddGroupTypeFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS AddSeriesIdFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS AddSourceFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag);

static USHORT AddOrderByToContentQuery(ULONG start_day_offset,
                                       UBYTE *content_query,
                                       CMDC_SORT_ORDER *sort_order);

static USHORT AddNumberOfRecordsToContentQuery(USHORT count,
                                        ULONG locator,
                                                USHORT offset ,
                                                UBYTE *content_query);

static USHORT AddGenreToContentQuery( USHORT genre,
                                     USHORT sub_genre,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag);

static USHORT AddParentalRatingToContentQuery( USHORT parental_rating,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag);

static USHORT AddGroupIdToContentQuery( USHORT group_id,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag);

static USHORT AddTimeWindowToContentQuery(UBYTE *content_query,
                                          BOOLEAN *cond_flag,
                                          unsigned long long window_start_time,
                                          unsigned long long window_end_time);

static USHORT AddJumpToContentQuery( UBYTE* jump_str,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag);

static SYSTEM_STATUS ValidateLocator(CMDC_PARAMS *cmdc_params);

static SYSTEM_STATUS PrepareServiceSQLQuery(const UBYTE* sql_cond_query,
                                            UBYTE* sql_stmt,
                                            CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                            CMDC_REQUEST* cmdc_req_params,
                                            UBYTE *error_param);

static SYSTEM_STATUS GetFacetList(CMDC_PARAMS *cmdc_params);

static SYSTEM_STATUS PrepareFacetListQuery(UBYTE *sql_stmt, UBYTE *cond_query,
                                           CMDC_REQUEST *cmdc_req_params);

static SYSTEM_STATUS ParseFacetParam(const UBYTE *param_value,USHORT param_value_len,
                                     FACET_REQUEST *facet_list);

static SYSTEM_STATUS GetContentList(CMDC_PARAMS *cmdc_params);

static SYSTEM_STATUS EndJSONResponse(VWS_JSON_Context_t *json_resp,
                                     USHORT total_count,
                                     UBYTE *error_param,
                                     SYSTEM_STATUS error_status);

static SYSTEM_STATUS CalculateQueryOffsets(CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                                  CMDC_REQUEST* cmdc_req_params,
                                                  QUERY_OFFSETS *query_offsets,
                                                  CMDC_REQUEST_TYPE req_type);

static USHORT AddServiceTripletToContentQuery(SERVICE_ID_AND_TRIPLET_INFO *srv_triplet_info,
                                                UBYTE *query,
                                                BOOLEAN *cond_flag);

static SYSTEM_STATUS GetRequestType(CMDC_CONTENT_QUERY_TYPES *request_query_flags,
                            CMDC_REQUEST *cmdc_req_params);

/***************Global Functions Definitions*****************************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_GetCMDCServiceList
 *****************************************************************************/
 /*!
 *  \brief This function will frame JSON response from Input params
 *
 *  \param[IN] request_params : Which has filter values to get appropriate JSON response
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetCMDCServiceList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status  = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    CMDC_JSON_RESPONSE_CBK cmdc_json_cbk = {0};
    UBYTE *sql_cond_stmt = NULL;
    UBYTE *sql_stmt = NULL;
    UBYTE error_param[MAX_ERROR_LENGTH] = {0};
    CMDC_REQUEST cmdc_req_params = {0};
    BOOLEAN cond_flag = FALSE;
    USHORT serv_query_cnt = 0;
    CMDC_PARAMS cmdc_params = {0};
    CMDC_CONTENT_QUERY_TYPES request_query_flags = CMDC_CONTENT_QUERY_UNDEF;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetCMDCServiceList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("IsValidRequest failed"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        InitJSONResponse(&json_resp,request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitJSONResponse failed with with 0x%08X",
                        status));
    }
    else
    {
        cmdc_json_cbk.json_resp_cbk.json_response = &json_resp;
        cmdc_json_cbk.cb_status = DP_API_STATUS_OK;

        if(NULL == (sql_cond_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                (" Malloc Failed sql_stmt.."));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(error_param,INTERNAL_ERROR_SOURCE);
        }
        else if(NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                (" Malloc Failed for locator_sql_stmt "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(error_param,INTERNAL_ERROR_SOURCE);
        }
        else if(!SYSTEM_STATUS_IS_OK(status = ParseCMDCQuery(request_params,
                                                            &cmdc_json_cbk,
                                                            &cmdc_req_params,
                                                            CMDC_REQ_TYPE_SERVICE,
                                                            &request_query_flags,
                                                                (UBYTE *)&error_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseCMDCQuery Failed with status : %x  ",status));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            AddItemsToServiceQuery(sql_cond_stmt, &serv_query_cnt, &cmdc_req_params, &cond_flag)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("AddItemsToServiceQuery failed with status : %x  ",status));
        }
        else
        {
            cmdc_params.sql_stmt = sql_stmt;
            cmdc_params.sql_cond_stmt = sql_cond_stmt;
            cmdc_params.cmdc_json_cbk = &cmdc_json_cbk;
            cmdc_params.cmdc_req_params = &cmdc_req_params;
            cmdc_params.req_type = CMDC_REQ_TYPE_SERVICE;
            cmdc_params.error_param = (UBYTE *)&error_param;

            if (!SYSTEM_STATUS_IS_OK (status = ValidateLocator(&cmdc_params)))
            {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in locator validation : %x  ",status));
            }
            else if(!SYSTEM_STATUS_IS_OK (status =
                    GetScheduleParametersForEventRequest(request_params, &cmdc_json_cbk,(UBYTE *)&error_param)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("GetScheduleParametersForEventRequest failed with status : %x  ",status));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =
                PrepareServiceSQLQuery(sql_cond_stmt, sql_stmt, &cmdc_json_cbk,
                                                &cmdc_req_params, (UBYTE*)&error_param)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_ExecuteServiceSQLQuery - Failed to process the request--[%X]", status));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =
                DPA_JSON_ExecuteServiceSQLQuery(sql_stmt, &cmdc_json_cbk, (UBYTE*)&error_param)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_ExecuteServiceSQLQuery - Failed to process the request--[%X]", status));
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("DPA_JSON_ExecuteServiceSQLQuery - Successfully processed the SQL Request"));
            }
        }
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            status = DPA_JSON_CMDC_ComposeJsonError(&json_resp, status, error_param);
        }
    }

    FreeAllocatedMemoryForParsing(&cmdc_req_params);

    if (!SYSTEM_STATUS_IS_OK (status = TermJSONResponse(&json_resp, sql_cond_stmt, sql_stmt)))
    {
        SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("\n CMDC JSON RESPONSE:\n %s \n\n",
                    json_resp.buffer?json_resp.buffer:"NULL Response"));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_GetEventJsonList
 *****************************************************************************/
 /*!
 *  \brief function will fetch event data from event DB for passed tripletand frames JSON response
 *
 *  \param[IN]  Service triplet: Events for this service triplet
 *
 *  \param[IN/OUT] cmdc_json_cbk: We are reading/writintg information in to this structure
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetScheduleList(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    VWS_JSON_Context_t *json = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetScheduleList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!cmdc_json_cbk)
    {
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }
    json = cmdc_json_cbk->json_resp_cbk.json_response;

    if (CMDC_REQ_TYPE_SERVICE_SCHEDULE == cmdc_json_cbk->req_type)
    {
        status = DPA_JSON_GetContentRespForSchedQuery(cmdc_json_cbk);
        if(status != DP_API_STATUS_NO_DATA && status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetScheduleList Failed"));
        }
    }

    if(status == DP_API_STATUS_NO_DATA || status == DP_API_STATUS_OK)
    {
        if( !SYSTEM_STATUS_IS_OK( status = VWS_JSON_EndObject(json)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetScheduleList VWS_JSON_EndObject Failed "));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
    }

    Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

/*****************************************************************************
 *  Function Name : DPA_JSON_GetContentList
 *****************************************************************************/
 /*!
 *  \brief This function will frame JSON response from Input params
 *
 *  \param[IN] request_params : Which has filter values to get appropriate JSON response
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetContentList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status  = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    CMDC_JSON_RESPONSE_CBK cmdc_json_cbk = {0};
    UBYTE *sql_stmt = NULL;
    UBYTE *sql_cond_stmt = NULL;
    UBYTE error_param[MAX_ERROR_LENGTH] = {0};
    CMDC_REQUEST cmdc_req_params  = {0};
    USHORT buff_pos = 0;
    CMDC_PARAMS cmdc_params = {0};
    CMDC_CONTENT_QUERY_TYPES content_req_type = CMDC_CONTENT_QUERY_UNDEF;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetContentList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    cmdc_json_cbk.json_resp_cbk.json_response = &json_resp;
    cmdc_json_cbk.cb_status = DP_API_STATUS_OK;

    if(!IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("IsValidRequest failed"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = InitJSONResponse(&json_resp,request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitJSONResponse failed with with 0x%08X",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ParseCMDCQuery(request_params,
                                                            &cmdc_json_cbk,
                                                            &cmdc_req_params,
                                                            CMDC_REQ_TYPE_CONTENT,
                                                            &content_req_type,
                                                            error_param)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseCMDCQuery Failed with status : %x  ",status));
    }
    else if (content_req_type != CMDC_CONTENT_QUERY_DYNAMIC)
    {
        status = DPA_JSON_GetContentWithStaticQuery(&cmdc_json_cbk,
                        &cmdc_req_params,content_req_type);
    }
    else /* Redirecting to Dynamic Query */
    {
        /*We need bigger space for query for content, hence MAX_CONTENT_QUERY_SIZE*/
        if(NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_CONTENT_QUERY_SIZE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetContentList: Malloc Failed 1"));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
        }
        else if(NULL == (sql_cond_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetContentList: Malloc Failed 2"));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
        }
        else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetServiceTriplets(&cmdc_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_GetServiceTriplets Failed with status : %x  ",status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            AddItemsToContentQuery(sql_cond_stmt, &buff_pos, &cmdc_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("AddItemsToContentQuery Failed with status : %x  ",status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(
                            cmdc_json_cbk.json_resp_cbk.json_response)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetContentList VWS_JSON_StartObject : %x  ",status));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
        }
        else
        {
            cmdc_params.sql_stmt = sql_stmt;
            cmdc_params.sql_cond_stmt = sql_cond_stmt;
            cmdc_json_cbk.triplet_srv_id_ptr = &cmdc_req_params.triplet_srv_id_info;
            cmdc_params.cmdc_json_cbk = &cmdc_json_cbk;
            cmdc_params.cmdc_req_params = &cmdc_req_params;
            cmdc_params.req_type = CMDC_REQ_TYPE_CONTENT;
            cmdc_params.error_param = (UBYTE *)&error_param;

            if (!SYSTEM_STATUS_IS_OK (status = ValidateLocator(&cmdc_params)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in locator validation : %x  ",status));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = GetContentList(&cmdc_params)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("GetContentList - Failed to process the ContentList--[%X]", status));
                SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
            }
            else if (!SYSTEM_STATUS_IS_OK(status = GetFacetList(&cmdc_params)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("GetFacetList - Failed to process the FacetList--[%X]", status));
                SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
            }
            DIAG_LOG_INFO(g_dp_diag_segment_id,("\n CMDC JSON RESPONSE:\n %s \n\n",
                            json_resp.buffer?json_resp.buffer:"NULL Response"));
        }
    }

    FreeAllocatedMemoryForParsing(&cmdc_req_params);

    if (!SYSTEM_STATUS_IS_OK (status = EndJSONResponse(&json_resp, cmdc_json_cbk.json_resp_cbk.count,
                                            (UBYTE *)&error_param, status)))
    {
        SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
    }

    if (!SYSTEM_STATUS_IS_OK (status = TermJSONResponse(&json_resp, sql_cond_stmt, sql_stmt)))
    {
        SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    if (cmdc_req_params.facet_list.facet_flag)
    {
        if (SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(cmdc_req_params.facet_list.date_time)))
        {
              cmdc_req_params.facet_list.date_time = NULL;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_CMDC_ComposeJsonError
 *****************************************************************************/
 /*!
 *  \brief This function will frame error JSON response in cases of errors
 *
 *  \param[IN] json_resp: VWSS Context
 *
 *  \param[IN] cmdc_err_status: Error status
 *
 *  \param[IN] error_source: error information
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_CMDC_ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS cmdc_err_status, UBYTE *error_source)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    CMDC_JSON_ERROR_PARAMS json_error_msg = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_CMDC_ComposeJsonError");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if( !json_resp || !error_source )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalied Params "));
    }
    else
    {
        strncpy(json_error_msg.error_source,error_source,strlen(error_source));
        json_error_msg.error_source[strlen(error_source)] = '\0';

        if(!SYSTEM_STATUS_IS_OK(status = GetJsonErrorCodes(&json_error_msg, cmdc_err_status)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetJsonErrorCodes Failed "));
        }
        /* Clear exising json buffer */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Clear_Buffer(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Clear_Buffer Failed "));
        }
        /* Start the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
        }
        /* Add the "services" object */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, "services")))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }
        /* Add the header */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Common_Header_To_JSON(json_resp, HEAD_COUNT_ZERO_FOR_ERROR)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Common_Header_To_JSON Failed "));
        }
        /* Add the error message */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_CMDC_Error_To_JSON(json_resp, json_error_msg.error_code, json_error_msg.error_desc)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_CMDC_Error_To_JSON Failed "));
        }
        /* End the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status( json_resp, json_error_msg.http_code);

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,TRUE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Flush_Buffer Failed "));
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/***************Static Functions Definitions*****************************************/

 /*****************************************************************************
  *  Function Name : EndJSONResponse
  *****************************************************************************/
  /*!
  *  \brief function will complete framing and sending json response
  *
  *  \param[IN] json_resp: VWSS Context
  *
  *  \param[IN] error_param: error type
  *
  *  \param[IN] error_status: error status
  *
  *  \return SYSTEM_STATUS
  *
  *****************************************************************************/
 static SYSTEM_STATUS EndJSONResponse(VWS_JSON_Context_t *json_resp,
                                                 USHORT total_count,
                                                 UBYTE *error_param,
                                                 SYSTEM_STATUS error_status)
 {
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("EndJSONResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(error_status))
    {
        if(total_count)
        {
            if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_Common_Header_To_JSON(
                            json_resp, total_count)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_Format_Common_Header_To_JSON Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_CMDC_Error_To_JSON(
                            json_resp,NULL,NULL)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_Format_CMDC_Error_To_JSON Failed "));
            }

            if(!SYSTEM_STATUS_IS_OK(status))
            {
                SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                    error_param, INTERNAL_ERROR_SOURCE);
            }
        }
        else
        {
            SET_ERROR_MESSAGE(status, DP_API_STATUS_NO_DATA, error_param, INTERNAL_ERROR_SOURCE);
        }
    }

    if(!SYSTEM_STATUS_IS_OK(error_status))
    {
        if(error_param[0] == '\0')
        {
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                error_param, INTERNAL_ERROR_SOURCE);
        }
        status = DPA_JSON_CMDC_ComposeJsonError(json_resp, error_status, error_param);
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_JSON_EndObject Failed "));
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_Set_Http_Status( json_resp, HTTP_CODE_SUCCESS);

        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,TRUE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Flush_Buffer Failed "));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
 }

/*****************************************************************************
*  Function Name : ValidateLocator
*****************************************************************************/
/*!
*  \brief Function to validate locator
*
*  \param[IN] cmdc_params: structe containing input info.
*
*  \return SYSTEM_STATUS
*
*****************************************************************************/
static SYSTEM_STATUS ValidateLocator(CMDC_PARAMS *cmdc_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT locator_cnt = 0;

    DIAG_DECLARE_FUNCTION("ValidateLocator");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(cmdc_params->sql_stmt, '\0', MAX_QUERY_SIZE);
    if(CMDC_REQ_TYPE_SERVICE == cmdc_params->req_type)
    {
        sprintf(cmdc_params->sql_stmt, sql_queries[SQL_SERVICE_LOCATOR_QUERY], SELECT_COUNT,
            SELECT_COUNT, DB_FIELD_GENRE, SERVICE_TABLE_NAME, cmdc_params->sql_cond_stmt);

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("LOCATOR QUERY: [%s]\n", cmdc_params->sql_stmt));

        if (!(cmdc_params->sql_stmt))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ValidateLocator: Invalid Locator Query Inparam "));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                cmdc_params->error_param, INTERNAL_ERROR_SOURCE);
        }
        else if (!SYSTEM_STATUS_IS_OK (status =
            DPA_JSON_ExecuteValidatorQuery(cmdc_params->sql_stmt,
            &locator_cnt, cmdc_params->error_param, CMDC_REQ_TYPE_SERVICE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("ValidateLocator: Error in query Execution "));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                cmdc_params->error_param, INTERNAL_ERROR_SOURCE);
        }
    }
    else if(CMDC_REQ_TYPE_CONTENT == cmdc_params->req_type)
    {
        if(!SYSTEM_STATUS_IS_OK(status = PrepareContentListQuery(cmdc_params, SQL_CONTENT_LOCATOR_QUERY)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ValidateLocator Failed with status : %x  ",status));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                cmdc_params->error_param, INTERNAL_ERROR_SOURCE);
        }
        else
        {
            if (!(cmdc_params->sql_stmt))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ValidateLocator: Invalid Locator Query Inparam "));
                SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                    cmdc_params->error_param, INTERNAL_ERROR_SOURCE);

            }
            else if (!SYSTEM_STATUS_IS_OK (status =
                DPA_JSON_ExecuteValidatorQuery(cmdc_params->sql_stmt,
                &locator_cnt, cmdc_params->error_param, CMDC_REQ_TYPE_CONTENT)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("ValidateLocator: Error in query Execution "));
                SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                    cmdc_params->error_param, INTERNAL_ERROR_SOURCE);
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK (status))
    {
        /*
        locator is retrevied from DB if it zero then no records found with specified criteria
        then return as data unavailable.
        */
        if (locator_cnt == 0)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ValidateLocator: No records found.. [%d][%d]",
            cmdc_params->cmdc_json_cbk->json_resp_cbk.count, locator_cnt));
       SET_ERROR_MESSAGE(status, DP_API_STATUS_NO_DATA,
                cmdc_params->error_param, "");
        }
        /*
        if total is zero then it might be new call locator is zero,
        then return first defualt count records.
        */
        else if (cmdc_params->cmdc_json_cbk->json_resp_cbk.count == 0)
        {
            cmdc_params->cmdc_json_cbk->json_resp_cbk.count = locator_cnt;
        }
    /*
        if DB count and user passed count are not matched or user passes invalid
        locator then return defauls count records from starting.
        */
        else if (cmdc_params->cmdc_json_cbk->json_resp_cbk.count != locator_cnt ||
                    cmdc_params->cmdc_json_cbk->locator_index <= 0 ||
                    cmdc_params->cmdc_json_cbk->locator_index > locator_cnt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ValidateLocator: Invalid Locator..."));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INVALID_PARAMETER,
                cmdc_params->error_param, "Locator");
        }

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
 *  Function Name : GetScheduleParametersForEventRequest
 *****************************************************************************/
 /*!
 *  \brief function to fetch schedule time window parametere from input parameters
 *
 *  \param[IN] request_params: filter parameters
 *
 *  \param[IN] cmdc_json_cbk: which has the VWSS context
 *
 *  \param[OUT] error_param: to fill error information in case of error
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS GetScheduleParametersForEventRequest(DPA_JSON_REQUEST_PARAMS *request_params,
        CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,  UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    unsigned long long event_window_start = 0;
    unsigned long long event_window_end = 0;
    const UBYTE *window_parameters = NULL;
    NDS_TIME nds_time = {0};
    ULONG curr_time = 0;

    DIAG_DECLARE_FUNCTION("GetScheduleParametersForEventRequest");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!request_params || !cmdc_json_cbk || !error_param)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid parameter"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    window_parameters = request_params->path + DPA_JSON_REQUEST_PATH_EVENT_LEN;

    if(STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_EVENT, DPA_JSON_REQUEST_PATH_EVENT_LEN))
    {
        /* Get Event time and chk for if event start time and event end time are ZERO */
        if(sscanf(window_parameters, "%llu~%llu", &event_window_start, &event_window_end) == 2 )
        {
            if(event_window_start && event_window_end)
            {
                /* Given time is in milli seconds, so converting them into seconds */
                cmdc_json_cbk->event_time.window_start_time =
                        (unsigned long)(event_window_start/MILLI_SECONDS_PER_SECOND);
                cmdc_json_cbk->event_time.window_end_time =
                (unsigned long)(event_window_end/MILLI_SECONDS_PER_SECOND);

                cmdc_json_cbk->req_type = CMDC_REQ_TYPE_SERVICE_SCHEDULE;

                DIAG_LOG_INFO(g_dp_diag_segment_id,("GetScheduleParametersForEventRequest: Start[%llu] End[%llu]",
                    cmdc_json_cbk->event_time.window_start_time, cmdc_json_cbk->event_time.window_end_time));

            }
            else if((event_window_start == 0) && (event_window_end != 0))
            {
                if(APIGetLocalNdsCurrentTime(&nds_time) == OK)
                {
                    if(APINdsTimeToAnsiTimeType(&nds_time, &curr_time) == OK)
                    {
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("startTime is 0 in query. Making current time as start time"));
                        cmdc_json_cbk->event_time.window_start_time = curr_time;
                        cmdc_json_cbk->event_time.window_end_time =
                                    (unsigned long)(event_window_end/MILLI_SECONDS_PER_SECOND);
                        cmdc_json_cbk->req_type = CMDC_REQ_TYPE_SERVICE_SCHEDULE;
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("GetScheduleParametersForEventRequest: Start[%llu] End[%llu]",
                                    cmdc_json_cbk->event_time.window_start_time, cmdc_json_cbk->event_time.window_end_time));
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            (" Failed to fetch Current time ..."));
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        strcpy(error_param,INTERNAL_ERROR_SOURCE);
                    }

                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        (" Failed to fetch Current time ..."));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    strcpy(error_param,INTERNAL_ERROR_SOURCE);
                }
            }
            else if((event_window_start == 0) && (event_window_end == 0))
            {
                /*0~0 fetches only service details and no content on global cmdc server*/
                DIAG_LOG_INFO(g_dp_diag_segment_id,("startTime and endTime are 0 in query. Just downgrade the query for normal service query!!"));
                cmdc_json_cbk->req_type = CMDC_REQ_TYPE_SERVICE;
            }
            else if((event_window_start != 0) && (event_window_end == 0))
            {
                /*x~0 not supported as per global cmdc server*/
                status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                strcpy(error_param,EVENT_ERROR_PARAM_FOR_JSON);
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetScheduleParametersForEventRequest - Invalid Event Time"));
            }
        }
        else
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            strcpy(error_param,EVENT_ERROR_PARAM_FOR_JSON);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetScheduleParametersForEventRequest - Invalid Event Time"));
        }
    }
    else /*If not event then its service request */
    {
        cmdc_json_cbk->req_type = CMDC_REQ_TYPE_SERVICE;
    }
    Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : PrepareEventListQuery
 *****************************************************************************/
 /*!
 *  \brief function to perpare event SQL query
 *
 *  \param[IN] cmdc_json_cbk: which has the VWSS context
 *
 *  \param[IN] event_query: buffer to store event query
 *
 *  \param[IN] service_triplet: to fetch info for sprecified service
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS PrepareEventListQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                                    UBYTE *event_query)
{
    USHORT  query_count = 0;
    BOOLEAN cond_flag = FALSE;
    USHORT event_index = 0;
    USHORT no_of_eit_days = 0;
    UBYTE event_table_name[MAX_DB_FILE_NAME_SIZE] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN union_all_flag = FALSE;
    ULONG start_day_offset = 0;

    DIAG_DECLARE_FUNCTION("PrepareEventListQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!(cmdc_json_cbk->service_triplet && (cmdc_json_cbk->event_time.window_start_time) && (cmdc_json_cbk->event_time.window_end_time)))
    {
        status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != DBE_GetEITStartDay(&start_day_offset))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("PrepareEventListQuery: DBE_GetEITStartDay failed.."));
    }
    else
    {
        /* This needs to be fetched from DB...*/
        no_of_eit_days = 4;

        for(event_index = 0U; event_index < no_of_eit_days; event_index++)
        {
            if (union_all_flag)
            {
                query_count += sprintf(&event_query[query_count], " UNION ALL ");
                cond_flag = FALSE;
            }
            else
            {
                union_all_flag = TRUE;
            }
            sprintf(event_table_name, "%s%hu", EVENT_TABLE_NAME,event_index);

            query_count += sprintf(&event_query[query_count], "SELECT %s ",EVENT_FIELDS);

            /* JSON_FIELD_EVENT_BROADCAST_DATE_TIME forming dynamicly so it name varies for 4 event dbs */
            query_count += sprintf(&event_query[query_count], COMMA
            "(((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60))"
                AS JSON_FIELD_EVENT_BROADCAST_DATE_TIME, start_day_offset);

            query_count += sprintf(&event_query[query_count], " FROM %s ",
                 event_table_name);

            query_count += AddConditionToQuery(&event_query[query_count], &cond_flag, ADD_AND);

            /* Converting MJD Time in DB to EPOCH Time while preparing query */
            query_count += sprintf(&event_query[query_count],"(((MY_ROWID)>>16) == %llu) AND "
                " %lu >= (((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) AND "
                " %lu < ((((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) + " DB_FIELD_EVENT_DURATION " )",
                cmdc_json_cbk->service_triplet,
                cmdc_json_cbk->event_time.window_end_time, start_day_offset,
                cmdc_json_cbk->event_time.window_start_time, start_day_offset);
        }
        DIAG_LOG_INFO(g_dp_diag_segment_id,("PrepareEventListQuery - SQL Event Query:\n%s", event_query));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name :  ParseCMDCQuery
 *****************************************************************************/
 /*!
 *  \brief parse filter informa5ion from input url
 *
 *  \param[IN] request_params: input in tyhe form of url
 *
 *  \param[IN] cmdc_json_cbk: VWSS context
 *
 *  \param[OUT] cmdc_req_params: struct to fill information from request_params
 *
 *  \param[IN] req_type: request type
 *
 *  \param[OUT] error_param: buffer to store error information
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseCMDCQuery(DPA_JSON_REQUEST_PARAMS *request_params,
                                    CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                    CMDC_REQUEST *cmdc_req_params,
                                    CMDC_REQUEST_TYPE req_type,
                                    CMDC_CONTENT_QUERY_TYPES *request_query_flags,
                                                UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT param_name_len  = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    USHORT escaped_query_length = 0;
    UBYTE *escaped_query = NULL;
    UBYTE locator[MAX_LOCATOR_STRING_LENGTH] = {0};
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;

    DIAG_DECLARE_FUNCTION("ParseCMDCQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Setting some default values */
    cmdc_req_params->sort_order.sort_dir = CMDC_SORT_DIR_ASC;
    if(CMDC_REQ_TYPE_CONTENT == req_type)
    {
        cmdc_req_params->sort_order.sort_type = CMDC_SORT_BY_NAME;
    }
    else
    {
        cmdc_req_params->sort_order.sort_type = CMDC_SORT_BY_CH_NUM;
    }
    cmdc_req_params->direction = CMDC_SORT_DIR_ASC;
    cmdc_json_cbk->direction = CMDC_SORT_DIR_ASC;
    cmdc_req_params->is_genre = false;
    cmdc_req_params->content_list.parental_rating = INVALID_VALUE;
    cmdc_req_params->content_list.group_id = INVALID_VALUE;
    cmdc_json_cbk->locator_index = 0;
    cmdc_json_cbk->execute_cmdc_request = TRUE;
    cmdc_req_params->is_carousel = false;

    if( request_params->query && ((request_params->query_length-1) > 0))
    {
        if((escaped_query = UnescapeString(request_params->query, &request_params->query_length)) == NULL)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseCMDCQuery: UnescapeString Failed "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        escaped_query_length = strlen(escaped_query);

        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(escaped_query,
                                                    escaped_query_length,
                                                    &query_offset,
                                                    &param_name,
                                                    &param_name_len,
                                                    &param_value,
                                                    &param_value_len);

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Process parameter :"
                            "len=%u name=\"%s\" \n"
                            "value_len=%u value=\"%s\" \n",
                            param_name_len, param_name, param_value_len, param_value));

            if(param_value  && param_value_len)
            {
                /* parameter - genre */
                if(IS_PARAM_PRESENT(param_name,PARAM_GENRE,param_name_len))
                {
                     cmdc_req_params->is_genre = true;
                    status  = ParseGenreToQuery(param_value, param_value_len,
                                &(cmdc_req_params->content_list.genre),&(cmdc_req_params->content_list.sub_genre));
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse genre Failed "));
                }
                 /* parameter - broadcastDateTime */
                else if(IS_PARAM_PRESENT(param_name,PARAM_DATE_TIME,param_name_len))
                {
                    status  = ParseDateTimeToQuery(param_value, param_value_len,
                                &(cmdc_req_params->content_list.start_time),
                                &(cmdc_req_params->content_list.end_time));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse broadcastDateTime Failed "));
                }
                /* parameter - parentalRating */
                else if(IS_PARAM_PRESENT(param_name,PARAM_PARENTAL_RATING,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&cmdc_req_params->content_list.parental_rating))
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        CHECK_ERROR(status,("ParseCMDCQuery: Parse parentalRating Failed "));
                    }
                }
                /* parameter - parentGroupId */
                else if(IS_PARAM_PRESENT(param_name,PARAM_GROUP_ID,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&cmdc_req_params->content_list.group_id))
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        CHECK_ERROR(status,("ParseCMDCQuery: Parse parentGroupId Failed "));
                    }
                }
             /* parameter - serviceList */
                else if(IS_PARAM_PRESENT(param_name,PARAM_SERVICE_LIST,param_name_len))
                {
                    status  = ParseServiceListToQuery(param_value, param_value_len,
                                &(cmdc_req_params->service_id_list));
                    if(status == DP_API_STATUS_OK)
                    {
                        status = DPA_JSON_GetServiceIdFromQuery(cmdc_req_params);
                    }
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Service List Failed "));
                }
                /* parameter - locator */
                else if(IS_PARAM_PRESENT(param_name,PARAM_LOCATOR,param_name_len))
                {

                    /*
                        LOCATOR FORMAT :: [Record index]/[Total records count in db]/[service triplet/Event id]
                        As of now we are using only record index and total record number for validation.
                        this can be extended depending on the requirement.
                    */
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    if(CMDC_REQ_TYPE_SERVICE == req_type)
                    {
                        strncpy(locator, param_value, param_value_len);
                        if (sscanf(locator, "%hd/%hu/%llu", &(cmdc_json_cbk->locator_index),
                            &(cmdc_json_cbk->json_resp_cbk.count), &(cmdc_json_cbk->service_triplet)) != 3)
                        {
                            status = DP_API_STATUS_INVALID_PARAMETER;
                        }
                    }
                    else if(CMDC_REQ_TYPE_CONTENT == req_type)
                    {
                        strncpy(locator, param_value, param_value_len);
                        if (sscanf(locator, "%hd/%hu/%u", &(cmdc_json_cbk->locator_index),
                            &(cmdc_json_cbk->json_resp_cbk.count), &(cmdc_json_cbk->event_id))!= 3)
                        {
                            status = DP_API_STATUS_INVALID_PARAMETER;
                        }
                    }
                    cmdc_req_params->locator_uri = (ULONG)cmdc_json_cbk->locator_index;
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Locator Failed "));
                }
                /* parameter - skipIndex */
                else if(IS_PARAM_PRESENT(param_name,PARAM_SKIP_INDEX,param_name_len))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&cmdc_req_params->offset))
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        CHECK_ERROR(status,("ParseCMDCQuery: Parse SkipIndex Failed "));
                    }
                    cmdc_json_cbk->skip_index = (SHORT)cmdc_req_params->offset;
                    if (cmdc_json_cbk->skip_index)
                        *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                }
                /* parameter - count */
                else if(IS_PARAM_PRESENT(param_name,PARAM_COUNT,param_name_len))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&cmdc_req_params->count))
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        CHECK_ERROR(status,("ParseCMDCQuery: Parse Count Failed "));
                    }
            if (cmdc_req_params->count == 0)
                    {
                         cmdc_json_cbk->execute_cmdc_request = FALSE;
                    }
                }
                /* parameter - sort */
                else if(IS_PARAM_PRESENT(param_name,PARAM_SORT,param_name_len))
                {
                    status = ParseSortType(param_value, param_value_len,&cmdc_req_params->sort_order);
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Sort Failed "));

            if (cmdc_req_params->sort_order.sort_type != CMDC_SORT_BY_CONTENT_BDT)
                        *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                }
                /* parameter - direction */
                else if(IS_PARAM_PRESENT(param_name,PARAM_DIRECTION,param_name_len))
                {
                    status = ParseDirectionParam(param_value, param_value_len,&cmdc_req_params->direction);
                    cmdc_json_cbk->direction = cmdc_req_params->direction;
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Direction Failed "));

            if (cmdc_req_params->direction == CMDC_SORT_DIR_DEC)
                        *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                }
                /* parameter - serviceDeliveryType */
                else if(IS_PARAM_PRESENT(param_name,PARAM_DELIVERY_TYPE,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    status = ParseServiceDeliveryType(param_value, param_value_len,
                                &(cmdc_req_params->service_delivery_type));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse ServiceDeliveryType Failed "));
                }
                /* parameter - search criteria */
                else if((IS_PARAM_PRESENT(param_name,PARAM_SEARCH_Q,param_name_len)) ||
                    (IS_PARAM_PRESENT(param_name,PARAM_SEARCH_QS,param_name_len)) ||
                    (IS_PARAM_PRESENT(param_name,PARAM_SEARCH_CRITERION,param_name_len)))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    strncpy(cmdc_req_params->search_criteria.search_type, param_name, param_name_len);
                    cmdc_req_params->search_criteria.search_type[param_name_len]= '\0';

                    status = ParseSearchCriteriaParameter(request_params->path,param_value, param_value_len,
                                &(cmdc_req_params->search_criteria));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Search Failed "));
                }
                /* parameter - filter */
                else if(IS_PARAM_PRESENT(param_name,PARAM_FILTER,param_name_len))
                {
                    status = ParseRequestFilterParameters(param_value, param_value_len,
                        cmdc_req_params, request_query_flags);
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Filter Failed "));
                }
                /* parameter - jump */
                else if(IS_PARAM_PRESENT(param_name,PARAM_JUMP,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    status = ParseJumpToQuery(param_value,param_value_len, &(cmdc_req_params->content_list.jump_str));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Jump Failed "));
                }
                /* parameter - region */
                else if(IS_PARAM_PRESENT(param_name,PARAM_REGION,param_name_len))
                {
                    status = ParseRegionParam(param_value,param_value_len,&(cmdc_req_params->region));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Region Failed "));
                }
                /* parameter - facet */
                else if (IS_PARAM_PRESENT(param_name,PARAM_FACET,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    status = ParseFacetParam(param_value,param_value_len, &(cmdc_req_params->facet_list));
                    CHECK_ERROR(status,("ParseCMDCQuery: Parse Facet Failed "));
                }
                else if(IS_PARAM_PRESENT(param_name,PARAM_CAROUSEL,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    if(STRNCMP(param_value,"true",param_value_len))
                    {
                        cmdc_req_params->is_carousel = TRUE;
                    }
                }
                else
                {
                    /*Unsupported param - try to run query in degraded mode ignoring this param*/
                    status = DP_API_STATUS_OK;
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("Unsupported parameter with values len=%d, name=\"%s\"",
                        param_name_len, param_name));
                }
            }
            else if(param_name != NULL)
            {
                /* parameter - isplayable */
                if(IS_PARAM_PRESENT(param_name,PARAM_IS_PLAYABLE,param_name_len))
                {
                    *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
                    cmdc_req_params->is_playable = TRUE;
                }
                else
                {
                    /*Unsupported param - try to run query in degraded mode ignoring this param*/
                    status = DP_API_STATUS_OK;
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("Unsupported parameter with values len=%d, name=\"%s\"",
                        param_name_len, param_name));
                }
            }
       }while (query_offset+1 < escaped_query_length);
    }

    if (req_type == CMDC_REQ_TYPE_CONTENT
        && *request_query_flags != CMDC_CONTENT_QUERY_DYNAMIC)
    {
        GetRequestType(request_query_flags, cmdc_req_params);
    }

    if ((status == DP_API_STATUS_OK) && (cmdc_req_params->region == NULL))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseCMDCQuery: Region Param Missing "));
        strcpy(error_param, "region");
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

Exit:

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : PrepareContentListQueryWithOffsets
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return void
 *
 *****************************************************************************/
static void PrepareContentListQueryWithOffsets(CMDC_PARAMS *cmdc_params, QUERY_OFFSETS *query_offsets)
{
    USHORT loop_index = 0;
    USHORT number_of_loops_needed = 2;
    UBYTE direction[8] = "";
    USHORT query_order_1 = 0;
    USHORT query_order_2 = 0;
    USHORT event_index = 0;
    UBYTE event_table_name[MAX_DB_FILE_NAME_SIZE] = {0};
    BOOLEAN cond_flag = FALSE;
    BOOLEAN union_all_flag = FALSE;
    USHORT query_count = 0;
    USHORT no_of_eit_days = 0;
    ULONG start_day_offset = 0;

    DIAG_DECLARE_FUNCTION("PrepareContentListQueryWithOffsets");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(cmdc_params->cmdc_req_params->direction == CMDC_SORT_DIR_DEC)
    {
        strcpy(direction, DESC_ORDER);
        query_order_1 = 1;
        query_order_2 = 0;
    }
    else
    {
        query_order_1 = 0;
        query_order_2 = 1;
        strcpy(direction, ASC_ORDER);
    }

    if (OK != DBE_GetEITStartDay(&start_day_offset))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("PrepareContentListQueryWithOffsets: DBE_GetEITStartDay failed.."));
        return ;
    }

    for(loop_index = 0; loop_index < number_of_loops_needed; loop_index++)
    {
        if(loop_index == 0)
        {
            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), "SELECT *,%d as query_order FROM (", query_order_1);
        }
        else if(loop_index == 1)
        {
            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), " UNION ALL ");
            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), "SELECT *,%d FROM (", query_order_2);
        }

        /* This needs to be fetched from DB...*/
        no_of_eit_days = 4;
        union_all_flag = FALSE;

        for(event_index = 0U; event_index < no_of_eit_days; event_index++)
        {
            if (union_all_flag)
            {
                query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), " UNION ALL ");
                cond_flag = FALSE;
            }
            else
            {
                union_all_flag = TRUE;
            }

            sprintf(event_table_name, "%s%d", EVENT_TABLE_NAME,event_index);

            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]),
                "SELECT %s " COMMA "(((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) "
                 AS JSON_FIELD_EVENT_BROADCAST_DATE_TIME, EVENT_FIELDS, start_day_offset);

            if(!STRCMP(sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type],
                JSON_FIELD_EVENT_BROADCAST_DATE_TIME))
            {
                query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), COMMA " %s ",
                    sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type]);
            }

            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), " FROM %s ",event_table_name);

             if(cmdc_params->sql_cond_stmt)
             {

                query_count += AddConditionToQuery(
                    ((cmdc_params->sql_stmt)+query_count), &cond_flag, ADD_AND);
                query_count += sprintf(((cmdc_params->sql_stmt)+query_count), "%s",
                    cmdc_params->sql_cond_stmt);
             }

            /*Add DB name specific queries*/
             if(cmdc_params->cmdc_req_params->content_list.start_time &&
                cmdc_params->cmdc_req_params->content_list.end_time)
             {
                 query_count += AddTimeWindowToContentQuery(
                    ((cmdc_params->sql_stmt)+query_count), &cond_flag,
                    cmdc_params->cmdc_req_params->content_list.start_time,
                    cmdc_params->cmdc_req_params->content_list.end_time);
             }
        }

        query_count += AddOrderByToContentQuery(start_day_offset,
                            ((cmdc_params->sql_stmt)+query_count),
                            &(cmdc_params->cmdc_req_params->sort_order));
        if(loop_index == 0)
        {
            query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                " LIMIT %hd, %hd ", query_offsets->offset_1, query_offsets->count_1);
        }
        else if(loop_index == 1)
        {
            query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                " LIMIT %hd, %hd ", query_offsets->offset_2, query_offsets->count_2);
        }
        query_count += sprintf(((cmdc_params->sql_stmt)+query_count), ")");
    }
    query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
        "order by query_order, %s ",
        sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type]);
    query_count += sprintf(((cmdc_params->sql_stmt)+query_count), direction);

}


/*****************************************************************************
 *  Function Name : PrepareServiceListQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS PrepareContentListQuery(CMDC_PARAMS *cmdc_params, USHORT query_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_count = 0;
    USHORT event_index = 0;
    USHORT no_of_eit_days = 0;
    UBYTE event_table_name[MAX_DB_FILE_NAME_SIZE];
    BOOLEAN union_all_flag = FALSE;
    QUERY_OFFSETS query_offsets = {0};
    UBYTE direction[8] = "";
    ULONG start_day_offset = 0;

    DIAG_DECLARE_FUNCTION("PrepareContentListQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(cmdc_params->sql_stmt, '\0', MAX_QUERY_SIZE);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("PrepareContentListQuery Failed "));
    }
    else
    {
        if(query_type != SQL_CONTENT_LOCATOR_QUERY)
        {
            CalculateQueryOffsets(cmdc_params->cmdc_json_cbk, cmdc_params->cmdc_req_params,
                        &query_offsets, cmdc_params->req_type);
        }
        if( (query_type != SQL_CONTENT_LOCATOR_QUERY) && (query_offsets.count_2 != INVALID_ID))
        {
            PrepareContentListQueryWithOffsets(cmdc_params, &query_offsets);
        }
        else
        {
            if(cmdc_params->cmdc_req_params->direction == CMDC_SORT_DIR_DEC)
            {
                strcpy(direction, DESC_ORDER);
            }
            else
            {
                strcpy(direction, ASC_ORDER);
            }

            if (query_type != SQL_CONTENT_LOCATOR_QUERY)
            {
                query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), "SELECT * FROM ( ");
            }

            if (OK != DBE_GetEITStartDay(&start_day_offset))
            {
                status = DP_API_STATUS_NOT_OK;
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("PrepareContentListQuery: DBE_GetEITStartDay failed.."));
            }

            if(SYSTEM_STATUS_IS_OK(status))
            {
                /* This needs to be fetched from DB...*/
                no_of_eit_days = 4;

                for(event_index = 0U; event_index < no_of_eit_days; event_index++)
                {
                    if (union_all_flag)
                    {
                        query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), " UNION ALL ");
                    }
                    else
                    {
                        union_all_flag = TRUE;
                    }

                    sprintf(event_table_name, "%s%d", EVENT_TABLE_NAME,event_index);
                    if (query_type == SQL_CONTENT_LOCATOR_QUERY)
                    {
                        query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), "SELECT %s FROM %s ",SELECT_COUNT, event_table_name);
                    }
                    else
                    {
                        query_count += sprintf(&(cmdc_params->sql_stmt[query_count]),
                            "SELECT %s " COMMA "(((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) "
                             AS JSON_FIELD_EVENT_BROADCAST_DATE_TIME, EVENT_FIELDS, start_day_offset);

                        if(!STRCMP(sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type],
                            JSON_FIELD_EVENT_BROADCAST_DATE_TIME))
                        {
                            query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), COMMA " %s ",
                                sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type]);
                        }

                        query_count += sprintf(&(cmdc_params->sql_stmt[query_count]), " FROM %s ",event_table_name);
                    }

                    if(cmdc_params->sql_cond_stmt)
                    {
                        query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                            "%s", cmdc_params->sql_cond_stmt);
                    }
                }

                if (query_type != SQL_CONTENT_LOCATOR_QUERY)
                {
                    query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                        " ORDER BY %s ", sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type]);
                    query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                        " LIMIT %d, %d )", query_offsets.offset_1, query_offsets.count_1);
                    query_count += sprintf(((cmdc_params->sql_stmt)+query_count),
                        " ORDER BY %s %s", sort_by_type_content[cmdc_params->cmdc_req_params->sort_order.sort_type], direction);
                }
            }
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("CMDC CONTENT QUERY :\n %s \n",cmdc_params->sql_stmt));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddItemsToServiceQuery
 *****************************************************************************/
 /*!
  * \brief framing service query from structure
  *
  *  \param[IN]service_query: buffer to frame service query
  *
  *  \param[IN]query_count: buffer postion
  *
  *  \param[IN]cmdc_req_params: contains info to frame query
  *
  *  \param[IN/OUT]cond_flag: used to add AND/OR in sql query
  *
  *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddItemsToServiceQuery(UBYTE *service_query, USHORT *query_count,
                                                CMDC_REQUEST *cmdc_req_params,BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddItemsToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(service_query, '\0', MAX_QUERY_SIZE);
#ifdef GENRE_SUPPORT_ENABLE
    if(!cmdc_req_params->is_genre)
    {
        *query_count += sprintf(service_query + *query_count,
            " %s %s ON Service.s_lcn= genre.s_lcn ",
            LEFT_JOIN, GENRE_TABLE_NAME);
    }
    else
    {
        status = AddGenreFiltersToServiceQuery(service_query, query_count,
            cmdc_req_params->filters, cmdc_req_params->filter_count, cond_flag);
    }
#endif /* GENRE_SUPPORT_ENABLE */

    /* Validationg new service bit in systemflags */
    *query_count += AddConditionToQuery((service_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf(service_query + *query_count,
        " (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" ");

    if(cmdc_req_params->filter_count != 0)
    {
        status = AddFiltersToServiceQuery(service_query, query_count,
            cmdc_req_params->filters, cmdc_req_params->filter_count, cond_flag);
    }

    if(SYSTEM_STATUS_IS_OK(status) &&
        cmdc_req_params->search_criteria.parameter_name &&
        cmdc_req_params->search_criteria.parameter_value)
    {
        *query_count += AddSearchCriterianToQuery(&(cmdc_req_params->search_criteria),
                                        service_query+*query_count, cond_flag);
    }

    if (SYSTEM_STATUS_IS_OK(status) &&
        cmdc_req_params->service_delivery_type)
    {
        *query_count += AddServiceDeliveryTypeToQuery(cmdc_req_params->service_delivery_type,
                service_query+*query_count, cond_flag);
    }

    if(SYSTEM_STATUS_IS_OK(status) &&
        cmdc_req_params->service_id_list)
    {
        *query_count += AddServiceIdsToQuery(cmdc_req_params->service_id_list,
                service_query+*query_count,cond_flag);
    }

    if(SYSTEM_STATUS_IS_OK(status) &&
        cmdc_req_params->is_playable)
    {
        *query_count += AddIsPlayableToServiceQuery(TRUE, service_query + *query_count, cond_flag);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* incase of sort type and direction, direction has higher priority */
        if(cmdc_req_params->direction != CMDC_SORT_DIR_UNDEF)
            cmdc_req_params->sort_order.sort_dir = cmdc_req_params->direction;

#ifdef GENRE_SUPPORT_ENABLE
        *query_count += sprintf(service_query + *query_count,
            " GROUP BY service.s_lcn");
#endif /* GENRE_SUPPORT_ENABLE */

    }
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("SERVICE WHERE CONDITION QUERY : \n%s\n", service_query));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddNumberOfRecordsToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief Adding offset to query
 *
 *  \param[IN]count: count for query
 *
 *  \param[IN]locator: locator for query
 *
 *  \param[IN]offset: offset for query
 *
 *  \param[OUT]service_query: buffer to store service query
 *
 *
 *  \return
 *
 *****************************************************************************/
static USHORT AddNumberOfRecordsToServiceQuery(USHORT count, ULONG locator,
                                                USHORT offset ,UBYTE *service_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT  query_count = 0;
    LONG local_offset=0;

    DIAG_DECLARE_FUNCTION("AddNumberOfRecordsToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* no of records, check locator and skipindex field */
    if (!count )
    {
        query_count += sprintf((service_query+query_count), " LIMIT %d", COUNT_FOR_ALL_RECORDS_IN_DB);
    }
    else
    {
        local_offset = offset + locator;
        query_count += sprintf((service_query+query_count), " LIMIT %d, %d", local_offset, count);
    }



    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddServiceIdsToQuery
 *****************************************************************************/
 /*!
 *  \brief  adding service ids to query
 *
 *  \param[IN]service_id_list: string sontains serviceid list
 *
 *  \param[IN/OUT]query: query buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddServiceIdsToQuery( UBYTE *service_id_list,
                                            UBYTE *query,
                                            BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_cnt = 0;
    USHORT src_index = 0;
    USHORT no_of_iterations = 0;
    USHORT triplet_cnt = 0;
    UBYTE temp_str[MAX_TEMP_STRING_LENGTH] = {0};
    UBYTE *temp_triplet_str = NULL;
    LOCATOR locator = {LOCATOR_TYPE_DVB_SERVICE, 0};
    BOOLEAN first_item = FALSE;

    DIAG_DECLARE_FUNCTION("AddServiceIdsToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    temp_triplet_str = (UBYTE*)DPA_JSON_Malloc(MAX_SERVICE_IDS_LENGTH);

    if (!temp_triplet_str)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while allocating memory"));
        return query_cnt;
    }

    /* Add the WHERE clause */
    query_cnt += AddConditionToQuery(query, cond_flag, ADD_AND);

    /* Add the condition of the WHERE clause */
    query_cnt += sprintf((query+query_cnt), " "DB_FIELD_SERVICE_ID " IN (");

    /* Seperating each dvb uri's from the list and placing double quotos around each dvb uri */
    for(no_of_iterations=0;service_id_list[src_index];no_of_iterations++)
    {
        src_index += DPA_JSON_UTIL_GetWordFromPath(service_id_list+src_index, temp_str, COMMA_DELIMITER);
        if(!STRCMP(temp_str,""))
        {
            /* Checking for serviceID if it is dvb: then we will hold it temporarily
            in local array at last we will add it to SQL buffer other wise we will
            add directly to SQL query array buffer */
            if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetLocatorFromDVBUrl(
                        temp_str, &locator)))
            {
                if (triplet_cnt)
                {
                    triplet_cnt += sprintf(temp_triplet_str+triplet_cnt, ",");
                }
                triplet_cnt += sprintf((temp_triplet_str+triplet_cnt),
                                   "%lld", FORM_TRIPLET(
                                   locator.loc.srv_ref.original_network_id,
                                   locator.loc.srv_ref.transport_stream_id,
                                   locator.loc.srv_ref.service_id));
            }
            else
            {
                if(first_item)
                {
                    query_cnt += sprintf(query+query_cnt,",");
                }
                else
                {
                    first_item = TRUE;
                }
                query_cnt += sprintf(query+query_cnt,"\"%s\"",temp_str);
            }
        }
    }

    query_cnt += sprintf(query+query_cnt,") ");
    if (temp_triplet_str[0])
    {
        query_cnt += sprintf(query+query_cnt, " OR "DB_FIELD_SERVICETRIPLET" IN (%s) ",
            temp_triplet_str);
    }

    if (DP_API_STATUS_OK != DPA_JSON_Free(temp_triplet_str))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while freeing memory"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_cnt;
}

/*****************************************************************************
 *  Function Name : AddFiltersToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding filters to service query
 *
 *  \param[IN]service_query: buffer for service query
 *
 *  \param[IN]query_count: position in buffer
 *
 *  \param[IN]filter_params: structe contains filters input
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddFiltersToServiceQuery(UBYTE *service_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                USHORT filter_count,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT filter_index = 0;

    DIAG_DECLARE_FUNCTION("AddFiltersToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(filter_index=0; filter_index < filter_count; filter_index++)
    {
        if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_SERVICE_TYPE)
        {
            if(DP_API_STATUS_OK != (status = AddTypeFiltersToServiceQuery(service_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("AddTypeFiltersToServiceQuery failed at AddFiltersToServiceQuery "));
                break;
            }
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_ADULT_FLAG)
        {
            if(DP_API_STATUS_OK != (status = AddAdultFiltersToServiceQuery(service_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("AddAdultFiltersToServiceQuery failed at AddFiltersToServiceQuery "));
                break;
            }
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_THIRD_PARTY_SERVICE_FLAG)
        {
            if(DP_API_STATUS_OK != (status = AddThirdPartyFiltersToServiceQuery(service_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("AddThirdPartyFiltersToServiceQuery failed at AddFiltersToServiceQuery "));
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddGenreFiltersToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding genre filters to service query
 *
 *  \param[IN]service_query: buffer for service query
 *
 *  \param[IN]query_count: position in buffer
 *
 *  \param[IN]filter_params: structe contains filters input
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddGenreFiltersToServiceQuery(UBYTE *service_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                USHORT filter_count,
                                                BOOLEAN *cond_flag)
{
    USHORT genre_index =0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT filter_index = 0;

    DIAG_DECLARE_FUNCTION("AddGenreFiltersToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(filter_index=0; filter_index < filter_count; filter_index++)
    {
        if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_SERVICE_GENRE)
        {
            break;
        }
    }

    *query_count += sprintf(service_query + *query_count,
        " %s (SELECT s_lcn AS g_lcn, s_genre FROM %s WHERE s_lcn IN (SELECT s_lcn FROM genre WHERE s_genre IN ",
        INNER_JOIN, GENRE_TABLE_NAME);

    *query_count += sprintf((service_query+(*query_count)), " ( ");
    for(genre_index=0;genre_index<filter_params[filter_index].filter.genre_list_type.genre_type_count;genre_index++)
    {
        if (genre_index)
        {
            *query_count += sprintf((service_query+(*query_count)), ",");
        }
        *query_count += sprintf((service_query+(*query_count)), " %d ",
                                        filter_params[filter_index].filter.genre_list_type.genre_list[genre_index]);
    }
    *query_count += sprintf((service_query+(*query_count)), " ) ");

    *query_count += sprintf(service_query + *query_count, ")) ON service.s_lcn=g_lcn");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddTypeFiltersToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding type filters to service query
 *
 *  \param[IN]service_query: buffer for service query
 *
 *  \param[IN]query_count: position in buffer
 *
 *  \param[IN]filter_params: structe contains filters input
 *
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddTypeFiltersToServiceQuery(UBYTE *service_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    USHORT type_index =0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddTypeFiltersToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((service_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf((service_query+(*query_count)), " ( ");
    for(type_index=0;type_index<filter_params->filter.service_type_info.service_type_count;type_index++)
    {
        if (type_index)
        {
            *query_count += AddConditionToQuery((service_query+(*query_count)), cond_flag, ADD_OR);
        }
        *query_count += sprintf((service_query+(*query_count)), " ("DB_FIELD_TYPE" = %d) ",
                                            filter_params->filter.service_type_info.service_type[type_index]);
    }
    *query_count += sprintf((service_query+(*query_count)), " ) ");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddAdultFiltersToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding Adult filters to service query
 *
 *  \param[IN]service_query: buffer for service query
 *
 *  \param[IN]query_count: position in buffer
 *
 *  \param[IN]filter_params: structe contains filters input
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddAdultFiltersToServiceQuery(UBYTE *service_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddAdultFiltersToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((service_query+(*query_count)), cond_flag, ADD_AND);

    if(filter_params->filter.adult_filter == TRUE)
    {
        *query_count += sprintf((service_query+(*query_count)),
                            " ("DB_FIELD_SYSTEM_FLAGS">>22&1) = %d ",TRUE);
    }
    else if(filter_params->filter.adult_filter == FALSE)
    {
        *query_count += sprintf((service_query+(*query_count)),
                            " ("DB_FIELD_SYSTEM_FLAGS">>22&1) = %d ",FALSE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddThirdPartyFiltersToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding third party filters to service query
 *
 *  \param[IN]service_query: buffer for service query
 *
 *  \param[IN]query_count: position in buffer
 *
 *  \param[IN]filter_params: structe contains filters input
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddThirdPartyFiltersToServiceQuery(UBYTE *service_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT third_party_query_val = 0;

    DIAG_DECLARE_FUNCTION("AddThirdPartyFiltersToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Check if 3rd flag is SET if not default value [0] is already assigned to third_paty_query_val*/
    if(filter_params->filter.third_party_service_filter == TRUE)
    {
        third_party_query_val = BIT_IN_3RD_PARTY_SERVICE;
    }

    *query_count += AddConditionToQuery((service_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf((service_query+(*query_count)),
        " ("DB_FIELD_SYSTEM_FLAGS" & "GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_SERVICE)" ) = %u ",
            third_party_query_val);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddSearchCriterianToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]search_criteria: structure contains search criteria
 *
 *  \param[IN]query: buffer to store query
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddSearchCriterianToQuery(CMDC_SEARCH_CRITERIA* search_criteria,
                                                UBYTE *query,
                                                BOOLEAN *cond_flag)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddSearchCriterianToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ( (search_criteria->parameter_name) && (search_criteria->parameter_value) )
    {
        if (STRCMP(search_criteria->parameter_name, PARAM_SEARCH_BY_DESCRIPTION))
        {
            query_count = AddSearchParamToQuery(search_criteria,DB_FIELD_DESCRIPTION,query,cond_flag);
        }
        else if(STRCMP(search_criteria->parameter_name, PARAM_SEARCH_BY_NAME))
        {
            query_count = AddSearchParamToQuery(search_criteria,DB_FIELD_NAME,query,cond_flag);
        }
        else if(STRCMP(search_criteria->parameter_name, PARAM_SEARCH_BY_EVENTTITLE))
        {
            query_count = AddSearchParamToQuery(search_criteria,DB_FIELD_EVENT_NAME,query,cond_flag);
        }
        else if(STRCMP(search_criteria->parameter_name, PARAM_SEARCH_BY_SYNOPSIS))
        {
            query_count = AddSearchParamToQuery(search_criteria,DB_FIELD_EVENT_SYNP,query,cond_flag);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddSearchParamToQuery
 *****************************************************************************/
 /*!
 *  \brief adding search params
 *
 *  \param[IN]search_criteria: structure contains search criteria
 *
 *  \param[IN]param_name: param name
 *
 *  \param[OUT]service_query: buffer to store query
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddSearchParamToQuery(CMDC_SEARCH_CRITERIA* search_criteria,
                                                UBYTE *param_name,
                                                UBYTE *service_query,
                                                BOOLEAN *cond_flag)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddSearchParamToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (STRCMP(search_criteria->search_type, PARAM_SEARCH_Q))
    {
        query_count += AddConditionToQuery((service_query+query_count), cond_flag, ADD_AND);
        query_count += sprintf((service_query+query_count),
                                "%s LIKE \'%c%s%c\' ",
                                param_name,'%',search_criteria->parameter_value , '%');
    }
    else if (STRCMP(search_criteria->search_type, PARAM_SEARCH_QS))
    {
        query_count += AddConditionToQuery((service_query+query_count), cond_flag, ADD_AND);
        query_count += sprintf((service_query+query_count),
                                "%s LIKE \'%s%c\' ",
                                param_name,search_criteria->parameter_value , '%');
    }
    else if (STRCMP(search_criteria->search_type, PARAM_SEARCH_CRITERION))
    {
        query_count += AddConditionToQuery((service_query+query_count), cond_flag, ADD_AND);
        query_count += sprintf((service_query+query_count),
                                "%s LIKE \'%c %s %c\'  OR %s LIKE \'%s %c\'  OR %s LIKE \'%c %s\' ",
                                param_name,'%',search_criteria->parameter_value,'%',param_name,
                                search_criteria->parameter_value,'%',param_name,'%',search_criteria->parameter_value);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddServiceDeliveryTypeToQuery
 *****************************************************************************/
 /*!
 *  \brief adding service delivery tpe
 *
 *  \param[IN]service_del_type: structure contains service del type
 *
 *  \param[IN]query: buffer to frame sql query
 *
 *  \param[OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddServiceDeliveryTypeToQuery(USHORT service_del_type, UBYTE *query,
                                                BOOLEAN *cond_flag)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddServiceDeliveryTypeToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* serviceDeliveryType */
    if (service_del_type > 0)
    {
        query_count += AddConditionToQuery((query+query_count), cond_flag, ADD_AND);
        query_count += sprintf((query+query_count),
                                " "DB_FIELD_DELIVERY_TYPE" = %d ",
                                service_del_type);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddOrderByToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding order by to query
 *
 *  \param[IN] service_query: buufer to store sql query
 *
 *  \param[IN]sort_order: structure contains order
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddOrderByToServiceQuery(UBYTE *service_query , CMDC_SORT_ORDER *sort_order)
{
    USHORT query_count =0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddOrderByToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(sort_order->sort_type == CMDC_SORT_BY_NAME)
    {
        query_count += sprintf((service_query+query_count), " ORDER BY "DB_FIELD_NAME);
    }
    else if(sort_order->sort_type == CMDC_SORT_SERVICE_ORDER)
    {
        query_count += sprintf((service_query+query_count), " ORDER BY "DB_FIELD_DISPLAY_ORDER);
    }
    else if(sort_order->sort_type == CMDC_SORT_BY_CH_NUM)
    {
        query_count += sprintf((service_query+query_count), " ORDER BY "DB_FIELD_LCN);
    }
    else if(sort_order->sort_type == CMDC_SORT_SERVICE_TYPE)
    {
        query_count += sprintf((service_query+query_count), " ORDER BY "DB_FIELD_TYPE);
    }
    if (sort_order->sort_dir == CMDC_SORT_DIR_ASC)
        query_count += sprintf((service_query+query_count), " ASC ");
    else if (sort_order->sort_dir == CMDC_SORT_DIR_DEC)
        query_count += sprintf((service_query+query_count), " DESC ");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddDirectionToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding direction to query
 *
 *  \param[IN]ascending: order info
 *
 *
 *  \param[OUT]service_query: buffer to store order info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddDirectionToServiceQuery( BOOLEAN ascending,
                                        UBYTE *service_query)
{
    USHORT  query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddDirectionToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (ascending)
        query_count += sprintf((service_query+query_count), " ASC ");
    else
        query_count += sprintf((service_query+query_count), " DESC ");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddIsPlayableToServiceQuery
 *****************************************************************************/
 /*!
 *  \brief adding is playable
 *
 *  \param[IN]is_playable: flag to telll is playable or not
 *
 *  \param[IN]service_query: buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return
 *
 *****************************************************************************/
static USHORT AddIsPlayableToServiceQuery(BOOLEAN is_playable,UBYTE *service_query, BOOLEAN *cond_flag)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddIsPlayableToServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* isPlayable */
    if (is_playable)
    {
        query_count += AddConditionToQuery((service_query+query_count), cond_flag, ADD_AND);
        query_count += sprintf((service_query+query_count), " (("DB_FIELD_SYSTEM_FLAGS">>24)&1) = 1 ");
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddServiceTripletToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding items to content query
 *
 *  \param[IN]cmdc_req_params: structure contains req params
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[IN]query_count: buffer position
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static USHORT AddServiceTripletToContentQuery(SERVICE_ID_AND_TRIPLET_INFO *srv_triplet_info,
                                                UBYTE *query,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_cnt = 0;
    USHORT loop_index = 0;

    DIAG_DECLARE_FUNCTION("AddServiceTripletToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Add the WHERE clause */
    query_cnt += AddConditionToQuery(query, cond_flag, ADD_AND);

    /* Add the condition of the WHERE clause */
    query_cnt += sprintf((query+query_cnt), " ((MY_ROWID)>>16) IN (");

    /* Seperating each dvb uri's from the list and placing double quotos around each dvb uri */
    for(loop_index=0; loop_index < srv_triplet_info->service_id_count ;loop_index++)
    {
        if(loop_index)
            query_cnt += sprintf(query+query_cnt,",");
        query_cnt += sprintf(query+query_cnt,"%llu", srv_triplet_info->service_triplet[loop_index]);
    }

    query_cnt += sprintf(query+query_cnt,") ");

    return query_cnt;
}


/*****************************************************************************
 *  Function Name : AddItemsToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding items to content query
 *
 *  \param[IN]cmdc_req_params: structure contains req params
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[IN]query_count: buffer position
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddItemsToContentQuery(UBYTE *content_query,
                                        USHORT *query_count,
                                        CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN cond_flag = FALSE;

    DIAG_DECLARE_FUNCTION("AddItemsToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(content_query, '\0', MAX_QUERY_SIZE);
    if(cmdc_req_params->filter_count != 0)
    {
        status = AddFiltersToContentQuery(content_query, query_count,
            cmdc_req_params->filters, cmdc_req_params->filter_count, &cond_flag);
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Add DB name specific queries*/
        if(cmdc_req_params->content_list.start_time &&
            cmdc_req_params->content_list.end_time)
        {
            *query_count += AddTimeWindowToContentQuery(
                    (content_query+*query_count),
                    &cond_flag,
                    cmdc_req_params->content_list.start_time,
                    cmdc_req_params->content_list.end_time);
        }

        if (cmdc_req_params->triplet_srv_id_info.service_id_count)
        {
            *query_count += AddServiceTripletToContentQuery(&cmdc_req_params->triplet_srv_id_info,
                                    content_query+*query_count, &cond_flag);
        }

        if(cmdc_req_params->search_criteria.parameter_name &&
            cmdc_req_params->search_criteria.parameter_value)
        {
            *query_count += AddSearchCriterianToQuery(&(cmdc_req_params->search_criteria),
                                            content_query+*query_count, &cond_flag);
        }

        if (cmdc_req_params->service_delivery_type)
        {
            *query_count += AddServiceDeliveryTypeToQuery(cmdc_req_params->service_delivery_type,
                    content_query+*query_count, &cond_flag);
        }

        if(cmdc_req_params->is_genre)
        {
            *query_count += AddGenreToContentQuery(cmdc_req_params->content_list.genre,
                                                        cmdc_req_params->content_list.sub_genre,
                                                        content_query + *query_count, &cond_flag);
        }
        if(cmdc_req_params->content_list.parental_rating != (USHORT)INVALID_VALUE)
        {
            *query_count += AddParentalRatingToContentQuery(cmdc_req_params->content_list.parental_rating,
                                                        content_query + *query_count, &cond_flag);
        }

        if(cmdc_req_params->content_list.group_id != (USHORT)INVALID_VALUE)
        {
            *query_count += AddGroupIdToContentQuery(cmdc_req_params->content_list.group_id,
                                                        content_query + *query_count, &cond_flag);
        }

        if(cmdc_req_params->content_list.jump_str)
        {
            *query_count += AddJumpToContentQuery(cmdc_req_params->content_list.jump_str,
                                                        content_query + *query_count, &cond_flag);

            DPA_JSON_Free(cmdc_req_params->content_list.jump_str);
            cmdc_req_params->content_list.jump_str = NULL;
        }

        /* incase of sort type and direction, direction has higher priority */
        if(cmdc_req_params->direction != CMDC_SORT_DIR_UNDEF)
        {
            cmdc_req_params->sort_order.sort_dir = cmdc_req_params->direction;
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("CONTENT WHERE CONDITION QUERY : \n %s \n",content_query));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
 *  Function Name : AddFiltersToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding filter to content query
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[IN]query_count: buffer position
 *
 *  \param[OUT]filter_params: filter params
 *
 *  \param[OUT] filter_count: number of filters
 *
 *  \param[IN/OUT] cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddFiltersToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                USHORT filter_count,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT filter_index = 0;

    DIAG_DECLARE_FUNCTION("AddFiltersToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(filter_index=0; filter_index < filter_count; filter_index++)
    {
        if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_ADULT_FLAG)
        {
            AddAdultFilterToContentQuery(content_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag);
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_CONTENT_DURATION)
        {
            AddDurationFilterToContentQuery(content_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag);
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_CONTENT_GROUPTYPE)
        {
            AddGroupTypeFilterToContentQuery(content_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag);
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_CONTENT_SERIESID)
        {
            AddSeriesIdFilterToContentQuery(content_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag);
        }
        else if (filter_params[filter_index].tag == CMDC_REQUEST_FILTER_CONTENT_SOURCE)
        {
            AddSourceFilterToContentQuery(content_query, query_count,
                                            &filter_params[filter_index],
                                            cond_flag);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddAdultFilterToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding filters
 *
 *  \param[OUT]content_query: buffer
 *
 *  \param[OUT]query_count: buffer position
 *
 *  \param[IN]filter_params: structure contains input info
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddAdultFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddAdultFilterToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);

    if(filter_params->filter.adult_filter == TRUE)
    {
        *query_count += sprintf((content_query+(*query_count)),
                            " ("DB_FIELD_EVENT_FLAGS">>1&1) = %d ",TRUE);
    }
    else if(filter_params->filter.adult_filter == FALSE)
    {
        *query_count += sprintf((content_query+(*query_count)),
                            " ("DB_FIELD_EVENT_FLAGS">>1&1) = %d ",FALSE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddDurationFilterToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding duration to content query
 *
 *  \param[IN]filter_params: structure contains input
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[OUT]query_count: buffer position
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddDurationFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddDurationFilterToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf((content_query+(*query_count)),
                      " ("DB_FIELD_EVENT_DURATION" = %d) ",filter_params->filter.content_filter.duration);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddGroupTypeFilterToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding group type filter to content query
 *
 *  \param[IN]filter_params: structure contains input
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[OUT]query_count: buffer position
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddGroupTypeFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddGroupTypeFilterToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);

    /*only series and push are supported based on Evolution usecase*/
    if(filter_params->filter.content_filter.group_type == CMDC_CONTENT_GROUP_TYPE_SERIES)
    {
        *query_count += sprintf((content_query+(*query_count)),
                          " ( ("DB_FIELD_EVENT_GROUP_TYPE "&%d)>>%d = 1) ",SERIES_MASK,SERIES_SHIFT);
    }
    else if(filter_params->filter.content_filter.group_type == CMDC_CONTENT_GROUP_TYPE_PUSH)
    {
        *query_count += sprintf((content_query+(*query_count)),
                          " ( ("DB_FIELD_EVENT_GROUP_TYPE "&%d)>>%d = 1) ",PUSH_MASK,PUSH_SHIFT);
    }
    else if(filter_params->filter.content_filter.group_type == CMDC_CONTENT_GROUP_TYPE_SHOW)
    {
    }
    else if(filter_params->filter.content_filter.group_type == CMDC_CONTENT_GROUP_TYPE_PRESENTATION)
    {
    }
    else if(filter_params->filter.content_filter.group_type == CMDC_CONTENT_GROUP_TYPE_SPLITEVENT)
    {
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddSeriesIdFilterToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding seriesid type filter to content query
 *
 *  \param[IN]filter_params: structure contains input
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[OUT]query_count: buffer position
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddSeriesIdFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddSeriesIdFilterToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf((content_query+(*query_count)),
                      "( (("DB_FIELD_EVENT_GROUP_TYPE "&%d)>>%d  = 1) ",SERIES_MASK,SERIES_SHIFT);
    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);
    *query_count += sprintf((content_query+(*query_count)),
                      " "DB_FIELD_EVENT_GROUP_ID" = %d) ",filter_params->filter.content_filter.series_id);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddSourceFilterToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding source type filter to content query
 *
 *  \param[IN]filter_params: structure contains input
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[OUT]query_count: buffer position
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS AddSourceFilterToContentQuery(UBYTE *content_query,
                                                USHORT *query_count,
                                                CMDC_REQUEST_FILTER *filter_params,
                                                BOOLEAN *cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AddSourceFilterToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *query_count += AddConditionToQuery((content_query+(*query_count)), cond_flag, ADD_AND);

     /*only source type 'group' and 'ltv' are supported based on Evolution usecase*/
    if(filter_params->filter.content_filter.source == CMDC_CONTENT_SOURCE_TYPE_GROUP)
    {
        /*source type 'group' lists series events*/
        *query_count += sprintf((content_query+(*query_count)),
                          " (("DB_FIELD_EVENT_GROUP_TYPE "&%d)>>%d  = 1) ",SERIES_MASK,SERIES_SHIFT);
    }
    else if(filter_params->filter.content_filter.source == CMDC_CONTENT_SOURCE_TYPE_LTV)
    {
        /*source type 'ltv' lists events other than series events*/
        *query_count += sprintf((content_query+(*query_count)),
                          " (("DB_FIELD_EVENT_GROUP_TYPE"&%d)>>%d  != 1) ",SERIES_MASK,SERIES_SHIFT);
    }
    else if(filter_params->filter.content_filter.source == CMDC_CONTENT_SOURCE_TYPE_VOD)
    {

    }
    else if(filter_params->filter.content_filter.source == CMDC_CONTENT_SOURCE_TYPE_WIDGET)
    {

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddOrderByToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding order by to content query
 *
 *  \param[IN]start_day_offset: day offser of db start
 *
 *  \param[IN]sort_order: contains sort order
 *
 *  \param[OUT] content_query: buffer
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddOrderByToContentQuery(ULONG start_day_offset,
                                       UBYTE *content_query,
                                       CMDC_SORT_ORDER *sort_order)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION("AddOrderByToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(sort_order->sort_type == CMDC_SORT_BY_CONTENT_BDT)
    {
        /* Order by event start time */
        query_count += sprintf((content_query+query_count),
            " ORDER BY (((%lu - 40587) * 86400) + (((MY_ROWID & 65535))*60)), "
            DB_FIELD_EVENT_NAME, start_day_offset);
    }
    else if(sort_order->sort_type == CMDC_SORT_BY_CONTENT_GROUPORDER)
    {
        query_count += sprintf((content_query+query_count),
            " ORDER BY "DB_FIELD_EVENT_GROUP_ID", "DB_FIELD_EVENT_NAME);
    }
    else /* if(sort_order->sort_type == CMDC_SORT_BY_NAME) */
    {
        query_count += sprintf((content_query+query_count),
            " ORDER BY "DB_FIELD_EVENT_NAME);
    }

    if (sort_order->sort_dir == CMDC_SORT_DIR_ASC)
    {
        query_count += sprintf((content_query+query_count), " ASC ");
    }
    else if (sort_order->sort_dir == CMDC_SORT_DIR_DEC)
    {
        query_count += sprintf((content_query+query_count), " DESC ");
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddNumberOfRecordsToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding number of records
 *
 *  \param[IN]count: no of records
 *
 *  \param[IN]locator: locator of record
 *
 *  \param[IN]offset: offset of record
 *
 *  \param[OUT]content_query: buffer
 *
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddNumberOfRecordsToContentQuery(USHORT count,
                                        ULONG locator,
                                                USHORT offset ,
                                                UBYTE *content_query)
{
    USHORT  query_count = 0;
    ULONG local_count=0;

    DIAG_DECLARE_FUNCTION("AddNumberOfRecordsToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!count)
    {
        local_count = COUNT_FOR_ALL_RECORDS_IN_DB;
    }
    else
    {
        local_count = count;
    }

    /*
        locator offset and DB affset are different to change locator offset to DB offset
        we are doing -1.
    */
    if (locator)
    {
        offset += locator-1;
    }

    query_count += sprintf((content_query+query_count), " LIMIT %d OFFSET %d", local_count, offset);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddGenreToContentQuery
 *****************************************************************************/
 /*!
 *  \brief add ggenre to content query
 *
 *  \param[IN]genre: genre
 *
 *  \param[IN]sub_genre: sub genre
 *
 *  \param[OUT]content_query: buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddGenreToContentQuery( USHORT genre,
                                     USHORT sub_genre,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION("AddGenreToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);
    query_count += sprintf((content_query+query_count), "(" DB_FIELD_EVENT_GENRE " = %d ", genre);
    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);
    query_count += sprintf((content_query+query_count), DB_FIELD_EVENT_SUBGENRE " = %d ) ", sub_genre);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}


/*****************************************************************************
 *  Function Name : AddParentalRatingToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding parental rating
 *
 *  \param[IN] parental_rating: structure
 *
 *  \param[OUT] content_query: buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddParentalRatingToContentQuery( USHORT parental_rating,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION("AddParentalRatingToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);
    query_count += sprintf((content_query+query_count), "(" DB_FIELD_EVENT_PARENTAL_RATING " = %d ) ", parental_rating);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddGroupIdToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding group id to content query
 *
 *  \param[IN]group_id: group id
 *
 *  \param[OUT]content_query: buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddGroupIdToContentQuery( USHORT group_id,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION("AddGroupIdToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);
    query_count += sprintf((content_query+query_count), "(" DB_FIELD_EVENT_GROUP_ID " = %d ) ", group_id);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
 *  Function Name : AddTimeWindowToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding window duration to query
 *
 *  \param[IN]content_query: buffer
 *
 *  \param[IN/OUT]cond_flag: used to add AND/OR in sql qury
 *
 *  \param[IN]window_start_time: window_start_time
 *
 *  \param[IN]window_end_time: window_end_time
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddTimeWindowToContentQuery(UBYTE *content_query,
                                          BOOLEAN *cond_flag,
                                          unsigned long long window_start_time,
                                          unsigned long long window_end_time)
{
    USHORT query_count =0;
    ULONG start_day_offset = 0;

    DIAG_DECLARE_FUNCTION("AddTimeWindowToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (OK != DBE_GetEITStartDay(&start_day_offset))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("AddTimeWindowToContentQuery: DBE_GetEITStartDay failed.."));
    }
    else
    {
    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);

    query_count += sprintf((content_query+query_count),
                "%llu >= (((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) AND "
                "%llu < ((((%lu - 40587) * 86400) + (((MY_ROWID)&65535)*60)) + " DB_FIELD_EVENT_DURATION ")",
                window_end_time, start_day_offset,
                window_start_time, start_day_offset );
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}


/*****************************************************************************
 *  Function Name : AddJumpToContentQuery
 *****************************************************************************/
 /*!
 *  \brief adding jump to cond query
 *
 *  \param[IN]jump_str: postion to jump
 *
 *  \param[IN]content_query: buffer position
 *
 *  \param[OUT]cond_flag: used to add AND/OR in sql qury
 *
 *
 *  \return
 *
 *****************************************************************************/
static USHORT AddJumpToContentQuery( UBYTE* jump_str,
                                            UBYTE *content_query,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION("AddJumpToContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((content_query+query_count), cond_flag, ADD_AND);
    query_count += sprintf((content_query+query_count), "(" DB_FIELD_EVENT_NAME " >= '%s' ) ", jump_str);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
 *  Function Name : CalculateQueryOffsetandCount
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS CalculateQueryOffsets(CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                                  CMDC_REQUEST* cmdc_req_params,
                                                  QUERY_OFFSETS *query_offsets,
                                                  CMDC_REQUEST_TYPE req_type)

{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SHORT start_index = 0;

    DIAG_DECLARE_FUNCTION("CalculateQueryOffsetandCount");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("LOC[%d], SI[%d] REQCOUNT[%u] TOTALCOUNT[%u] DIR(1=FORWARD, 2=BACKWARD)[%d]\n",
                                cmdc_json_cbk->locator_index, cmdc_json_cbk->skip_index, cmdc_req_params->count,
                                cmdc_json_cbk->json_resp_cbk.count, cmdc_req_params->direction));

    query_offsets->offset_1 = INVALID_ID;
    query_offsets->offset_2 = INVALID_ID;
    query_offsets->count_1 = INVALID_ID;
    query_offsets->count_2 = INVALID_ID;

    /*

    cmdc_json_cbk->json_resp_cbk.count : total count from database
    cmdc_req_params->count : no of items requested by user
    cmdc_json_cbk->locator, cmdc_json_cbk->skip_index : start index to query.
    */

    /*
        If request count is greater than total count then take total count as request count.
        of if total count is less than default count then take total count.
        In above both cases we have less number of records in DB than requested,
        so take minimum value only
    */
    if (cmdc_req_params->count > cmdc_json_cbk->json_resp_cbk.count ||
        cmdc_json_cbk->json_resp_cbk.count < DEFAULT_COUNT)
    {
        cmdc_req_params->count = cmdc_json_cbk->json_resp_cbk.count;
    }
    /*
        If request count is 0 then insert default count.
    */
    else if (!cmdc_req_params->count)
    {
        cmdc_req_params->count = DEFAULT_COUNT;
    }


    /* For reverse direction */
    if (cmdc_req_params->direction == CMDC_SORT_DIR_DEC)
    {
        start_index = cmdc_json_cbk->locator_index - cmdc_json_cbk->skip_index;
        /*
            (index - count) resides in boundary then single query is enough.
            e.g., (20(locator) - 5(skipindex)) - 10(count) > 0
        */
        if ((SHORT)(start_index - cmdc_req_params->count) > 0)
        {
            query_offsets->offset_1 = start_index - cmdc_req_params->count;
            query_offsets->count_1 = cmdc_req_params->count;
            cmdc_json_cbk->locator_index = query_offsets->offset_1 + query_offsets->count_1;
        }
        /*
            (index - count) completely out of boundary then single query is enough.
            e.g., (0(locator) - 0(skipindex)) - 10(count) < 0
        */
        else if ((SHORT)(start_index <= 0)) // start_index <= 0 &&
        {
            query_offsets->offset_1 = cmdc_json_cbk->json_resp_cbk.count + (start_index - cmdc_req_params->count);
            query_offsets->count_1 = cmdc_req_params->count;
            cmdc_json_cbk->locator_index = query_offsets->offset_1 + query_offsets->count_1;
        }
        /*
            (index - count) is partially out of boundary then multiple queries has to be run
            e.g., (20(locator) - 10(skipindex)) + 20(count)
        */
        else
        {
            query_offsets->offset_1 = 0;
            query_offsets->count_1 = start_index;

            if (req_type == CMDC_REQ_TYPE_CONTENT && cmdc_req_params->is_carousel)
            {
                query_offsets->offset_2 =
                    cmdc_json_cbk->json_resp_cbk.count + (start_index - cmdc_req_params->count);
                query_offsets->count_2 =
                    cmdc_req_params->count - start_index;
            }
            cmdc_json_cbk->locator_index = start_index;
        }
    }
    /* For forward direction */
    else
    {
        if (!cmdc_json_cbk->locator_index)
        {
            cmdc_json_cbk->locator_index = 1;
        }

        start_index = (SHORT)(cmdc_json_cbk->locator_index -1) + cmdc_json_cbk->skip_index;
        /*
            (index + count) resides in boundary then single query is enough.
            e.g., (1(locator) + 1(skipindex)) + 10(count) <= 58(no of records)
        */
        if ((SHORT)start_index + cmdc_req_params->count <= cmdc_json_cbk->json_resp_cbk.count)
        {
            query_offsets->offset_1 = start_index;
            query_offsets->count_1 = cmdc_req_params->count;
            cmdc_json_cbk->locator_index = start_index + 1;
        }
        /*
            (index + count) is completely out of boundary then single query is enough.
            e.g., (45(locator) + 20(skipindex)) + 10(count) <= 58(no of records)
        */
        else if (start_index > (SHORT)cmdc_json_cbk->json_resp_cbk.count)
        {
            query_offsets->offset_1 = (start_index) - cmdc_json_cbk->json_resp_cbk.count;
            query_offsets->count_1 = cmdc_req_params->count;
            cmdc_json_cbk->locator_index = (start_index + 1) - cmdc_json_cbk->json_resp_cbk.count;
        }
        /*
            (index + count) is partially out of boundary then multiple queries has to be run
            e.g., (45(locator) + 10(skipindex)) + 20(count) <= 58(no of records)
        */
        else
        {
            query_offsets->offset_1 = start_index;
            query_offsets->count_1 = cmdc_json_cbk->json_resp_cbk.count - (start_index);

            if (req_type == CMDC_REQ_TYPE_CONTENT && cmdc_req_params->is_carousel)
            {
            query_offsets->offset_2 = 0;
            query_offsets->count_2 = cmdc_req_params->count - (cmdc_json_cbk->json_resp_cbk.count - (start_index));
            }
            cmdc_json_cbk->locator_index = start_index + 1;
        }

    }
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("off1[%d] count1[%d] off2[%d] count2[%d]\n",
                                query_offsets->offset_1, query_offsets->count_1, query_offsets->offset_2, query_offsets->count_2));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return status;
}


/*****************************************************************************
 *  Function Name : PrepareServiceSQLQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS PrepareServiceSQLQuery(const UBYTE* sql_cond_query,
                                                  UBYTE* sql_stmt,
                                                  CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                                  CMDC_REQUEST* cmdc_req_params,
                                                  UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    QUERY_OFFSETS query_offsets = {0};
    UBYTE direction[8] = "";
    BOOLEAN temp_query_flag = FALSE;

    DIAG_DECLARE_FUNCTION("PrepareServiceSQLQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(sql_stmt, '\0', MAX_QUERY_SIZE);
    if (SYSTEM_STATUS_IS_OK(status =
            CalculateQueryOffsets(cmdc_json_cbk, cmdc_req_params, &query_offsets,
            CMDC_REQ_TYPE_SERVICE)))
    {
        if (cmdc_req_params->direction == CMDC_SORT_DIR_DEC)
        {
            strcpy(direction, DESC_ORDER);
        }
        else
        {
            strcpy(direction, ASC_ORDER);
        }

            sprintf(sql_stmt, sql_queries[SQL_SERVICE_QUERY],SERVICE_FIELDS,
                sort_by_type[cmdc_req_params->sort_order.sort_type], SERVICE_TABLE_NAME,
                sql_cond_query, query_offsets.offset_1, query_offsets.count_1, direction);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("CMDC SERVICE SQL QUERY:\n%s\n", sql_stmt));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : AddConditionToQuery
 *****************************************************************************/
 /*!
 *  \brief  adding condition to querty
 *
 *  \param[IN]service_query: buffer
 *
 *  \param[IN]cond_flag: used to add AND/OR in sql qury
 *
 *  \param[OUT]and_or_flag: used to add AND/OR in sql qury
 *
 *
 *  \return buffer position
 *
 *****************************************************************************/
static USHORT AddConditionToQuery(UBYTE *service_query, BOOLEAN *cond_flag, BOOLEAN and_or_flag)
{
    int count = 0;
    if (!*cond_flag)
    {
        count = sprintf(service_query, " WHERE ");
        *cond_flag = TRUE;
    }
    else
    {
        if (and_or_flag)
            count = sprintf(service_query, " AND ");
        else
            count = sprintf(service_query, " OR ");
    }
    return count;
}

/*****************************************************************************
 *  Function Name : GetJsonErrorCodes
 *****************************************************************************/
 /*!
 *  \brief returning JSON error codes
 *
 *  \param[IN]json_err_msg: error info
 *
 *  \param[IN]cmdc_ret_status: error status
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS GetJsonErrorCodes(CMDC_JSON_ERROR_PARAMS *json_err_msg, SYSTEM_STATUS cmdc_ret_status)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE offset = 0;

    DIAG_DECLARE_FUNCTION("GetJsonErrorCodes");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#if 0
    if(cmdc_ret_status == DP_API_STATUS_NOT_OK)
    {
        cmdc_ret_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
#endif

    if(json_err_msg->error_source && json_err_msg->error_code && json_err_msg->error_desc)
    {
        offset += sprintf((json_err_msg->error_desc)+offset," [ ");

        /* EDataUnavailable : "CMDC" data unavailable */
        if(cmdc_ret_status == DP_API_STATUS_NO_DATA)
        {
            json_err_msg->http_code = HTTP_CODE_DATA_UNAVAILABLE;
            strncpy(json_err_msg->error_code,
                JSON_ERROR_CODE_DATA_UNAVAILABLE,
                strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE)] = '\0';

            offset += sprintf((json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                    JSON_ERROR_DESC_CODE_E1000, json_err_msg->error_source, JSON_ERROR_DESC_DATA_UNAVAILABLE);
        }
        /* EBadRequest : invalid parameter : "param_name" */
        else if(cmdc_ret_status == DP_API_STATUS_INVALID_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_BAD_REQUEST;
            strncpy(json_err_msg->error_code,
                JSON_ERROR_CODE_BAD_REQUEST,
                strlen(JSON_ERROR_CODE_BAD_REQUEST));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_BAD_REQUEST)] = '\0';

            offset += sprintf((json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1001, JSON_ERROR_DESC_BAD_REQUEST, json_err_msg->error_source);
        }
        /* EGeneralError : "CMDC" internal error */
        else if(cmdc_ret_status == DP_API_STATUS_INTERNAL_SERVER_ERROR)
        {
            json_err_msg->http_code = HTTP_CODE_INTERNAL_ERROR;
            strncpy(json_err_msg->error_code,
                JSON_ERROR_CODE_GENERAL_ERROR,
                strlen(JSON_ERROR_CODE_GENERAL_ERROR));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_GENERAL_ERROR)] = '\0';

            offset += sprintf((json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                JSON_ERROR_DESC_CODE_E1005, json_err_msg->error_source, JSON_ERROR_DESC_GENERAL_ERROR);
        }
        /* EMissingParameter : mandatory parameter missing "param_name" */
        else if(cmdc_ret_status == DP_API_STATUS_INVALID_MANDATORY_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_MANDATORY_PARAM_MISSING;
            strncpy(json_err_msg->error_code,
                JSON_ERROR_CODE_MANDATORY_FIELD_MISSING,
                strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING)] = '\0';

            offset += sprintf((json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1010, JSON_ERROR_DESC_MANDATORY_FIELD_MISSING, json_err_msg->error_source);
        }

        offset += sprintf((json_err_msg->error_desc)+offset," ] ");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("GetJsonErrorCodes Error Desc - %s \n",json_err_msg->error_desc));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

/*****************************************************************************
*  Function Name : ParseFacetParam
*****************************************************************************/
/*!
*  \brief reading facet params
*
*  \param[IN]param_value: string contains facet info
*
*  \param[IN]param_value_len: length of facet value
*
*  \param[OUT]facet_list: structure to store facet info
*
*
*  \return SYSTEM_STATUS
*
*****************************************************************************/
static SYSTEM_STATUS ParseFacetParam(const UBYTE *param_value,USHORT param_value_len, FACET_REQUEST *facet_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG buff_pos = 0;
    ULONG end_pos = 0;
    ULONG start_pos = 0;
    ULONG broadcast_str_len = strlen(PARAM_FACET_BROADCASTDATETIME);
    UBYTE *ptr = (UBYTE *)param_value + broadcast_str_len;
    UBYTE facet_str[MAX_FACET_STRING_LENGTH] = "";
    UBYTE facet_index = 0;

    DIAG_DECLARE_FUNCTION("ParseFacetParam");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    facet_list->broadcastDateTime_count = 0;
    facet_list->facet_flag = FALSE;
    facet_list->date_time = NULL;
    end_pos = param_value_len - broadcast_str_len;

    if (IS_PARAM_PRESENT(param_value, PARAM_FACET_BROADCASTDATETIME, broadcast_str_len))
    {
        while(buff_pos < end_pos)
        {
            if (ptr[buff_pos] == '~')
            {
                facet_list->broadcastDateTime_count++;
            }
            buff_pos++;
        }
        facet_list->facet_flag = TRUE;
        facet_list->date_time = (FACET_BROADCAST_DATETIME *)
            DPA_JSON_Malloc(sizeof(FACET_BROADCAST_DATETIME)*facet_list->broadcastDateTime_count);
    }

    buff_pos = 0;
    ptr = (UBYTE *)param_value + broadcast_str_len;
    start_pos = 0;

    if (facet_list->date_time && facet_list->facet_flag)
    {
        while(buff_pos <= end_pos)
        {
            if (ptr[buff_pos] == '~')
            {
                strncpy(facet_str, (ptr + start_pos), buff_pos - start_pos);
                facet_str[buff_pos - start_pos] = '\0';
                    facet_list->date_time[facet_index].start_time =
                        DPA_JSON_UTIL_StringToLongLongInt(facet_str);
                start_pos = buff_pos+1;
            }
            else if (ptr[buff_pos] == ',' || buff_pos == end_pos)
            {
                strncpy(facet_str, (ptr + start_pos), buff_pos - start_pos);
                facet_str[buff_pos - start_pos] = '\0';
                    facet_list->date_time[facet_index].end_time =
                        DPA_JSON_UTIL_StringToLongLongInt(facet_str);
                if (facet_list->date_time[facet_index].start_time &&
                        facet_list->date_time[facet_index].end_time)
                {
                    facet_index++;
                }
                else
                {
                    facet_list->broadcastDateTime_count--;
                }
                start_pos = buff_pos+1;
            }
            buff_pos++;
        }
    }

    if (!facet_list->broadcastDateTime_count)
    {
        facet_list->facet_flag = FALSE;
        if (facet_list->date_time)
        {
            DPA_JSON_Free(facet_list->date_time);
        }

    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
*  Function Name : GetContentList
*****************************************************************************/
/*!
*  \brief function to return content list
*
*  \param[IN]cmdc_params: input structure to get info
*
*
*  \return SYSTEM_STATUS
*
*****************************************************************************/
static SYSTEM_STATUS GetContentList(CMDC_PARAMS *cmdc_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    VWS_JSON_Context_t* json =
        (VWS_JSON_Context_t *)cmdc_params->cmdc_json_cbk->json_resp_cbk.json_response;

    DIAG_DECLARE_FUNCTION("GetContentList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (cmdc_params->cmdc_json_cbk->execute_cmdc_request)
    {
        if(!SYSTEM_STATUS_IS_OK(status = PrepareContentListQuery(cmdc_params, SQL_CONTENT_CONTENT_QUERY)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("PrepareContentListQuery Failed with status : %x  ",status));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_ExecuteContentSQLQuery(cmdc_params->cmdc_json_cbk,
                    cmdc_params->sql_stmt, (UBYTE*)cmdc_params->error_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_ExecuteContentSQLQuery - Failed to process the request--[%X]", status));
        }
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("GetContentList - CMDC Content not request --[%X]", status));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json, JSON_FIELD_ITEM_CONTENT)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in GetContentList VWS_JSON_AddItem...\n"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in GetContentList VWS_JSON_StartArray...\n"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in GetContentList VWS_JSON_EndArray...\n"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
*  Function Name : GetFacetList
*****************************************************************************/
/*!
*  \brief getting facet list from cmdc_params
*
*  \param[IN]cmdc_params: structure contains facet info
*
*
*  \return SYSTEM_STATUS
*
*****************************************************************************/
static SYSTEM_STATUS GetFacetList(CMDC_PARAMS *cmdc_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *facet_query = NULL;/* will be removed on optimization */

    DIAG_DECLARE_FUNCTION("GetFacetList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (cmdc_params->cmdc_req_params->facet_list.facet_flag)
    {
        if(NULL == (facet_query = (UBYTE*)DPA_JSON_Malloc(MAX_FACET_QUERY_SIZE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_GetContentList: Malloc Failed for Faceted Query For bytes[%d]", MAX_FACET_QUERY_SIZE));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                            cmdc_params->error_param, INTERNAL_ERROR_SOURCE);
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            PrepareFacetListQuery(facet_query, cmdc_params->sql_cond_stmt,
                                  cmdc_params->cmdc_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed while framing facet broadcast query...\n"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_ExecuteFacetQuery(facet_query, cmdc_params->cmdc_json_cbk,
                                       cmdc_params->error_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed while executing DPA_JSON_ExecuteFacetQuery ...\n"));
        }
    }
    else
    {
        status = VWS_Format_String_Property_To_JSON(
                    cmdc_params->cmdc_json_cbk->json_resp_cbk.json_response,
            JSON_FIELD_FACETS, "null");
    }

    if (facet_query)
    {
        if (SYSTEM_STATUS_IS_OK(DPA_JSON_Free(facet_query)))
        {
            facet_query = NULL;
        }
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

/*****************************************************************************
 *  Function Name : PrepareFacetListQuery
 *****************************************************************************/
 /*!
 *  \brief preparing facet query
 *
 *  \param[IN]sql_stmt: buffer containing facet sql query
 *
 *  \param[IN]cmdc_req_params: structure contains input info
 *
 *  \param[OUT]cond_query: buffer having condition query
 *
 *
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS PrepareFacetListQuery(UBYTE *sql_stmt, UBYTE *cond_query,
                                           CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN cond_flag = FALSE;
    USHORT  sql_stmt_buff_pos = 0;
    USHORT no_of_facets = 0;
    UBYTE db_prefix[MAX_DB_FILE_NAME_SIZE] = {0};
    UBYTE json_facet_value[FACET_NAME_LENGTH] = {0};
    UBYTE no_of_eit_days = 0;
    UBYTE event_index_loop = 0;

    DIAG_DECLARE_FUNCTION("PrepareFacetListQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(sql_stmt, '\0', MAX_QUERY_SIZE);

        /* This needs to be fetched from DB...*/
    no_of_eit_days = 4;

    /* Loop for multiple facet request */
    for(no_of_facets; no_of_facets < cmdc_req_params->facet_list.broadcastDateTime_count; no_of_facets++)
    {
        /*
            To idenfiy when to open and close array objects in json response below
            conditions are added.
        */
        if (cmdc_req_params->facet_list.broadcastDateTime_count == 1)
        {
            strcpy(json_facet_value, DB_VALUE_BROADCASTDATETIME_START_END_ARRAY);
        }
        else if (no_of_facets == 0)
        {
            strcpy(json_facet_value, DB_VALUE_BROADCASTDATETIME_STARTARRAY);
        }
        else if (no_of_facets == (cmdc_req_params->facet_list.broadcastDateTime_count - 1))
        {
            strcpy(json_facet_value, DB_VALUE_BROADCASTDATETIME_ENDARRAY);
        }
        else
        {
            strcpy(json_facet_value, "");
        }

        if (no_of_facets)
        {
            sql_stmt_buff_pos += sprintf((sql_stmt + sql_stmt_buff_pos), " UNION ALL ");
        }
        sql_stmt_buff_pos += sprintf((sql_stmt + sql_stmt_buff_pos),
        "SELECT '%s' AS %s, '%llu~%llu' AS %s, (",
        json_facet_value, db_facet_fields[DB_FIELD_FACET_INDEX_NAME],
        cmdc_req_params->facet_list.date_time[no_of_facets].start_time,
        cmdc_req_params->facet_list.date_time[no_of_facets].end_time,
        db_facet_fields[DB_FIELD_FACET_INDEX_VALUE]);

        /* Loop for multiple DBs */
        for(event_index_loop = 0U; event_index_loop < no_of_eit_days; event_index_loop++)
        {
            cond_flag = FALSE;
            if (event_index_loop)
            {
                sql_stmt_buff_pos += sprintf((sql_stmt+sql_stmt_buff_pos), " ) + ( ");
            }

            sprintf(db_prefix, "%s%d", EVENT_TABLE_NAME,event_index_loop);
            sql_stmt_buff_pos += sprintf((sql_stmt+sql_stmt_buff_pos), "SELECT %s ",SELECT_COUNT);

            /*Join mapdb*/
            sql_stmt_buff_pos += sprintf((sql_stmt+sql_stmt_buff_pos), " FROM %s", db_prefix);

            if(cond_query[0] != '\0')
            {
                sql_stmt_buff_pos += sprintf((sql_stmt+sql_stmt_buff_pos), "%s", cond_query);
                cond_flag = TRUE;
            }

            if(cmdc_req_params->content_list.start_time && cmdc_req_params->content_list.end_time)
            {
               sql_stmt_buff_pos += AddTimeWindowToContentQuery((sql_stmt+sql_stmt_buff_pos),
                                        &cond_flag, cmdc_req_params->content_list.start_time,
                                        cmdc_req_params->content_list.end_time);
            }
            sql_stmt_buff_pos += AddTimeWindowToContentQuery((sql_stmt+sql_stmt_buff_pos), &cond_flag,
                                cmdc_req_params->facet_list.date_time[no_of_facets].start_time/MILLI_SECONDS_PER_SECOND,
                                cmdc_req_params->facet_list.date_time[no_of_facets].end_time/MILLI_SECONDS_PER_SECOND);
        }
        sql_stmt_buff_pos += sprintf((sql_stmt + sql_stmt_buff_pos), " ) AS %s", db_facet_fields[DB_FIELD_FACET_INDEX_COUNT]);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("CONTENT FACET QUERY :\n %s \n",sql_stmt));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS GetRequestType(CMDC_CONTENT_QUERY_TYPES *request_query_flags,
        CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("GetRequestType");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (strcmp(cmdc_req_params->service_ids[1],""))
    {
        if (cmdc_req_params->content_list.start_time &&
        cmdc_req_params->content_list.end_time)
        {
            *request_query_flags = CMDC_CONTENT_QUERY_STATIC_MULTI_SID_BDT;
        }
        else
        {
            *request_query_flags = CMDC_CONTENT_QUERY_STATIC_MULTI_SID;
        }
    }
    else if (strcmp(cmdc_req_params->service_ids[0],""))
    {
        *request_query_flags = CMDC_CONTENT_QUERY_STATIC_SINGLE_SID;
    }
    else
    {
        *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

