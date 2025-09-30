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
*  File Name           : dpa_json_cmdc_common.c
*  Author              : Nitin Soni
*  Originated          : 23-Jun-2014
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

#define DIAG_DECLARE_FUNCTION(x)
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)
#define DIAG_LOG_ERROR(x, y)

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
#include "apirtc.h"
#include "vws_json.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

#endif /* METADATA_SIMULATOR */

/***************Static Macros*****************************************/

/***************Enumerations***************************************/


/***************Static Constants***************************************/
static UBYTE *group_type[] = {
    GRPUP_TYPE_SHOW,
    GRPUP_TYPE_SERIES,
    GRPUP_TYPE_PRESENTATION,
    GRPUP_TYPE_PUSH,
    GRPUP_TYPE_SPLITEVENT
};

/***************Static Structures**************************************/


/***************Static Variables***************************************/


/***************Static functions Declarations*****************************/
static SYSTEM_STATUS ParseSearchParameter(UBYTE *param_value,
                                            USHORT param_value_len,
                                            UBYTE *search_type,
                                            CMDC_SEARCH_CRITERIA *search_criteria);

static SYSTEM_STATUS ParseSourceRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters);

static SYSTEM_STATUS ParseGroupTypeRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters);

static SYSTEM_STATUS ParseSeriesIdRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters);

static SYSTEM_STATUS ParseDurationRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters);

static SYSTEM_STATUS ParseAdultRequestFilter(const UBYTE *param_value,
                                            USHORT param_value_length,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters);

static SYSTEM_STATUS ParseTypeRequestFilter(const UBYTE *param_value,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters);

static SYSTEM_STATUS ParseGenreRequestFilter(const UBYTE *param_value,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters,
                                            BOOLEAN *is_genre);

static SYSTEM_STATUS ParseThirdPartyServiceRequestFilter(const UBYTE *param_value,
                                            USHORT param_value_length,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *cmdc_filters);


/***************Global Functions Definitions*****************************************/


/***************Static Functions Definitions*****************************************/



