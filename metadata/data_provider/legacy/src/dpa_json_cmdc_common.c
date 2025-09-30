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
*                        clients to interact with the data provider
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemutil_json.h"


/* VWSS includes */
#include "vwss_api.h"
#include "vwss_common.h"

#include "type.h"
#include "vws_json.h"

#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_cfg.h"
#include "dp_log.h"
#include "dpa_json.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"

#include "stdlib.h"

static SDBM_CLIENT_HANDLE f_dp_sdbm_handle;

/***************Static functions Declarations*****************************/
static SYSTEM_STATUS ParseSearchParameter(UBYTE *param_value,
                                            USHORT param_value_len,
                                            UBYTE *search_type,
                                            CMDC_SEARCH_CRITERIA *search_criteria);
static SYSTEM_STATUS ParseTypeRequestFilter(const UBYTE *param_value,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters);

static SYSTEM_STATUS ParseGenreRequestFilter(const UBYTE *param_value,
                                            USHORT *filter_count,
                                            CMDC_REQUEST_FILTER *service_filters,
                                            BOOLEAN *is_genre);

static SYSTEM_STATUS GetJsonErrorCodes(CMDC_JSON_ERROR_PARAMS *json_err_msg,
                                            SYSTEM_STATUS cmdc_ret_status);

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

    DP_DECLARE_FUNCTION("InitJSONResponse");
    DP_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_Context_Init(json_resp))))
    {
        DP_LOG_ERROR(("InitJSONResponse failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb   = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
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
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS TermJSONResponse(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("TermJSONResponse");
    DP_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_Context_Term(json_resp))))
    {
        DP_LOG_ERROR(("VWS_JSON_Context_Term Failed "));
    }

    DP_LOG_FN_EXIT(status);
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

    if( !(request_params) ||
        !(request_params->path)||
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

    DP_DECLARE_FUNCTION("ParseSearchCriteriaParameter");
    DP_LOG_FN_ENTRY();

    if(NULL == (search_value = (UBYTE *)DPA_Malloc(param_value_len+1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DP_LOG_ERROR(("ParseSearchCriteriaParameter: Malloc for Search Param Failed "));
    }
    else
    {
        memset(search_value,0,param_value_len+1);
        strncpy((char *)search_value, (const char*)param_value,param_value_len);
        search_value[param_value_len] = '\0';

        if(STRNCMP(search_value, PARAM_SEARCH_BY_NAME_WITH_VALUE, strlen(PARAM_SEARCH_BY_NAME_WITH_VALUE)))
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                ParseSearchParameter(search_value, param_value_len, (UBYTE*)PARAM_SEARCH_BY_NAME, search_criteria)))
            {
                DP_LOG_ERROR(("ParseSearchCriteriaParameter: Search Parameter Name Parse Fail "));
            }
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }

    DPA_Free(search_value);
    search_value = NULL;
    DP_LOG_FN_EXIT(status);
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
                            CMDC_REQUEST *cmdc_req)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *temp_param_value = NULL;

    DP_DECLARE_FUNCTION("ParseRequestFilterParameters");
    DP_LOG_FN_ENTRY();

    if(NULL == (temp_param_value = DPA_Malloc(param_value_len)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DP_LOG_ERROR(("ParseRequestFilterParameters: Malloc Error "));
        return status;
    }
    else
    {
        memset(temp_param_value,0,param_value_len);
    }


    if (STRNCMP(param_value, PARAM_FILTER_BY_GENRE_WITH_VALUE, strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)) &&
        (param_value_len > strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)))
    {
        strncpy((char*)(temp_param_value), (const char*)(param_value + strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)), (param_value_len - strlen(PARAM_FILTER_BY_GENRE_WITH_VALUE)));

        status = ParseGenreRequestFilter(temp_param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters,
                    &(cmdc_req->is_genre));
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DP_LOG_ERROR(("ParseRequestFilterParameters: Parse Genre Filter Failed "));
        }
    }
    else if(STRNCMP(param_value, PARAM_FILTER_BY_TYPE_WITH_VALUE, strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)) &&
            (param_value_len > strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)))
    {
        strncpy((char*)(temp_param_value), (const char*)(param_value + strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)), (param_value_len - strlen(PARAM_FILTER_BY_TYPE_WITH_VALUE)));

        status = ParseTypeRequestFilter(temp_param_value,
                    &(cmdc_req->filter_count),
                    (CMDC_REQUEST_FILTER *)&cmdc_req->filters);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DP_LOG_ERROR(("ParseRequestFilterParameters: Parse Type Filter Failed "));
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DP_LOG_ERROR(("ParseRequestFilterParameters: Invalid Filter Parameter "));
    }

    DPA_Free(temp_param_value);
    DP_LOG_FN_EXIT(status);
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

    DP_DECLARE_FUNCTION("ParseSortType");
    DP_LOG_FN_ENTRY();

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

    DP_LOG_FN_EXIT(status);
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

    DP_DECLARE_FUNCTION("ParseDirectionParam");
    DP_LOG_FN_ENTRY();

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
        DP_LOG_ERROR(("ParseDirectionParam: Parse Direction Invalied Param "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    DP_LOG_FN_EXIT(status);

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

    DP_DECLARE_FUNCTION("ParseServiceListToQuery");
    DP_LOG_FN_ENTRY();

    if(NULL == (*service_list = DPA_Malloc(param_value_len+1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DP_LOG_ERROR(("ParseServiceListToQuery: Malloc Error "));
    }
    else
    {
        memset(*service_list,0,param_value_len+1);
        strncpy((char*)(*service_list), (const char*)param_value, param_value_len);
        (*service_list)[param_value_len] = '\0';

        DP_LOG_INFO1(("Service List [%s] \n",*service_list));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : ParseRegionParam
 *****************************************************************************/
 /*!
 *  \brief reading Region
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

    DP_DECLARE_FUNCTION("ParseRegionParam");
    DP_LOG_FN_ENTRY();

    if(GET_LONG_INT_PARAMVALUE(param_value, &region_int))
    {
        /*region limit check*/
        if(!((region_int>=MIN_REGION_VALUE)&&(region_int<=MAX_REGION_VALUE)))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    if(status == DP_API_STATUS_OK)
    {
        *region = (UBYTE *)DPA_Malloc(MAX_REGION_LENGTH);
        if(*region == NULL)
        {
            DP_LOG_ERROR(("ParseRegionParam: Malloc Failed "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            strncpy((char*)(*region), (const char*)param_value,param_value_len);
            (*region)[param_value_len] = '\0';
        }
    }

    DP_LOG_FN_EXIT(status);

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

    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("UnescapeString");
    DP_LOG_FN_ENTRY();

    if((url == NULL) || (length == NULL))
    {
        DP_LOG_ERROR(("ParseSearchParameter: Search Parameter Description Malloc Fail "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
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

                hex = (uint32_t)strtol((const char*)hexstr, NULL, 16);

                in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
                src_idx += 2;
            }

            url[dest_idx++] = in;
            src_idx++;
        }
        *length = dest_idx;
        url[dest_idx] = 0; /* terminate it */
    }

    DP_LOG_FN_EXIT(status);

    return url;
}

SYSTEM_STATUS FreeAllocatedMemoryForParsing(CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("FreeAllocatedMemoryForParsing");
    DP_LOG_FN_ENTRY();

    if (!cmdc_req_params)
    {
        DP_LOG_ERROR(("Invalid param"));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (cmdc_req_params->search_criteria.parameter_name)
        {
            DPA_Free(cmdc_req_params->search_criteria.parameter_name);
            cmdc_req_params->search_criteria.parameter_name = NULL;
        }

        if (cmdc_req_params->search_criteria.parameter_value)
        {
            DPA_Free(cmdc_req_params->search_criteria.parameter_value);
            cmdc_req_params->search_criteria.parameter_value = NULL;
        }

        if (cmdc_req_params->service_id_list)
        {
            DPA_Free(cmdc_req_params->service_id_list);
            cmdc_req_params->service_id_list = NULL;
        }

        if (cmdc_req_params->serv_ref_triplet)
        {
            DPA_Free(cmdc_req_params->serv_ref_triplet);
            cmdc_req_params->serv_ref_triplet = NULL;
        }

        if (cmdc_req_params->region)
        {
            DPA_Free(cmdc_req_params->region);
            cmdc_req_params->region = NULL;
        }
        DP_LOG_INFO1(("Freeing Allocated Memory --> DONE \n"));
    }

    DP_LOG_FN_EXIT(status);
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

    DP_DECLARE_FUNCTION("ParseSearchParameter");
    DP_LOG_FN_ENTRY();

    search_criteria->parameter_name = (UBYTE*)DPA_Malloc(strlen((const char*)search_type)+1);
    if(search_criteria->parameter_name == NULL)
    {
        DP_LOG_ERROR(("ParseSearchParameter: Search Parameter Description Malloc Fail "));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        memset(search_criteria->parameter_name,0,strlen((const char*)search_type)+1);
        strcpy((char*)search_criteria->parameter_name, (const char*)search_type);

        search_criteria->parameter_value = (UBYTE*)DPA_Malloc(param_value_len+1);
        if(search_criteria->parameter_value == NULL)
        {
            DP_LOG_ERROR(("ParseSearchParameter: Search Parameter Description Malloc Fail "));
            DPA_Free(search_criteria->parameter_name);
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
                    DPA_Free(search_criteria->parameter_name);
                    DPA_Free(search_criteria->parameter_value);
                    status = DP_API_STATUS_INVALID_PARAMETER;
                }
            }

            if(SYSTEM_STATUS_IS_OK(status))
            {
                strcpy((char *)search_criteria->parameter_value, (const char*)search_keywrd);
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DP_LOG_INFO1(("search type[%s] param_name[%s] param_value[%s] \n",
            search_criteria->search_type,search_criteria->parameter_name,search_criteria->parameter_value));
    }

    DP_LOG_FN_EXIT(status);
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
    USHORT src_index = 0, str_index = 0, type_index = 0;
    UBYTE temp_str[MAX_DEF_STRING_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("ParseTypeRequestFilter");
    DP_LOG_FN_ENTRY();


    for( ;filter_index < *filter_count && (service_filters[filter_index]).tag != CMDC_REQUEST_FILTER_SERVICE_TYPE;filter_index++);

    type_index = service_filters[filter_index].filter.service_type_info.service_type_count;

    while ((src_index = DPA_JSON_UTIL_GetWordFromPath(param_value+str_index, temp_str, COMMA_DELIMITER)))
    {
        if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(temp_str,strlen(temp_str), &filter_value) == DP_API_STATUS_OK)
        {
            if(service_filters[filter_index].filter.service_type_info.service_type_count == MAX_SERVICE_TYPE)
                break;  /*Max no of type value reached */

            service_filters[filter_index].filter.service_type_info.service_type[type_index] = filter_value;

            if(service_filters[filter_index].filter.service_type_info.service_type_count == 0)
            {
                (*filter_count)++;
                service_filters[filter_index].tag = CMDC_REQUEST_FILTER_SERVICE_TYPE;

            }
            service_filters[filter_index].filter.service_type_info.service_type_count++;
            type_index++;
            str_index += src_index;
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DP_LOG_ERROR(("ParseTypeRequestFilter: Parse Type Invalied Paramter  "));
            break;
        }
    }

    DP_LOG_FN_EXIT(status);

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
    USHORT src_index = 0, str_index = 0, genre_index = 0;
    UBYTE temp_str[MAX_DEF_STRING_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("ParseGenreRequestFilter");
    DP_LOG_FN_ENTRY();

    for( ;filter_index < *filter_count && (service_filters[filter_index]).tag != CMDC_REQUEST_FILTER_SERVICE_GENRE;filter_index++);

    genre_index = service_filters[filter_index].filter.genre_list_type.genre_type_count;

    while ((src_index = DPA_JSON_UTIL_GetWordFromPath(param_value+str_index, temp_str, COMMA_DELIMITER)))
    {
        if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(temp_str,strlen(temp_str), &filter_value) == DP_API_STATUS_OK)
        {
            if(service_filters[filter_index].filter.genre_list_type.genre_type_count == MAX_SERVICE_GENRE_INFO_ID_LIST)
                break;  /*Max no of genre value reached */

            service_filters[filter_index].filter.genre_list_type.genre_list[genre_index] = filter_value;

            if(service_filters[filter_index].filter.genre_list_type.genre_type_count == 0)
            {
                (*filter_count)++;
                service_filters[filter_index].tag = CMDC_REQUEST_FILTER_SERVICE_GENRE;
                *is_genre = TRUE;
            }
            service_filters[filter_index].filter.genre_list_type.genre_type_count++;
            genre_index++;
            str_index += src_index;
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DP_LOG_ERROR(("ParseGenreRequestFilter: Parse Genre Invalied Paramter  "));
            break;
        }
    }

    DP_LOG_FN_EXIT(status);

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

    DP_DECLARE_FUNCTION("DPA_JSON_CMDC_ComposeJsonError");
    DP_LOG_FN_ENTRY();

    if( !json_resp || !error_source )
    {
        DP_LOG_ERROR(("Invalied Params "));
    }
    else
    {
        strncpy((char*)json_error_msg.error_source, (const char*)error_source, strlen((const char*)error_source));
        json_error_msg.error_source[strlen((const char*)error_source)] = '\0';

        if(!SYSTEM_STATUS_IS_OK(status = GetJsonErrorCodes(&json_error_msg, cmdc_err_status)))
        {
            DP_LOG_ERROR(("GetJsonErrorCodes Failed "));
        }
        /* Clear exising json buffer */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Clear_Buffer(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_Clear_Buffer Failed "));
        }
        /* Start the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartObject Failed "));
        }
        /* Add the "services" object */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, "services")))
        {
            DP_LOG_ERROR(("VWS_JSON_AddItem Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartObject Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndObject Failed "));
        }
        /* Add the header */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Common_Header_To_JSON(json_resp, HEAD_COUNT_ZERO_FOR_ERROR)))
        {
            DP_LOG_ERROR(("VWS_Format_Common_Header_To_JSON Failed "));
        }
        /* Add the error message */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_CMDC_Error_To_JSON(json_resp, (const char*)json_error_msg.error_code, (const char*)json_error_msg.error_desc)))
        {
            DP_LOG_ERROR(("VWS_Format_CMDC_Error_To_JSON Failed "));
        }
        /* End the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndObject Failed "));
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status( json_resp, json_error_msg.http_code);

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,TRUE)))
            {
                DP_LOG_ERROR(("VWS_JSON_Flush_Buffer Failed "));
            }
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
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

    DP_DECLARE_FUNCTION("GetJsonErrorCodes");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("Error Source: %s Error Code: %s Error Desc: %s System Status 0x%X",json_err_msg->error_source, json_err_msg->error_code, json_err_msg->error_desc, cmdc_ret_status))

    if(json_err_msg->error_source && json_err_msg->error_code && json_err_msg->error_desc)
    {
        offset += sprintf((char*)(json_err_msg->error_desc)+offset," [ ");

        /* EDataUnavailable : "CMDC" data unavailable */
        if(cmdc_ret_status == DP_API_STATUS_NO_DATA)
        {
            json_err_msg->http_code = HTTP_CODE_DATA_UNAVAILABLE;
            strncpy((char*)json_err_msg->error_code,
                (const char*)JSON_ERROR_CODE_DATA_UNAVAILABLE,
                strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                    JSON_ERROR_DESC_CODE_E1000, json_err_msg->error_source, JSON_ERROR_DESC_DATA_UNAVAILABLE);
        }
        /* EBadRequest : invalid parameter : "param_name" */
        else if(cmdc_ret_status == DP_API_STATUS_INVALID_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_BAD_REQUEST;
            strncpy((char*)json_err_msg->error_code,
                (const char*)JSON_ERROR_CODE_BAD_REQUEST,
                strlen(JSON_ERROR_CODE_BAD_REQUEST));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_BAD_REQUEST)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1001, JSON_ERROR_DESC_BAD_REQUEST, json_err_msg->error_source);
        }
        /* EGeneralError : "CMDC" internal error */
        else if(cmdc_ret_status == DP_API_STATUS_INTERNAL_SERVER_ERROR)
        {
            json_err_msg->http_code = HTTP_CODE_INTERNAL_ERROR;
            strncpy((char*)json_err_msg->error_code,
                (const char*)JSON_ERROR_CODE_GENERAL_ERROR,
                strlen(JSON_ERROR_CODE_GENERAL_ERROR));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_GENERAL_ERROR)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                JSON_ERROR_DESC_CODE_E1005, json_err_msg->error_source, JSON_ERROR_DESC_GENERAL_ERROR);
        }
        /* EMissingParameter : mandatory parameter missing "param_name" */
        else if(cmdc_ret_status == DP_API_STATUS_INVALID_MANDATORY_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_MANDATORY_PARAM_MISSING;
            strncpy((char*)json_err_msg->error_code,
                (const char*)JSON_ERROR_CODE_MANDATORY_FIELD_MISSING,
                strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1010, JSON_ERROR_DESC_MANDATORY_FIELD_MISSING, json_err_msg->error_source);
        }

        offset += sprintf((char*)(json_err_msg->error_desc)+offset," ] ");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DP_LOG_INFO1(("GetJsonErrorCodes Error Desc - %s \n",json_err_msg->error_desc));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static void DP_SDBM_NotificationCb(SDBM_CLIENT_HANDLE handle, ULONG event, void *payload)
{
    DP_DECLARE_FUNCTION("DP_SDBM_NotificationCb");
    DP_LOG_FN_ENTRY();

    switch(event)
    {
        case EVENT_SDBM_BAT_UPDATED:
        case EVENT_SDBM_SDT_UPDATED:
        {
            DP_LOG_INFO1(("notification received from SDBM, event: %d", event));
            break;
        }
        default:
            break;
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}

SYSTEM_STATUS DPA_JSON_SDB_Init(void)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    SDBM_CLIENT_PARAMS  tcont_sdbm_params = {{0U}};

    DP_DECLARE_FUNCTION("DPA_JSON_SDB_Init");
    DP_LOG_FN_ENTRY();

    /*Fill the SDBM client parms for tuner container*/
    snprintf((char *)tcont_sdbm_params.name, MAX_CLIENT_NAME_LENGTH, DPA_COMP_NAME);
    tcont_sdbm_params.callback = DP_SDBM_NotificationCb;

    /*Register Tuner container with SDBM client*/
    status = SDBM_API_RegisterClient(&tcont_sdbm_params, &f_dp_sdbm_handle);
    DP_LOG_INFO1(("SDBM_API_RegisterClient: status[%d] handle[0x%x]", status, f_dp_sdbm_handle));

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPA_JSON_SDB_Term(void)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;

    /*Deregister TUNER Container as client from SDBM*/
    status = SDBM_API_DeRegisterClient(f_dp_sdbm_handle);

    return status;
}

SDBM_CLIENT_HANDLE DPA_JSON_SDB_GetHandle(void)
{
    return f_dp_sdbm_handle;
}