/*!
*  \brief Initialising JSON context
*
*  \param[IN] request_params : contains filter params and HTTP information
*
*  \param[OUT] json_resp: It will hold HTTP session info.
*
*  \return SYSTEM_STATUS
*
*****************************************************************************/
SYSTEM_STATUS InitJSONResponse(VWS_JSON_Context_t *json_resp, DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("InitJSONResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitJSONResponse failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb   = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

 /*****************************************************************************
 *  Function Name : TermJSONResponse
 *****************************************************************************/
 /*!
 *  \brief Termination JSON response and freeing if memory allocated
 *
 *  \param[IN] json_resp: context to terminate
 *
 *  \param[IN] sql_stmt: pointer to free memory allocated for sql query
 *
 *  \param[IN] sql_cond_query: pointer to free memory allocated for sql query for conditions
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS TermJSONResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_cond_stmt, UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TermJSONResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(sql_cond_stmt)))
    {
        sql_cond_stmt = NULL;
    }

    if(SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(sql_stmt)))
    {
        sql_stmt = NULL;
    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

 /*****************************************************************************
 *  Function Name : IsValidRequest
 *****************************************************************************/
 /*!
 *  \brief Function for input validation
 *
 *  \param[IN] request_params: input params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
BOOLEAN IsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_valid = TRUE;
    /*Mandatory params validation, In DP we will support only GET http methods*/
    if( !(request_params) ||
        !(request_params->path) ||
        !(request_params->path_length > 0) ||
        (strcmp(request_params->method, "GET")) ||
        !(request_params->response_callback) ||
        !(request_params->user_data))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

/*****************************************************************************
 *  Function Name : ParseSearchCriteriaParameter
 *****************************************************************************/
 /*!
 *  \brief reading search criteria parameter from path
 *
 *  \param[IN] path: string which has filter params
 *
 *  \param[IN] param_value: contains search criteria value
 *
 *  \param[IN] param_value_len: contains search criteria value length
 *
 *  \param[OUT] search_criteria: structure to store searchcriteria information
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseSearchCriteriaParameter(const UBYTE *path,
                                     const UBYTE *param_value,
                                     USHORT param_value_len,
                                            CMDC_SEARCH_CRITERIA *search_criteria)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *search_value = NULL;

    DIAG_DECLARE_FUNCTION("ParseSearchCriteriaParameter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL == (search_value = (UBYTE *)DPA_JSON_Malloc(param_value_len+1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseSearchCriteriaParameter: Malloc for Search Param Failed "));
    }
    else
    {
        memset(search_value,0,param_value_len+1);
        strncpy(search_value,param_value,param_value_len);
        search_value[param_value_len] = '\0';

        if(STRNCMP(search_value, PARAM_SEARCH_BY_NAME_WITH_VALUE, strlen(PARAM_SEARCH_BY_NAME_WITH_VALUE)))
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_NAME,search_criteria)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ParseSearchCriteriaParameter: Search Parameter Name Parse Fail "));
            }
        }
        else if(STRNCMP(search_value, PARAM_SEARCH_BY_DESCRIPTION_WITH_VALUE, strlen(PARAM_SEARCH_BY_DESCRIPTION_WITH_VALUE)))
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_DESCRIPTION,search_criteria)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ParseSearchCriteriaParameter: Search Parameter Description Parse Fail "));
            }
        }
        else if(STRNCMP(search_value, PARAM_SEARCH_BY_EVENTTITLE_WITH_VALUE, strlen(PARAM_SEARCH_BY_EVENTTITLE_WITH_VALUE)))
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_EVENTTITLE,search_criteria)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ParseSearchCriteriaParameter: Search Parameter Description Parse Fail "));
            }
        }
        else if(STRNCMP(search_value, PARAM_SEARCH_BY_SYNOPSIS_WITH_VALUE, strlen(PARAM_SEARCH_BY_SYNOPSIS_WITH_VALUE)))
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_SYNOPSIS,search_criteria)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ParseSearchCriteriaParameter: Search Parameter Description Parse Fail "));
            }
        }
        else
        {
          if (STRNCMP(path, DPA_JSON_REQUEST_PATH_SERVICE,
                   DPA_JSON_REQUEST_PATH_SERVICE_LEN))
          {
            if(!SYSTEM_STATUS_IS_OK(status =
                    ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_DEFAULT_SERVICE,search_criteria)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("ParseSearchCriteriaParameter: Default Search Parameter Name Parse Fail "));
                }
          }
          else if (STRNCMP(path, DPA_JSON_REQUEST_PATH_CONTENT,
                   DPA_JSON_REQUEST_PATH_CONTENT_LEN))
          {
                if(!SYSTEM_STATUS_IS_OK(status =
                    ParseSearchParameter(search_value,param_value_len,PARAM_SEARCH_BY_DEFAULT_CONTENT,search_criteria)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("ParseSearchCriteriaParameter: Default Search Parameter Name Parse Fail "));
                }
            }
        }
    }

    DPA_JSON_Free(search_value);
    search_value = NULL;
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseRequestFilterParameters
 *****************************************************************************/
 /*!
 *  \brief reading request filter params
 *
 *  \param[IN]param_value: contains filter param
 *
 *  \param[IN]param_value_len: value of filter param
 *
 *  \param[OUT]cmdc_req_params: structure to filter params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseRequestFilterParameters(const UBYTE *param_value, USHORT param_value_len,
                            CMDC_REQUEST *cmdc_req,
                            CMDC_CONTENT_QUERY_TYPES *request_query_flags)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseRequestFilterParameters");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (STRNCMP(param_value, PARAM_FILTER_BY_GENRE_WITH_VALUE, strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)) &&
        (param_value_len > strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)))
    {
        status = ParseGenreRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters,
                    &(cmdc_req->is_genre));
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse Genre Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_TYPE_WITH_VALUE, strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)))
    {
        status = ParseTypeRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse Type Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_ADULT_WITH_VALUE, strlen(PARAM_FILTER_BY_ADULT_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_ADULT_WITH_VALUE)))
    {
        status = ParseAdultRequestFilter(param_value,
                    param_value_len,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse AdultFlag Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_THIRD_PARTY_WITH_VALUE, strlen(PARAM_FILTER_BY_THIRD_PARTY_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_THIRD_PARTY_WITH_VALUE)))
    {
        status = ParseThirdPartyServiceRequestFilter(param_value,
                    param_value_len,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse AdultFlag Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_DURATION_WITH_VALUE, strlen(PARAM_FILTER_BY_DURATION_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_DURATION_WITH_VALUE)))
    {
        status = ParseDurationRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse Type Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_SERIESID_WITH_VALUE, strlen(PARAM_FILTER_BY_SERIESID_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_SERIESID_WITH_VALUE)))
    {
        status = ParseSeriesIdRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse AdultFlag Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_GROUPTYPE_WITH_VALUE, strlen(PARAM_FILTER_BY_GROUPTYPE_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_GROUPTYPE_WITH_VALUE)))
    {
        status = ParseGroupTypeRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse grouptype Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_SOURCE_WITH_VALUE, strlen(PARAM_FILTER_BY_SOURCE_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_SOURCE_WITH_VALUE)))
    {
        status = ParseSourceRequestFilter(param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseRequestFilterParameters: Parse source Filter Failed "));
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseRequestFilterParameters: Invalid Filter Parameter "));
    }

if(SYSTEM_STATUS_IS_OK(status) && request_query_flags)
    {
        if(!(STRNCMP(param_value, PARAM_CONTENT_FILTER_SOURCE_AS_LTV, strlen(PARAM_CONTENT_FILTER_SOURCE_AS_LTV)) &&
                    (param_value_len == strlen(PARAM_CONTENT_FILTER_SOURCE_AS_LTV))))
            *request_query_flags = CMDC_CONTENT_QUERY_DYNAMIC;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseSortType
 *****************************************************************************/
 /*!
 *  \brief reading sort order filters
 *
 *  \param[IN]param_value: contains Source filter
 *
 *  \param[IN]param_value_len: length of sort order params
 *
 *  \param[OUT]sort_order: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseSortType( const UBYTE* param_value,
                                    USHORT param_value_len,
                                    CMDC_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    if (*param_value == PARAM_SORT_DIRECTION_ASC)
    {
        param_value++; param_value_len--;
        sort_order->sort_dir = CMDC_SORT_DIR_ASC;
    }
    else if (*param_value == PARAM_SORT_DIRECTION_DESC)
    {
        param_value++; param_value_len--;
        sort_order->sort_dir = CMDC_SORT_DIR_DEC;
    }

    if( STRNCMP(param_value, PARAM_SORT_ALPHA, param_value_len)
        || STRNCMP(param_value, PARAM_SORT_NAME, param_value_len)
        || STRNCMP(param_value, PARAM_SORT_TITLE, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_BY_NAME;
    }
    else if( STRNCMP(param_value, PARAM_SORT_SERVICE, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_BY_NAME;
    }
    else if( STRNCMP(param_value, PARAM_SORT_LCN, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_BY_CH_NUM;
    }
    else if( STRNCMP(param_value, PARAM_SORT_TYPE, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_SERVICE_TYPE;
    }
    else if( STRNCMP(param_value, PARAM_SORT_STARTTIME, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_BY_CONTENT_BDT;
    }
    else if( STRNCMP(param_value, PARAM_SORT_GROUPORDER, param_value_len) )
    {
        sort_order->sort_type = CMDC_SORT_BY_CONTENT_GROUPORDER;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

/*****************************************************************************
 *  Function Name : ParseServiceDeliveryType
 *****************************************************************************/
 /*!
 *  \brief reading Service Delivery Type
 *
 *  \param[IN]param_value: contains ServiceDeliveryType
 *
 *  \param[IN]param_value_len: length of sort order params
 *
 *  \param[OUT]service_del_type: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseServiceDeliveryType(const UBYTE* param_value, USHORT param_value_len,
                                                    CMDC_SERVICE_DELIVERY_VALUE_TYPE *service_del_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *service_delivery_types[] = {
                                "satellite",
                                "multicast",
                                "cable",
                                "abr"
                            };
    USHORT sdt_index = 0;

    DIAG_DECLARE_FUNCTION("ParseServiceDeliveryType");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(; sdt_index < MAX_SERVICE_DELIVERY_TYPE; sdt_index++)
    {
        if(IS_PARAM_PRESENT(param_value,service_delivery_types[sdt_index],param_value_len))
        {
            *service_del_type = sdt_index+1;
            break;
        }
    }

    if(sdt_index == MAX_SERVICE_DELIVERY_TYPE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseServiceDeliveryType: ServiceDeliveryType Not Supported "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseDirectionParam
 *****************************************************************************/
 /*!
 *  \brief reading direction
 *
 *  \param[IN]param_value: contains direction
 *
 *  \param[IN]param_value_len: length of direction
 *
 *  \param[OUT]direction: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseDirectionParam(const UBYTE* param_value, USHORT param_value_len,
                                            CMDC_SORT_DIRECTION *direction)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseDirectionParam");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (IS_PARAM_PRESENT(param_value, PARAM_DIRECTION_BACKWARD, param_value_len))
    {
        *direction = CMDC_SORT_DIR_DEC;
    }
    else if(IS_PARAM_PRESENT(param_value, PARAM_DIRECTION_FORWARD,param_value_len))
    {
        *direction = CMDC_SORT_DIR_ASC;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseDirectionParam: Parse Direction Invalied Param "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

/*****************************************************************************
 *  Function Name : ParseServiceListToQuery
 *****************************************************************************/
 /*!
 *  \brief reading service list
 *
 *  \param[IN]param_value: contains service list
 *
 *  \param[IN]param_value_len: length of service list
 *
 *  \param[OUT]service_list: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseServiceListToQuery(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                UBYTE **service_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseServiceListToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Return Error when der is comma at the last of ServiceList,
          but for now its ignored as EPG send ServiceList with comma at the end*/
#if 0
    if(param_value[param_value_len - 1] == COMMA_DELIMITER)
    {
        status = CMDC_STATUS_INVALIED_FIELD;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseServiceListToQuery: Comma at the end of service list "));
    }
    else
#endif
    if(NULL == (*service_list = DPA_JSON_Malloc(param_value_len+1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseServiceListToQuery: Malloc Error "));
    }
    else
    {
        memset(*service_list,0,param_value_len+1);
        strncpy(*service_list, param_value, param_value_len);
        (*service_list)[param_value_len] = '\0';

        DIAG_LOG_INFO(g_dp_diag_segment_id,("Service List [%s] \n",*service_list));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseRegionParam
 *****************************************************************************/
 /*!
 *	\brief reading Region
 *
 *  \param[IN]param_value: contains Region
 *
 *  \param[IN]param_value_len: length of Region
 *
 *  \param[OUT]region: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseRegionParam(const UBYTE *param_value, USHORT param_value_len, UBYTE **region)
{
    ULONG region_int = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseRegionParam");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(GET_LONG_INT_PARAMVALUE(param_value,&region_int))
    {
        *region = (UBYTE *)DPA_JSON_Malloc(MAX_REGION_LENGTH);
        if(*region == NULL)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseRegionParam: Malloc Failed "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            strncpy(*region,param_value,param_value_len);
            (*region)[param_value_len] = '\0';
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseJumpToQuery
 *****************************************************************************/
 /*!
 *	\brief reading Jump
 *
 *  \param[IN]param_value: contains Jump
 *
 *  \param[IN]param_value_len: length of Jump
 *
 *  \param[OUT]jump_str: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseJumpToQuery(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                UBYTE **jump_str)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseJumpToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL == (*jump_str = DPA_JSON_Malloc(param_value_len+1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseJumpToQuery: Malloc Error "));
    }
    else
    {
        memset(*jump_str,0,param_value_len+1);
        strncpy(*jump_str, param_value, param_value_len);
        (*jump_str)[param_value_len] = '\0';

        DIAG_LOG_INFO(g_dp_diag_segment_id,("jump_str [%s] \n",*jump_str));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseStartTimeToQuery
 *****************************************************************************/
 /*!
 *	\brief reading window date time
 *
 *  \param[IN]param_value: contains window time
 *
 *  \param[IN]param_value_len: length of window time
 *
 *  \param[OUT]window_start_time: stucture to store window_start_time
 *
 *  \param[OUT]window_end_time: stucture to store window_end_time
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseDateTimeToQuery(const UBYTE *param_value,
                                                        USHORT param_value_len,
                                                        ULONG *window_start_time,
                                                        ULONG *window_end_time)
{
    unsigned long long event_window_start = 0;
    unsigned long long event_window_end = 0;
    NDS_TIME nds_time = {0};
    ULONG curr_time = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseDateTimeToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(sscanf(param_value, "%llu~%llu", &event_window_start, &event_window_end) == 2 )
    {
        if(event_window_start && event_window_end)
        {
            /* Given time is in milli seconds, so converting them into seconds */
            *window_start_time = (ULONG) (event_window_start/1000);
            *window_end_time = (ULONG)(event_window_end/1000);
        }
        else if((event_window_start == 0) && (event_window_end != 0))
        {
            if(APIGetLocalNdsCurrentTime(&nds_time) == OK)
            {
                if(APINdsTimeToAnsiTimeType(&nds_time, &curr_time) == OK)
                {
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("startTime is 0 in query. Making current time as start time"));
                        *window_start_time = curr_time;
                        *window_end_time = (ULONG)(event_window_end/1000);
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("ParseDateTimeToQuery: Start[%lu] End[%lu]",
                            *window_start_time, *window_end_time));
                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        (" Failed to fetch Current time ..."));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                }

            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    (" Failed to fetch Current time ..."));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else if((event_window_start == 0) && (event_window_end == 0))
        {
            /*Global CMDC server gives no data for 0~0*/
            DIAG_LOG_INFO(g_dp_diag_segment_id,("startTime and endTime are 0 in query. No data for this window !!!"));
            status = DP_API_STATUS_NO_DATA;
        }
        else if((event_window_start != 0) && (event_window_end == 0))
        {
            /*Global CMDC server gives parameter error for x~0*/
            DIAG_LOG_INFO(g_dp_diag_segment_id,("startTime is non-zero and endTime is 0 in query. Parameter error !!!"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ParseDateTimeToQuery - Invalid Event Time"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseGenreToQuery
 *****************************************************************************/
 /*!
 *	\brief reading window date time
 *
 *  \param[IN]param_value: contains window time
 *
 *  \param[IN]param_value_len: length of window time
 *
 *  \param[OUT]genre: stucture to store genre
 *
 *  \param[OUT]genre: stucture to store sub genre
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS ParseGenreToQuery(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                USHORT *genre,
                                                USHORT *sub_genre)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseGenreToQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(sscanf(param_value,"%hu~%hu", genre, sub_genre) < 0)
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : UnescapeString
 *****************************************************************************/
 /*!
 *  \brief removing unescaped strings from url
 *
 *  \param[IN]url: string contains unescaped strings
 *
 *  \param[IN]length: length of url
 *
 *
 *  \return removed string
 *
 *****************************************************************************/
UBYTE* UnescapeString(UBYTE *url, USHORT *length)
{
    USHORT src_idx = 0;
    USHORT dest_idx = 0;
    ULONG hex = 0;
    UBYTE in = 0;

    while (src_idx < *length)
    {
        in = (uint8_t)url[src_idx];

        /* this is for two hexadecimal digits following a '%' */
        if (('%' == in) &&
            ((src_idx+2) < *length) &&
                IS_HEX(url[src_idx+1]) && IS_HEX(url[src_idx+2]))
        {
            UBYTE hexstr[3];

            hexstr[0] = (uint8_t)url[src_idx+1];
            hexstr[1] = (uint8_t)url[src_idx+2];
            hexstr[2] = 0;

            hex = (uint32_t)strtol((UBYTE *)hexstr, NULL, 16);

            in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
            src_idx += 2;
        }

        url[dest_idx++] = in;
        src_idx++;
    }
    *length = dest_idx;
    url[dest_idx] = 0; /* terminate it */

    return url;
}

SYSTEM_STATUS FreeAllocatedMemoryForParsing(CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("FreeAllocatedMemoryForParsing");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!cmdc_req_params)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid param"));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (cmdc_req_params->search_criteria.parameter_name)
        {
            DPA_JSON_Free(cmdc_req_params->search_criteria.parameter_name);
            cmdc_req_params->search_criteria.parameter_name = NULL;
        }

        if (cmdc_req_params->search_criteria.parameter_value)
        {
            DPA_JSON_Free(cmdc_req_params->search_criteria.parameter_value);
            cmdc_req_params->search_criteria.parameter_value = NULL;
        }

        if (cmdc_req_params->service_id_list)
        {
            DPA_JSON_Free(cmdc_req_params->service_id_list);
            cmdc_req_params->service_id_list = NULL;
        }

        if (cmdc_req_params->serv_ref_triplet)
        {
            DPA_JSON_Free(cmdc_req_params->serv_ref_triplet);
            cmdc_req_params->serv_ref_triplet = NULL;
        }

        if (cmdc_req_params->region)
        {
            DPA_JSON_Free(cmdc_req_params->region);
            cmdc_req_params->region = NULL;
        }
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Freeing Allocated Memory --> DONE \n"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseSearchParameter
 *****************************************************************************/
 /*!
 *  \brief reading serach paramtere from input
 *
 *  \param[IN] param_value: contains search param value
 *
 *  \param[IN] param_value_len: search param value length
 *
 *  \param[IN] search_type: type of search
 *
 *  \param[IN] search_criteria: structure to store search criteria
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseSearchParameter(UBYTE *param_value,
                                                USHORT param_value_len,
                                                UBYTE *search_type,
                                                CMDC_SEARCH_CRITERIA *search_criteria)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT offset=0;
    UBYTE search_keywrd[MAX_TEMP_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("ParseSearchParameter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    search_criteria->parameter_name = (UBYTE*)DPA_JSON_Malloc(strlen(search_type)+1);
    if(search_criteria->parameter_name == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseSearchParameter: Search Parameter Description Malloc Fail "));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        memset(search_criteria->parameter_name,0,strlen(search_type)+1);
        strcpy(search_criteria->parameter_name,search_type);

        search_criteria->parameter_value = (UBYTE*)DPA_JSON_Malloc(param_value_len+1);
        if(search_criteria->parameter_value == NULL)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ParseSearchParameter: Search Parameter Description Malloc Fail "));
            DPA_JSON_Free(search_criteria->parameter_name);
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {

            memset(search_criteria->parameter_value,0,param_value_len+1);
            offset = DPA_JSON_UTIL_GetWordFromPath(param_value,search_keywrd,TILT_DELIMITER);

            if(STRCMP(search_keywrd, PARAM_SEARCH_BY_NAME)
                || STRCMP(search_keywrd, PARAM_SEARCH_BY_DESCRIPTION)
                || STRCMP(search_keywrd, PARAM_SEARCH_BY_EVENTTITLE)
                || STRCMP(search_keywrd, PARAM_SEARCH_BY_SYNOPSIS))
            {
                offset = DPA_JSON_UTIL_GetWordFromPath(param_value+offset,search_keywrd,TILT_DELIMITER);
                /* As offset includes tilt(~) also in its count */
                if(offset <= 1)
                {
                    DPA_JSON_Free(search_criteria->parameter_name);
                    DPA_JSON_Free(search_criteria->parameter_value);
                    status = DP_API_STATUS_INVALID_PARAMETER;
                }
            }

            if(SYSTEM_STATUS_IS_OK(status))
            {
                strcpy(search_criteria->parameter_value,search_keywrd);
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("search type[%s] param_name[%s] param_value[%s] \n",
            search_criteria->search_type,search_criteria->parameter_name,search_criteria->parameter_value));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseSourceRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading Source from filters
 *
 *  \param[IN]param_value: contains gSource filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store Source
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseSourceRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters)
{
    UBYTE filter_value[MAX_TEMP_STRING_LENGTH] = {0};
    UBYTE source_val[MAX_TEMP_STRING_LENGTH] = {0};
    USHORT filter_index = 0;
    USHORT source_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *source[] =
                    {
                        "vod",
                        "ltv",
                        "widget",
                        "group"
                    };

    DIAG_DECLARE_FUNCTION("ParseSourceRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_CONTENT_SOURCE;filter_index++);

    if (sscanf(param_value,"source~%s", filter_value) > 0)
    {
        DPA_JSON_UTIL_GetWordFromPath(filter_value,source_val,'&');
        for(; source_index < MAX_SOURCE_TYPE; source_index++)
        {
            if(IS_PARAM_PRESENT(source_val, source[source_index], strlen(source_val)))
            {
                cmdc_filters[filter_index].filter.content_filter.source = source_index+1;
                (*filter_count)++;
                cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_CONTENT_SOURCE;
                 break;
            }
        }
        if(source_index == MAX_SOURCE_TYPE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseSourceRequestFilter: Source Not Supported "));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseSourceRequestFilter: Parse source Invalid Parameter  "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseGroupTypeRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading group type from filters
 *
 *  \param[IN]param_value: contains group type filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store group type
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseGroupTypeRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters)
{
    UBYTE filter_value[MAX_TEMP_STRING_LENGTH] = {0};
    UBYTE group_type_val[MAX_TEMP_STRING_LENGTH] = {0};
    USHORT filter_index = 0;
    USHORT group_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseGroupTypeRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_CONTENT_GROUPTYPE;filter_index++);

    if (sscanf(param_value,"groupType~%s", filter_value) > 0)
    {
        DPA_JSON_UTIL_GetWordFromPath(filter_value,group_type_val,'&');
        for(; group_index < MAX_GROUP_TYPE; group_index++)
        {
            if(IS_PARAM_PRESENT(group_type_val, group_type[group_index], strlen(group_type_val)))
            {
                cmdc_filters[filter_index].filter.content_filter.group_type = group_index + 1;
                (*filter_count)++;
                cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_CONTENT_GROUPTYPE;
                 break;
            }
        }
        if(group_index == MAX_GROUP_TYPE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseGroupTypeRequestFilter: GroupType Not Supported "));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseGroupTypeRequestFilter: Parse group type Invalid Parameter  "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseSeriesIdRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading series id from filters
 *
 *  \param[IN]param_value: contains series id filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store duration filters
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseSeriesIdRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseSeriesIdRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_CONTENT_SERIESID;filter_index++);

    if (sscanf(param_value,"seriesId~%hu", &filter_value) > 0)
    {
        cmdc_filters[filter_index].filter.content_filter.series_id = filter_value;
        (*filter_count)++;
        cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_CONTENT_SERIESID;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseSeriesIdRequestFilter: Parse series id Invalid Parameter  "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseDurationRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading duration from filters
 *
 *  \param[IN]param_value: contains duration filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store duration filters
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseDurationRequestFilter(const UBYTE *param_value,
                                                        USHORT *filter_count,
                                                        CMDC_REQUEST_FILTER *cmdc_filters)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseDurationRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_CONTENT_DURATION;filter_index++);

    if (sscanf(param_value,"duration~%hu", &filter_value) > 0)
    {
        cmdc_filters[filter_index].filter.content_filter.duration = filter_value;
        (*filter_count)++;
        cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_CONTENT_DURATION;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseDurationRequestFilter: Parse duration Invalid Parameter  "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseAdultRequestFilter
 *****************************************************************************/
 /*!

 *  \brief reading adult type
 *
 *  \param[IN]param_value: contains adult filter
 *
 *  \param[IN]param_value_length: contains adult filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store filters
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseAdultRequestFilter(const UBYTE *param_value, USHORT param_value_length,
                                                        USHORT *filter_count, CMDC_REQUEST_FILTER *cmdc_filters)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseAdultRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_ADULT_FLAG;filter_index++);

    if(IS_PARAM_PRESENT(param_value,PARAM_FILTER_BY_ADULT_FLAG_TRUE,param_value_length))
    {
        cmdc_filters[filter_index].filter.adult_filter = TRUE;
    }
    else if(IS_PARAM_PRESENT(param_value,PARAM_FILTER_BY_ADULT_FLAG_FALSE,param_value_length))
    {
        cmdc_filters[filter_index].filter.adult_filter = FALSE;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseAdultRequestFilter: Parse adult Invalid Parameter  "));
    }

    if(SYSTEM_STATUS_IS_OK(status) &&
        (cmdc_filters[filter_index].tag == CMDC_REQUEST_FILTER_TYPE_UNDEF))
    {
        (*filter_count)++;
        cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_ADULT_FLAG;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseThirdPartyServiceRequestFilter
 *****************************************************************************/
 /*!

 *  \brief reading third party filter
 *
 *  \param[IN]param_value: contains third party filter value
 *
 *  \param[IN]param_value_length: contains length of third party filter value
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]cmdc_filters: stucture to store filters
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseThirdPartyServiceRequestFilter(const UBYTE *param_value, USHORT param_value_length,
                                                        USHORT *filter_count, CMDC_REQUEST_FILTER *cmdc_filters)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseThirdPartyServiceRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Traverse the filter array till we get 3rd party filter flag */
    for( ;filter_index < *filter_count && (cmdc_filters[filter_index]).tag != CMDC_REQUEST_FILTER_THIRD_PARTY_SERVICE_FLAG;filter_index++);

    if(IS_PARAM_PRESENT(param_value,PARAM_FILTER_BY_THIRD_PARTY_FLAG_TRUE,param_value_length))
    {
        cmdc_filters[filter_index].filter.third_party_service_filter = TRUE;
    }
    else if(IS_PARAM_PRESENT(param_value,PARAM_FILTER_BY_THIRD_PARTY_FLAG_FALSE,param_value_length))
    {
        cmdc_filters[filter_index].filter.third_party_service_filter = FALSE;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseAdultRequestFilter: Parse adult Invalid Parameter  "));
    }

    if((status == DP_API_STATUS_OK) &&
        (cmdc_filters[filter_index].tag == CMDC_REQUEST_FILTER_TYPE_UNDEF))
    {
        (*filter_count)++;
        cmdc_filters[filter_index].tag = CMDC_REQUEST_FILTER_THIRD_PARTY_SERVICE_FLAG;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseTypeRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading request type
 *
 *  \param[IN]param_value: contains request filter
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]service_filters: stucture to store filters
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseTypeRequestFilter(const UBYTE *param_value, USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseTypeRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    for( ;filter_index < *filter_count && (service_filters[filter_index]).tag != CMDC_REQUEST_FILTER_SERVICE_TYPE;filter_index++);

    if (sscanf(param_value,"type~%hu", &filter_value) > 0)
    {
        service_filters[filter_index].filter.service_type_info.service_type[service_filters[filter_index].filter.service_type_info.service_type_count] = filter_value;

        if(service_filters[filter_index].filter.service_type_info.service_type_count == 0)
        {
            (*filter_count)++;
            service_filters[filter_index].tag = CMDC_REQUEST_FILTER_SERVICE_TYPE;
        }
        service_filters[filter_index].filter.service_type_info.service_type_count++;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseTypeRequestFilter: Parse Type Invalied Paramter  "));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

/*****************************************************************************
 *  Function Name : ParseGenreRequestFilter
 *****************************************************************************/
 /*!
 *  \brief reading genre filter params
 *
 *  \param[IN]param_value: contains genre filter param
 *
 *  \param[IN]filter_count: number of filters
 *
 *  \param[OUT]service_filters: structure to genre filter params
 *
 *  \param[OUT] is_genre: enable/disable genre
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseGenreRequestFilter(const UBYTE *param_value, USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters, BOOLEAN *is_genre)
{
    USHORT filter_value = 0;
    USHORT filter_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ParseGenreRequestFilter");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for( ;filter_index < *filter_count && (service_filters[filter_index]).tag != CMDC_REQUEST_FILTER_SERVICE_GENRE;filter_index++);

    if (sscanf(param_value,"genre~%hu", &filter_value) > 0)
    {
        service_filters[filter_index].filter.genre_list_type.genre_list[service_filters[filter_index].filter.genre_list_type.genre_type_count] = filter_value;
        if(service_filters[filter_index].filter.genre_list_type.genre_type_count == 0)
        {
            (*filter_count)++;
            service_filters[filter_index].tag = CMDC_REQUEST_FILTER_SERVICE_GENRE;
            *is_genre = TRUE;
        }
        service_filters[filter_index].filter.genre_list_type.genre_type_count++;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseGenreRequestFilter: Parse Genre Invalied Paramter  "));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}


