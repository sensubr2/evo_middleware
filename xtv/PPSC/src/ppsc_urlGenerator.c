/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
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
*  File Name         : ppsc_urlGenerator.c
*  Author            : Raviteja K
*  Originated        :
*
*  Description       : This file contains implementation required for PSSC URL generation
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
#include "ppsc_urlConfig.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define PPSC_PPS_ALIAS_STRING                       "/pps"
#define PPSC_INVALID_REQUEST_PARAM_INDEX            (-1)

static PPSC_Urlg_Request_Config_t * PPSC_UrlgGetRequestConfig(PPSC_API_REQUEST_TYPE e_request_type);
static PPSC_INT_STATUS PPSC_GroupPlannerItemsParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group);
static PPSC_INT_STATUS PPSC_UrlgGroupReqParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group);
static PPSC_Request_Param_Config_t*  PPSC_UrlgGetOptParameterConfig(PPSC_API_REQUEST_PARAM_TYPE ui_param_id);
static PPSC_INT_STATUS PPSC_AppendURLString(const char *str,char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendBooleanToUrl(bool bool_val, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendINtToUrl(uint32_t int_val, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendSyslocToUrl(SYSTEMLOCATOR_Handle sys_loc_handle, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendSysStrToUrl(SYSTEMSTRING_Handle sys_str_handle, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendSyslangToUrl(SYSTEMLANG_ISO639 sys_lang, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendSysTimeToUrl(SYSTEMTIME_TIMEDATE time_val, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendEnumToUrl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,uint32_t enum_val, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendBitFieldToUrl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,uint32_t enum_val, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_GetStringFromHandle(SYSTEMSTRING_Handle sys_str_hdl, char **string);
static PPSC_INT_STATUS PPSC_UrlgAppend_BasicDataType(char *req_url, uint32_t *p_url_len,
                                             char *pre_str,
                                             uint32_t type,
                                             PPSC_API_Filter_Value_t *value,
                                             PPSC_API_REQUEST_PARAM_TYPE paramId,
                                             uint32_t l_index,
                                             const URLG_Param_Group_t *p_param_groupArr);
static PPSC_INT_STATUS PPSC_UrlgFormOptParamStr(char *req_url, uint32_t *p_url_len, const URLG_Param_Group_t *p_param_groupArr);
static PPSC_INT_STATUS PPSC_UrlgFreeParamGroup(URLG_Param_Group_t *p_param_groupArr);
static PPSC_INT_STATUS PPSC_UrlgFormURIParamStr(char *req_url, uint32_t *p_url_len,PPSC_API_REQUEST_TYPE  request_type,const URLG_Param_Group_t *p_param_groupArr);
static PPSC_Request_Param_Config_t*  PPSC_UrlgGetUriParameterConfig(PPSC_API_REQUEST_TYPE  request_type,PPSC_API_REQUEST_PARAM_TYPE ui_param_id);
static char* PPSC_EnumValMappingStr(PPSC_API_REQUEST_PARAM_TYPE filter_param_id, uint32_t enum_val);
static uint32_t PPSC_UrlgGetBitMapValMappingVal(const PPSC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          uiIndex);
static char* PPSC_UrlgGetBitMapValMappingStr(PPSC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          bitMapVal);
static PPSC_Param_BitMap_Value_Mapping_t* PPSC_UrlgGetBitMapValueMapping(PPSC_API_REQUEST_PARAM_TYPE filter_param_id);
static PPSC_INT_STATUS PPSC_UrlgAppendSortStr(char *req_url,uint32_t *p_url_len,PPSC_INT_REQUEST_PARAMETERS req_params);
static PPSC_INT_STATUS PPSC_UrlgAppendSortStrPerReq(char *req_url,uint32_t *p_url_len,PPSC_API_LIST_SORT_PARAM sort_param);
static char* PPSC_UrlGetSortParamPreStr(PPSC_API_LIST_SORT_TYPE req_param_id);

static PPSC_INT_STATUS PPSC_AppendURIUrl(SYSTEMSTRING_Handle uri, const char *pre_str, char *req_url, uint32_t *p_url_len);
static PPSC_INT_STATUS PPSC_AppendDependentFilterTourl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,
                                                      PPSC_API_Filter_Value_t *value,
                                                      const char *pre_str,
                                                      const URLG_Param_Group_t *p_param_groupArr,
                                                      uint32_t l_index,
                                                      char *req_url, uint32_t *p_url_len);
static PPSC_Param_Dependent_Filter_Mapping *PPSC_GetDependentFilterMapping(PPSC_API_REQUEST_PARAM_TYPE filter_param_id);
static bool PPSCUrlgParamSet(PPSC_API_REQUEST_PARAM          *req_param,
                            uint32_t                        num_query_params,
                            PPSC_API_REQUEST_PARAM_TYPE     param_type,
                            uint32_t                        *p_param_indx);
static PPSC_INT_STATUS PPSC_GroupCatalogItemParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group);
static PPSC_INT_STATUS PPSC_GroupGetPVRParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group);
static uint32_t PPSC_UrlgGetNumberUriParams(PPSC_API_REQUEST_TYPE e_request_type);
static PPSC_INT_STATUS PPSC_AppendConfigInfoToUrl(uint32_t filter_param_id, const char *pre_str, char *req_url, uint32_t *p_url_len);
static uint32_t PPSC_UrlgGetNumOptConfigParams(PPSC_API_REQUEST_TYPE req_type);
static uint32_t PPSC_UrlgGetMaxNumContentIdParmas(PPSC_API_REQUEST_TYPE req_type);
static bool PPSC_UrlgIsFilterSet(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,const URLG_Param_Group_t *p_param_groupArr);
static void PPSC_UrlgSortURIParamsArray(PPSC_Urlg_Request_Config_t *p_request_config, PPSC_API_Filter_Info_t *filter_params, uint32_t num_params);
static int PPSC_UrlgCompareOrder(PPSC_Urlg_Request_Config_t *p_request_config,
                                  uint32_t                   filter_param_id_1,
                                  uint32_t                   filter_param_id_2);
/*******************************************************************************
 *  Function Name : PPSC_UrlgGetRequestConfig
 *  Description   : This function will request config for corresponding request type.
 *
 *  Parameters    : [in] e_request_type => request type
 *
 *  Changes       :
 *  Returns       : p_request_config => request config for corresponding request type
 ******************************************************************************/
static PPSC_Urlg_Request_Config_t * PPSC_UrlgGetRequestConfig(PPSC_API_REQUEST_TYPE e_request_type)
{
    PPSC_Urlg_Request_Config_t *p_request_config = NULL;
    PPSC_Urlg_Request_Config_t *p_request_ronfig_array;

    PPSC_FN_ENTRY("PPSC_UrlgGetRequestConfig");

    if ((e_request_type > PPSC_API_REQUEST_TYPE_START) && (e_request_type < PPSC_API_REQUEST_TYPE_END))
    {
        p_request_ronfig_array = PPSC_Urlg_Get_RequestConfigInfo();
        if (p_request_ronfig_array[e_request_type].req_type == e_request_type)
        {
            p_request_config = &p_request_ronfig_array[e_request_type];
        }
    }

    PPSC_FN_EXIT(0U);

    return p_request_config;
}


/*******************************************************************************
 *  Function Name : PPSC_UrlgGetNumberUriParams
 *  Description   : This function will return number of URI params for corresponding request type.
 *
 *  Parameters    : [in] e_request_type => request type
 *
 *  Changes       :
 *  Returns       : ui_total_num_of_uri_params => number of URI params
 ******************************************************************************/
static uint32_t PPSC_UrlgGetNumberUriParams(PPSC_API_REQUEST_TYPE e_request_type)
{
    uint32_t                    ui_total_num_of_uri_params = 0U;
    PPSC_Urlg_Request_Config_t *req_conf_arr;

    PPSC_FN_ENTRY("PPSC_UrlgGetNumberUriParams");

    if ((e_request_type > PPSC_API_REQUEST_TYPE_START) && (e_request_type < PPSC_API_REQUEST_TYPE_END))
    {
        req_conf_arr = PPSC_Urlg_Get_RequestConfigInfo();
        if (req_conf_arr[e_request_type].req_type == e_request_type)
        {
            ui_total_num_of_uri_params = req_conf_arr[e_request_type].number_of_uri_params;
        }
    }

    PPSC_FN_EXIT(ui_total_num_of_uri_params);

    return ui_total_num_of_uri_params;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGroupConfigInfo
 *  Description   : This function will group config info into URI and OPtional params
 *
 *  Parameters    : [in] request_type => request type
 *                  [in] p_param_group => param group
 *                  [in] l_uri_index => URI index in param group
 *                  [in] l_opt_index => optional pram index
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_UrlgGroupConfigInfo(PPSC_API_REQUEST_TYPE request_type, URLG_Param_Group_t *p_param_group, uint32_t l_uri_index, uint32_t l_opt_index)
{
    PPSC_Param_Config_Info_Mapping_t * p_config_info_mapping = NULL;
    PPSC_Param_Config_Info_Mapping_t *l_config_info_mapping = NULL;
    uint32_t                         l_index = 0U;

    p_config_info_mapping = PPSC_Urlg_Get_ConfigInfoMapping();

    for (l_index = 0U;l_index < PPSC_MAX_CONFIG_REQ_TYPE; l_index++)
    {
        if (p_config_info_mapping[l_index].req_type == request_type)
        {
            l_config_info_mapping = &(p_config_info_mapping[l_index]);
            break;
        }
    }

    if (NULL != l_config_info_mapping)
    {
        for (l_index = 0U ;l_index < l_config_info_mapping->num_uri_params; l_index++)
        {
            p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].filter_param_id = l_config_info_mapping->uri_param_id[l_index];
            p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].value.str_handle = NULL;
            l_uri_index++;
        }

        for (l_index = 0U ;l_index < l_config_info_mapping->num_opt_params; l_index++)
        {
            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = l_config_info_mapping->opt_param_id[l_index];
            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = NULL;
            l_opt_index++;
        }
    }

    p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = l_uri_index;
    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = l_opt_index;

    return;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetNumOptConfigParams
 *  Description   : This function will return number of optional parameters that are config params
 *
 *  Parameters    : [in] req_type => request type
 *
 *  Changes       :
 *  Returns       : num of optional config params
 ******************************************************************************/
static uint32_t PPSC_UrlgGetNumOptConfigParams(PPSC_API_REQUEST_TYPE req_type)
{
    uint32_t                            num_cfg_opt_params = 0U;
    PPSC_Param_Config_Info_Mapping_t    *p_config_info_mapping = NULL;
    uint32_t                            l_index = 0U;

    PPSC_FN_ENTRY("PPSC_UrlgGetNumOptConfigParams");

    p_config_info_mapping = PPSC_Urlg_Get_ConfigInfoMapping();

    for (l_index = 0U;l_index < PPSC_MAX_CONFIG_REQ_TYPE; l_index++)
    {
        if (p_config_info_mapping[l_index].req_type == req_type)
        {
            num_cfg_opt_params = p_config_info_mapping[l_index].num_opt_params;
            break;
        }
    }

    PPSC_FN_EXIT(num_cfg_opt_params);
    return num_cfg_opt_params;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetMaxNumContentIdParmas
 *  Description   : This function will return number of config params for request type
 *
 *  Parameters    : [in] req_type => request type
 *
 *  Changes       :
 *  Returns       : num of content ID params
 ******************************************************************************/
static uint32_t PPSC_UrlgGetMaxNumContentIdParmas(PPSC_API_REQUEST_TYPE req_type)
{
    uint32_t    num_params = 0U;

    if (PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS == req_type)
    {
        num_params = 2U;
    }

    return num_params;
}

/*******************************************************************************
 *  Function Name : PPSC_GroupPlannerItemsParams
 *  Description   : This function will group filter params set in URI part and optional part for planner item request
 *
 *  Parameters    : [in] req_params => request parameters
 *                  [in/out] p_param_group => param group
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if grouping is successful
 *                  PPSC_INT_STATUS_NOT_OK => if grouping failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GroupPlannerItemsParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group)
{

    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;
    uint32_t                    l_index = 0U;
    uint32_t                    l_opt_index = 0U;
    uint32_t                    l_num_of_params = 0U;
    PPSC_API_REQUEST_PARAM      *listing_params = NULL;
    uint32_t                    l_num_of_uri_params = 0U;
    uint32_t                    l_uri_index = 0U;
    uint32_t                    num_cfg_opt_params = 0U;
    bool                        is_param_set = false;
    uint32_t                    param_indx = PPSC_INVALID_REQUEST_PARAM_INDEX;
    uint32_t                    l_indx = 0U;
    uint32_t                    max_num_content_ids = 0U;

    PPSC_FN_ENTRY("PPSC_GroupPlannerItemsParams");

    l_num_of_params = req_params.request.query_planner_request->num_query_params;
    listing_params = req_params.request.query_planner_request->query_params;

    l_num_of_uri_params = PPSC_UrlgGetNumberUriParams(req_params.request_type);
    if(l_num_of_uri_params > 0)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = PPSC_MALLOC(l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params, 0x00, (l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = l_num_of_uri_params;
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = 0U;
    }

    num_cfg_opt_params = PPSC_UrlgGetNumOptConfigParams(req_params.request_type);
    max_num_content_ids = PPSC_UrlgGetMaxNumContentIdParmas(req_params.request_type);

    if ((num_cfg_opt_params + l_num_of_params + max_num_content_ids) > 0)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = PPSC_MALLOC((l_num_of_params + num_cfg_opt_params + max_num_content_ids) * sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params, 0x00, ((l_num_of_params + num_cfg_opt_params + max_num_content_ids) * sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = (l_num_of_params + num_cfg_opt_params + max_num_content_ids);
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = 0U;
    }
    PPSC_DBG_INFO(("l_num_of_params: %d",l_num_of_params));

    for (l_index = 0U;l_index < l_num_of_params;l_index++)
    {
        PPSC_DBG_INFO(("l_index: %d param type %lu",l_index, listing_params[l_index].param_type));

        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;

        switch (listing_params[l_index].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.syslang_handle = &(listing_params[l_index].param.request_lang);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.query_item_limit);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.query_item_offset);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.query_item_total);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.catalog_item_type);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.catalog_item_state);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP:
                is_param_set = PPSCUrlgParamSet(listing_params,
                                  l_num_of_params,
                                  (PPSC_API_REQUEST_PARAM_TYPE)PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP,
                                  &param_indx);
                if (!is_param_set)
                {
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.metadata_pset_group);
                }
                else
                {
                    l_opt_index--;
                }
                break;
            case PPSC_API_REQUEST_PARAM_TYPE_B_COLLAPSE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.collapse);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_IS_PLAYED:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.is_played);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_BOOKING_PENDING:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.booking_pending);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_ADULT:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.adult);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_metadata);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_fragments);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_private_data);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_conflicted_items);
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_LIST_ONLY_CONFLICTED_ITEMS:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.list_only_conflicted_items);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_I_PARENTAL_RATING:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.parental_rating);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_SERIES_ID:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.series_id);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.notification_handle);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.pset_string);
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP:
                 p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.pset_channel_string);
                 break;


            case PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL:
                if (SYSTEMSTRING_NULL_HANDLE != listing_params[l_index].param.query_item_page_url)
                {
                    l_opt_index = 0U;
                    PPSC_FREE(p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params);
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = PPSC_MALLOC(sizeof(PPSC_API_Filter_Info_t));
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = 1;
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.query_item_page_url);
                    /*This is to break for loop*/
                    l_index = l_num_of_params;
                }
                else
                {
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.query_item_page_url);
                }
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                {
                    for (l_indx = 0U; l_indx < listing_params[l_index].param.content_id_list->num_identifiers; l_indx++)
                    {
                        PPSC_DBG_INFO(("Identifier[%lu] type 0x%x", l_indx, listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier_type));
                        /*While grouping make sure post dependent filter comes next to pre dependent*/
                        if (PPSC_API_CONTENT_IDENTIFIER_TYPE_S_CONTENT_ID == listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier_type)
                        {
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_CONTENT_ID;
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.sysloc_handle = &(listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier.locator);
                        }
                        else if (PPSC_API_CONTENT_IDENTIFIER_TYPE_S_INSTANCE_ID == listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier_type)
                        {
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index + 1].filter_param_id = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_INSTANCE_ID;
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index + 1].num_of_values = 1;
                            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index + 1].value.sysloc_handle = &(listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier.locator);
                        }
                    }
                    l_opt_index = l_opt_index + l_indx;
                }
                break;

            default:
                break;
        }
        l_opt_index++;
    }

    /*check if config params are required*/
    PPSC_UrlgGroupConfigInfo(req_params.request_type,p_param_group,l_uri_index,l_opt_index);

    PPSC_FN_EXIT(l_status);
    return l_status;

}

/*******************************************************************************
 *  Function Name : PPSC_GroupCatalogItemParams
 *  Description   : This function will group filter params set in URI part and optional part for personal catalog item
 *
 *  Parameters    : [in] req_params => request parameters
 *                  [in/out] p_param_group => param group
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if grouping is successful
 *                  PPSC_INT_STATUS_NOT_OK => if grouping failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GroupCatalogItemParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group)
{

    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;
    uint32_t                    l_index = 0U;
    uint32_t                    l_opt_index = 0U;
    uint32_t                    l_uri_index = 0U;
    uint32_t                    l_num_of_params = 0U;
    PPSC_API_REQUEST_PARAM      *listing_params = NULL;
    uint32_t                    l_num_of_uri_params = 0U;
    uint32_t                    l_indx = 0U;
    bool                        is_param_set = false;
    uint32_t                    param_indx = PPSC_INVALID_REQUEST_PARAM_INDEX;

    PPSC_FN_ENTRY("PPSC_GroupCatalogItemParams");

    l_num_of_params = req_params.request.personal_catalog_item_request->num_item_params;
    listing_params = req_params.request.personal_catalog_item_request->catalog_item_params;

    l_num_of_uri_params = PPSC_UrlgGetNumberUriParams(req_params.request_type);
    if(l_num_of_uri_params > 0)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = PPSC_MALLOC(l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params, 0x00, (l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = l_num_of_uri_params;
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = 0U;
    }

    if (l_num_of_params > l_num_of_uri_params)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = PPSC_MALLOC((l_num_of_params - l_num_of_uri_params)* sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params, 0x00, ((l_num_of_params - l_num_of_uri_params)* sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = l_num_of_params - l_num_of_uri_params;
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = 0U;
    }

    for (l_index = 0U;l_index < l_num_of_params;l_index++)
    {
        switch (listing_params[l_index].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.syslang_handle = &(listing_params[l_index].param.request_lang);
                l_opt_index++;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP:
                is_param_set = PPSCUrlgParamSet(listing_params,
                                  l_num_of_params,
                                  (PPSC_API_REQUEST_PARAM_TYPE)PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP,
                                  &param_indx);
                if (!is_param_set)
                {
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                    p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.int_value = &(listing_params[l_index].param.metadata_pset_group);
                    l_opt_index++;
                }
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_metadata);
                l_opt_index++;
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_fragments);
                l_opt_index++;
                break;
        
            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_private_data);
                l_opt_index++;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.bool_value = &(listing_params[l_index].param.include_conflicted_items);
                l_opt_index++;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.pset_string);
                l_opt_index++;
                break;

                case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP:
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_opt_index].value.str_handle = &(listing_params[l_index].param.pset_channel_string);
                l_opt_index++;
                break;


            default:
                break;
        }
    }

    for (l_index = 0U;l_index < l_num_of_params;l_index++)
    {
        switch (listing_params[l_index].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                {
                    for (l_indx = 0U; l_indx < listing_params[l_index].param.content_id_list->num_identifiers; l_indx++)
                    {
                        PPSC_DBG_INFO(("Identifier[%lu] type 0x%x", l_indx, listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier_type));

                        if (PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI == listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier_type)
                        {
                            p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].filter_param_id = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_URI;
                            p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].num_of_values = 1;
                            p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].value.sysloc_handle = &(listing_params[l_index].param.content_id_list->identifier_list[l_indx].identifier.locator);
                            l_uri_index++;
                            break;
                        }
                    }
                }
                break;

            default:
                break;
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;

}

/*******************************************************************************
 *  Function Name : PPSC_GroupGetPVRParams
 *  Description   : This function will group filter params set in URI part and optional part for get pvr request
 *
 *  Parameters    : [in] req_params => request parameters
 *                  [in/out] p_param_group => param group
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if grouping is successful
 *                  PPSC_INT_STATUS_NOT_OK => if grouping failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GroupGetPVRParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group)
{

    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;
    uint32_t                    l_index = 0U;
    uint32_t                    l_opt_index = 0U;
    uint32_t                    l_uri_index = 0U;
    uint32_t                    l_num_of_params = 0U;
    PPSC_API_REQUEST_PARAM      *listing_params = NULL;
    uint32_t                    l_num_of_uri_params = 0U;

    PPSC_FN_ENTRY("PPSC_GroupGetPVRParams");

    l_num_of_params = req_params.request.get_pvr_request->num_get_pvr_params;
    listing_params = req_params.request.get_pvr_request->get_pvr_params;

    l_num_of_uri_params = PPSC_UrlgGetNumberUriParams(req_params.request_type);
    if(l_num_of_uri_params > 0)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = PPSC_MALLOC(l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params, 0x00, (l_num_of_uri_params * sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = l_num_of_uri_params;
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_URI].num_params = 0U;
    }

    if (l_num_of_params > l_num_of_uri_params)
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = PPSC_MALLOC((l_num_of_params - l_num_of_uri_params)* sizeof(PPSC_API_Filter_Info_t));
        if(NULL != p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params)
        {
            memset(p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params, 0x00, ((l_num_of_params - l_num_of_uri_params)* sizeof(PPSC_API_Filter_Info_t)));
            p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = l_num_of_params - l_num_of_uri_params;
        }
    }
    else
    {
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].filter_params = NULL;
        p_param_group[PPSC_URLG_PARAM_GROUP_OPT].num_params = 0U;
    }

    for (l_index = 0U;l_index < l_num_of_params;l_index++)
    {
        switch (listing_params[l_index].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].filter_param_id = listing_params[l_index].param_type;
                p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].num_of_values = 1;
                p_param_group[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_uri_index].value.str_handle = &(listing_params[l_index].param.pvr_source);
                l_uri_index++;
                break;

            default:
                break;
        }
    }

    /*set config params*/
    PPSC_UrlgGroupConfigInfo(req_params.request_type,p_param_group,l_uri_index,l_opt_index);

    PPSC_FN_EXIT(l_status);
    return l_status;

}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGroupReqParams
 *  Description   : This function will group filter params set in URI part and optional part based on req type
 *
 *  Parameters    : [in] req_params => request parameters
 *                  [in/out] p_param_group => param group
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if grouping is successful
 *                  PPSC_INT_STATUS_NOT_OK => if grouping failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgGroupReqParams(PPSC_INT_REQUEST_PARAMETERS req_params, URLG_Param_Group_t *p_param_group)
{
    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_UrlgGroupReqParams");

    switch (req_params.request_type)
    {
        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            l_status= PPSC_GroupPlannerItemsParams(req_params, p_param_group);
            break;

        case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
            l_status= PPSC_GroupCatalogItemParams(req_params, p_param_group);
            break;

        case PPSC_API_REQUEST_TYPE_GET_PVRS:
            l_status= PPSC_GroupGetPVRParams(req_params, p_param_group);
            break;

        default:
            break;
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetOptParameterConfig
 *  Description   : This function will return filter config for filter param id
 *
 *  Parameters    : [in] ui_param_id => filter param id
 *
 *  Changes       :
 *  Returns       : p_param_config => filter config for filter param id
 ******************************************************************************/
static PPSC_Request_Param_Config_t*  PPSC_UrlgGetOptParameterConfig(PPSC_API_REQUEST_PARAM_TYPE ui_param_id)
{
    PPSC_Request_Param_Config_t *p_param_config = NULL;
    PPSC_Request_Param_Config_t *l_optionaParamInfo = NULL;

    PPSC_FN_ENTRY("PPSC_UrlgGetOptParameterConfig");

    l_optionaParamInfo = PPSC_Urlg_Get_OptionaParamInfo();

    if (ui_param_id < PPSC_MAX_OPTIONAL_PARAMS)
    {
        p_param_config = &l_optionaParamInfo[ui_param_id];
    }

    PPSC_FN_EXIT(0U);
    return p_param_config;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetUriParameterConfig
 *  Description   : This function will return filter config for filter param id for req type
 *
 *  Parameters    : [in] request_type request type
 *                  [in] ui_param_id => filter param id
 *
 *  Changes       :
 *  Returns       : p_param_config => filter config for filter param id
 ******************************************************************************/
static PPSC_Request_Param_Config_t*  PPSC_UrlgGetUriParameterConfig(PPSC_API_REQUEST_TYPE  request_type,PPSC_API_REQUEST_PARAM_TYPE ui_param_id)
{
    PPSC_Request_Param_Config_t *p_param_config = NULL;
    uint32_t                    lIndex = 0U;
    PPSC_Urlg_Request_Config_t  *p_request_config = PPSC_UrlgGetRequestConfig(request_type);

    PPSC_FN_ENTRY("PPSC_UrlgGetUriParameterConfig");

    for (lIndex = 0U; lIndex < p_request_config->number_of_uri_params; lIndex++)
    {
        if (p_request_config->uri_params[lIndex].req_param_id == ui_param_id)
        {
            p_param_config = &p_request_config->uri_params[lIndex];
            break;
        }
    }

    PPSC_FN_EXIT(0U);
    return p_param_config;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendURLString
 *  Description   : This function will append string to url
 *
 *  Parameters    : [in] str => string to be appended to url
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if string append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if string append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendURLString(const char *str,char *req_url, uint32_t *p_url_len)
{
    size_t                      strSize = 0U;
    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_AppendURLString");

    strSize = strlen((char *)str);

    if ((*p_url_len + strSize) < HTTP_REQUEST_URL_MAX_LEN)
    {
        strcat(req_url, (char *)str);
        *p_url_len += strSize;
    }
    else
    {
        l_status = PPSC_INT_STATUS_NOT_OK;
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendBooleanToUrl
 *  Description   : This function will append bool to url
 *
 *  Parameters    : [in] bool_val => boolean to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendBooleanToUrl(bool bool_val, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_AppendBooleanToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        if (true == bool_val)
        {
            l_status = PPSC_AppendURLString((char *)"true",req_url,p_url_len);
        }
        else if (false == bool_val)
        {
            l_status = PPSC_AppendURLString((char *)"false",req_url,p_url_len);
        }
        else
        {
            /* MISRA */
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendINtToUrl
 *  Description   : This function will append int to url
 *
 *  Parameters    : [in] int_val => integer to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendINtToUrl(uint32_t int_val, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS   l_status = PPSC_INT_STATUS_OK;
    char           l_str[11] = "";

    PPSC_FN_ENTRY("PPSC_AppendINtToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        (void)snprintf((char *)l_str, 10, "%d", int_val);
        l_status = PPSC_AppendURLString(l_str,req_url,p_url_len);
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendSyslocToUrl
 *  Description   : This function will append sysloc to url
 *
 *  Parameters    : [in] sys_loc_handle => system locator to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendSyslocToUrl(SYSTEMLOCATOR_Handle sys_loc_handle, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS               l_status = PPSC_INT_STATUS_OK;
    SYSTEMLOCATOR_Protocol      l_locator_protocol = SYSTEMLOCATOR_PROTOCOL_INVALID;
    char                     l_loc_str[128] = {0U};

    PPSC_FN_ENTRY("PPSC_AppendSyslocToUrl");

    if ((SYSTEMLOCATOR_NULL_HANDLE != sys_loc_handle) &&
        (SYSTEMLOCATOR_ILLEGAL_HANDLE != sys_loc_handle))
    {
        l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

        if (PPSC_INT_STATUS_OK == l_status)
        {
            (void)SYSTEMLOCATOR_GetProtocol(sys_loc_handle, &l_locator_protocol);

            if (SYSTEMLOCATOR_PROTOCOL_GENERIC_ID == l_locator_protocol)
            {
                if (SYSTEMLOCATOR_GetStringProperty(sys_loc_handle,
                                                   SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                   SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                                                   (uint8_t *)l_loc_str) != SYSTEMLOCATOR_STATUS_OK)
                {
                    PPSC_DBG_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
                }
                else if (!strcmp((char *)l_loc_str, ""))
                {
                    PPSC_DBG_ERROR(("system locator string is empty"));
                }
                else
                {
                    l_status = PPSC_AppendURLString(l_loc_str,req_url,p_url_len);
                }
            }
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_GetStringFromHandle
 *  Description   : This function will extract string from system string handle
 *
 *  Parameters    : [in] sys_str_hdl => system string to be extracted
 *                  [in/out] string => string extracted
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GetStringFromHandle(SYSTEMSTRING_Handle sys_str_hdl, char **string)
{
    PPSC_INT_STATUS   l_status         = PPSC_INT_STATUS_OK;
    uint32_t        lBytelength     = 0U, lActualLength = 0U;
    char         *lStr           = NULL;

    PPSC_FN_ENTRY("PPSC_GetStringFromHandle");

    if (SYSTEMSTRING_GetByteLength(sys_str_hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        PPSC_DBG_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
        l_status         = PPSC_INT_STATUS_NOT_OK;
    }
    else if ((lStr = (char*)PPSC_MALLOC(lBytelength + 1U)) == NULL)
    {
        PPSC_DBG_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
        l_status         = PPSC_INT_STATUS_NOT_OK;
    }
    else if (0U != lBytelength)
    {
        if (SYSTEMSTRING_GetBytes(sys_str_hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, (uint8_t *)lStr) != SYSTEMSTRING_STATUS_OK)
        {
            PPSC_FREE(lStr);
            lStr = NULL;
        }
        else
        {
            l_status = PPSC_INT_STATUS_OK;
        }
    }
    else
    {
            l_status = PPSC_INT_STATUS_OK;
    }

    if ((PPSC_INT_STATUS_OK == l_status) && (NULL  != lStr))
    {
        *(lStr + lActualLength) = (char)'\0';
        *string = lStr;
    }

    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendSysStrToUrl
 *  Description   : This function will append system string to url
 *
 *  Parameters    : [in] sys_str_handle => system string handle to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendSysStrToUrl(SYSTEMSTRING_Handle sys_str_handle, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS               l_status = PPSC_INT_STATUS_OK;
    char                       *l_str     = NULL;

    PPSC_FN_ENTRY("PPSC_AppendSysStrToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        if (sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
        {
            if (PPSC_GetStringFromHandle(sys_str_handle, &l_str) != PPSC_INT_STATUS_OK)
            {
                PPSC_DBG_ERROR(("PPSC_GetStringFromHandle Failed"));
            }
            else
            {
                l_status = PPSC_AppendURLString(l_str,req_url,p_url_len);
                PPSC_FREE(l_str);
            }
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendSyslangToUrl
 *  Description   : This function will append system language to url
 *
 *  Parameters    : [in] sys_lang => system langauge to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendSyslangToUrl(SYSTEMLANG_ISO639 sys_lang, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS           l_status = PPSC_INT_STATUS_OK;
    SYSTEMLANG_ISO639_CODE  l_sys_lang_code;
    char                 l_str[32] = "";

    PPSC_FN_ENTRY("PPSC_AppendSyslangToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        if (SYSTEMLANG_GetIso639Code(sys_lang, &l_sys_lang_code) != SYSTEMLANG_STATUS_OK)
        {
            PPSC_DBG_ERROR(("Failed to get iso 639 code"));
        }
        else
        {
            (void)snprintf((char *)l_str, 32, "%c%c%c", l_sys_lang_code.code[0], l_sys_lang_code.code[1], l_sys_lang_code.code[2]);
            l_status = PPSC_AppendURLString(l_str,req_url,p_url_len);
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendSysTimeToUrl
 *  Description   : This function will append system time to url
 *
 *  Parameters    : [in] time_val => system time to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendSysTimeToUrl(SYSTEMTIME_TIMEDATE time_val, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS                 l_status = PPSC_INT_STATUS_OK;
    PPSC_INT_STATUS                 systemtime_status = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_CLOCK_CALENDAR       clock_calendar ={0};
    char                         l_str[128] = "";

    PPSC_FN_ENTRY("PPSC_AppendSysTimeToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {

        systemtime_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(time_val, &clock_calendar);
        if (SYSTEMTIME_STATUS_OK == systemtime_status)
        {
            snprintf((char *)l_str, 128, "%d-%d-%dT%d:%d:%dZ", clock_calendar.year,
                                                                 clock_calendar.month,
                                                                 clock_calendar.day,
                                                                 clock_calendar.hour,
                                                                 clock_calendar.minute,
                                                                 clock_calendar.second);
            l_status = PPSC_AppendURLString(l_str,req_url,p_url_len);
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to convert system time to clock calendar"));
        }

    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendURIUrl
 *  Description   : This function will append URI url
 *
 *  Parameters    : [in] uri => uri to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendURIUrl(SYSTEMSTRING_Handle uri, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS                 l_status = PPSC_INT_STATUS_OK;
    char                            *server_addr_end = NULL;

    if (SYSTEMSTRING_NULL_HANDLE != uri)
    {
        l_status = PPSC_INT_STATUS_NOT_OK;

        server_addr_end = strstr(req_url, PPSC_PPS_ALIAS_STRING);

        if (NULL != server_addr_end)
        {
            *server_addr_end = '\0';
            l_status = PPSC_AppendSysStrToUrl(uri, pre_str, req_url, p_url_len);
        }
    }

    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendDependentFilterTourl
 *  Description   : This function will append dependent filter params to url
 *
 *  Parameters    : [in] filter_param_id => filter param ID.
 *                  [in] value => filter value
 *                  [in] pre_str => pre string to be appended before value
 *                  [in] p_param_groupArr => Param Group array reference
 *                  [in] l_index => if array of value index of the value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendDependentFilterTourl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,
                                                      PPSC_API_Filter_Value_t *value,
                                                      const char *pre_str,
                                                      const URLG_Param_Group_t *p_param_groupArr,
                                                      uint32_t l_index,
                                                      char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS                         l_status = PPSC_INT_STATUS_NOT_OK;
    PPSC_Param_Dependent_Filter_Mapping     *filter_mapping = NULL;
    char                                    *l_pre_str = NULL;

    PPSC_FN_ENTRY("PPSC_AppendDependentFilterTourl");

    filter_mapping = PPSC_GetDependentFilterMapping(filter_param_id);

    switch (filter_mapping->dependency_level)
    {
        case PPSC_FILTER_DEPENDENCY_LEVEL_SOFT:
            {
                if (PPSC_UrlgIsFilterSet(filter_mapping->dependent_req_param_id,p_param_groupArr))
                {
                    if (0U == l_index)
                    {
                        l_pre_str = (filter_mapping->pre_str+ 1);
                    }
                    else
                    {
                        l_pre_str = filter_mapping->pre_str;
                    }
                }
                else
                {
                    l_pre_str = (char *)pre_str;
                }
            }
            break;

        case PPSC_FILTER_DEPENDENCY_LEVEL_HARD:
            {
                if (PPSC_UrlgIsFilterSet(filter_mapping->dependent_req_param_id,p_param_groupArr))
                {
                    l_pre_str = filter_mapping->pre_str;
                }
            }
            break;

        default:
            break;
    }

    if (NULL != l_pre_str)
    {
        l_status = PPSC_UrlgAppend_BasicDataType(req_url, p_url_len,
                                         l_pre_str, filter_mapping->type,
                                         value,
                                         filter_param_id,
                                         0U,
                                         p_param_groupArr);
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgIsFilterSet
 *  Description   : This function will browse through the parm group to checkif filter is set
 *
 *  Parameters    : [in] filter_param_id => filter param ID.
 *                  [in] p_param_groupArr => param group
 *
 *  Changes       :
 *  Returns       : true => if filter param is present
 *                  false => if filter param is absent
 ******************************************************************************/
static bool PPSC_UrlgIsFilterSet(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,const URLG_Param_Group_t *p_param_groupArr)
{
    bool        l_ret_val = false;
    uint32_t    l_index = 0U;

    for (l_index = 0U; l_index < p_param_groupArr[PPSC_URLG_PARAM_GROUP_URI].num_params; l_index++)
    {
        if (filter_param_id == p_param_groupArr[PPSC_URLG_PARAM_GROUP_URI].filter_params[l_index].filter_param_id)
        {
            l_ret_val = true;
            break;
        }
    }

    for (l_index = 0U; l_index < p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].num_params; l_index++)
    {
        if (filter_param_id == p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_index].filter_param_id)
        {
            l_ret_val = true;
            break;
        }
    }

    return l_ret_val;
}

/*******************************************************************************
 *  Function Name : PPSC_GetDependentFilterMapping
 *  Description   : This function will get dependent filter mapping corresponding to filter paramID
 *
 *  Parameters    : [in] filter_param_id => filter param ID.
 *
 *  Changes       :
 *  Returns       : filter mapping if successful
 *                  NUll if mapping not found
 ******************************************************************************/
PPSC_Param_Dependent_Filter_Mapping *PPSC_GetDependentFilterMapping(PPSC_API_REQUEST_PARAM_TYPE filter_param_id)
{
    PPSC_Param_Dependent_Filter_Mapping *filter_mapping = NULL;
    uint32_t                            l_counter;
    PPSC_Param_Dependent_Filter_Mapping *filter_mapping_array = PPSC_Urlg_Get_DependentFilterMapping();

    for (l_counter = 0U; l_counter < PPSC_MAX_CONFIG_DEPENDENT_FILTERS; l_counter++)
    {
        if (filter_mapping_array[l_counter].req_param_id == filter_param_id)
        {
            filter_mapping = &filter_mapping_array[l_counter];
            break;
        }
    }

    return filter_mapping;
}

/*******************************************************************************
 *  Function Name : PPSC_EnumValMappingStr
 *  Description   : This function will return enum string based on enum val and filter param id
 *
 *  Parameters    : [in] filter_param_id => filter param id
 *                  [in] enum_val => enum value
 *
 *  Changes       :
 *  Returns       : enum string
 ******************************************************************************/
static char* PPSC_EnumValMappingStr(PPSC_API_REQUEST_PARAM_TYPE filter_param_id, uint32_t enum_val)
{
    uint32_t                        l_counter;
    char                         *enum_str = NULL;
    PPSC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    PPSC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping;

    PPSC_FN_ENTRY("PPSC_EnumValMappingStr");

    lFilterEnumValueMapping = PPSC_Urlg_Get_FilterEnumValueMapping();

    for (l_counter = 0U; l_counter < PPSC_MAX_ENUMS; l_counter++)
    {
        if (lFilterEnumValueMapping[l_counter].req_param_id == filter_param_id)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[l_counter];
            break;
        }
    }

    if (pstEnumValMapping != NULL)
    {
        for (l_counter = 0U; l_counter < pstEnumValMapping->num_props; l_counter++)
        {
            if (pstEnumValMapping->mapping[l_counter].enum_value == enum_val)
            {
                enum_str = pstEnumValMapping->mapping[l_counter].pre_str;
                break;
            }
        }
    }

    PPSC_FN_EXIT(0);
    return enum_str;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendEnumToUrl
 *  Description   : This function will append enum to url
 *
 *  Parameters    : [in] filter_param_id => filter param id
 *                  [in] time_val => system time to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendEnumToUrl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,uint32_t enum_val, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;
    char         *enum_str;

    PPSC_FN_ENTRY("PPSC_AppendEnumToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        enum_str = PPSC_EnumValMappingStr(filter_param_id, enum_val);

        if (enum_str != NULL)
        {
            l_status = PPSC_AppendURLString(enum_str,req_url,p_url_len);
        }
        else
        {
            l_status = PPSC_INT_STATUS_NOT_OK;
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_EnumValMappingStr
 *  Description   : This function will return enum string based on enum val and filter param id
 *
 *  Parameters    : [in] filter_param_id => filter param id
 *                  [in] enum_val => enum value
 *
 *  Changes       :
 *  Returns       : enum string
 ******************************************************************************/
static PPSC_Param_BitMap_Value_Mapping_t* PPSC_UrlgGetBitMapValueMapping(PPSC_API_REQUEST_PARAM_TYPE filter_param_id)
{
    uint32_t uiCounter;
    PPSC_Param_BitMap_Value_Mapping_t *bitMapValueMapping = NULL;
    PPSC_Param_BitMap_Value_Mapping_t *lFilterBitmapValueMapping = NULL;

    lFilterBitmapValueMapping = PPSC_Urlg_Get_FilterBitValueMapping();
    for (uiCounter = 0U; uiCounter < PPSC_URLG_MAX_BITFIELDS; uiCounter++)
    {
        if (lFilterBitmapValueMapping[uiCounter].req_param_id == filter_param_id)
        {
            bitMapValueMapping = &(lFilterBitmapValueMapping[uiCounter]);
            break;
        }
    }

    return bitMapValueMapping;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetBitMapValMappingVal
 *  Description   : This function will return bitmap value for particular index
 *
 *  Parameters    : [in] pstbitMapValMapping => bit map value mapping config 
 *                  [in] uiIndex => Index
 *
 *  Changes       :
 *  Returns       : bit map value
 ******************************************************************************/
static uint32_t PPSC_UrlgGetBitMapValMappingVal(const PPSC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                                uint32_t                          uiIndex)
{
    return pstbitMapValMapping->mapping[uiIndex].bit_map_value;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgGetBitMapValMappingStr
 *  Description   : This function will return string corresponding to bit map value
 *
 *  Parameters    : [in] pstbitMapValMapping => bit map value mapping config 
 *                  [in] bitMapVal => bit map value
 *
 *  Changes       :
 *  Returns       : bit map string
 ******************************************************************************/
static char* PPSC_UrlgGetBitMapValMappingStr(PPSC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                                uint32_t                          bitMapVal)
{
    return pstbitMapValMapping->mapping[bitMapVal].pre_str;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendBitFieldToUrl
 *  Description   : This function will append bitfield to url
 *
 *  Parameters    : [in] filter_param_id => filter param id
 *                  [in] int_val => bitfield to be appended to url
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendBitFieldToUrl(PPSC_API_REQUEST_PARAM_TYPE filter_param_id,uint32_t int_val, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS                     l_status = PPSC_INT_STATUS_OK;
    uint32_t                            l_counter2 = 0U, uiCount = 0U;
    PPSC_Param_BitMap_Value_Mapping_t   *pstbitMapValMapping = NULL;
    uint32_t                            l_int_val = int_val;
    uint32_t                            l_bit_val = 0U;

    PPSC_FN_ENTRY("PPSC_AppendBitFieldToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if (PPSC_INT_STATUS_OK == l_status)
    {
        pstbitMapValMapping = PPSC_UrlgGetBitMapValueMapping(filter_param_id);

        if (pstbitMapValMapping != NULL)
        {
            for (l_counter2 = 0U; (l_counter2 < PPSC_URLG_MAX_BITFIELD_VALS) && (l_int_val != 0); l_counter2++)
            {
                l_bit_val = PPSC_UrlgGetBitMapValMappingVal(pstbitMapValMapping, l_counter2);
                if (l_int_val & l_bit_val)
                {
                    if (uiCount > 0U)
                    {
                        l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);
                    }

                    if (PPSC_INT_STATUS_OK == l_status)
                    {
                        l_status = PPSC_AppendURLString(PPSC_UrlgGetBitMapValMappingStr(pstbitMapValMapping, l_counter2),req_url,p_url_len);
                        uiCount++;
                    }

                    l_int_val &= ~(l_bit_val);
                }
            }
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_AppendConfigInfoToUrl
 *  Description   : This function will append config info to url
 *
 *  Parameters    : [in] filter_param_id => filter param id
 *                  [in] pre_str => pre string to be appended before value
 *                  [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_AppendConfigInfoToUrl(uint32_t filter_param_id, const char *pre_str, char *req_url, uint32_t *p_url_len)
{
    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;
    PPSC_CONFIG_STORE_DATA  store_data;
 
    PPSC_FN_ENTRY("PPSC_AppendConfigInfoToUrl");

    l_status = PPSC_AppendURLString(pre_str,req_url,p_url_len);

    if(PPSC_INT_STATUS_OK == l_status)
    {
        switch(filter_param_id)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID:
                {
                    store_data.config_data_type = PPSC_PPS_HH_ID;
                    store_data.config_data.household_id = NULL;

                    PPSC_GetPPSStoreData(&store_data);

                    if (NULL != store_data.config_data.household_id)
                    {
                        l_status = PPSC_AppendURLString((const char *)(store_data.config_data.household_id), req_url, p_url_len);
                    }
                }
                break;

            default:
                break;
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;

}

/*******************************************************************************
 *  Function Name : PPSC_UrlgAppend_BasicDataType
 *  Description   : This function will append filter param to url based on data type
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in] type => filter param type
 *                  [in] pre_str => pre string to be appended before value
 *                  [in] value => filter value
 *                  [in] paramId => filter id
 *                  [in] l_index => if array of value index of the value

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgAppend_BasicDataType(char *req_url, uint32_t *p_url_len,
                                             char *pre_str,
                                             uint32_t type,
                                             PPSC_API_Filter_Value_t *value,
                                             PPSC_API_REQUEST_PARAM_TYPE paramId,
                                             uint32_t l_index,
                                             const URLG_Param_Group_t *p_param_groupArr)
{
    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_UrlgAppend_BasicDataType");

    switch (type)
    {
        case PPSC_FILTER_PARAM_TYPE_BOOL:
            if (value->bool_value != NULL)
            {
                l_status = PPSC_AppendBooleanToUrl(value->bool_value[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_ENUM:
            if (value->int_value != NULL)
            {
                PPSC_AppendEnumToUrl(paramId, value->int_value[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_BITFIELD:
            if (value->int_value != NULL)
            {
                PPSC_AppendBitFieldToUrl(paramId, value->int_value[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_INT:
            if (value->int_value != NULL)
            {
                l_status = PPSC_AppendINtToUrl(value->int_value[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_UINT:
            break;

        case PPSC_FILTER_PARAM_TYPE_INT64:
            break;

        case PPSC_FILTER_PARAM_TYPE_SYSLOC:
            if (value->sysloc_handle != NULL)
            {
                l_status = PPSC_AppendSyslocToUrl(value->sysloc_handle[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_SYSSTR:
            if (value->str_handle != NULL)
            {
                l_status = PPSC_AppendSysStrToUrl(value->str_handle[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_SYSLANG:
            if (value->syslang_handle != NULL)
            {
                l_status = PPSC_AppendSyslangToUrl(value->syslang_handle[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_SYSTIME:
            if (value->time_value != NULL)
            {
                l_status = PPSC_AppendSysTimeToUrl(value->time_value[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_NO_VALUE:
            break;

        case PPSC_FILTER_PARAM_TYPE_CONFIG_INFO:
            {
                l_status = PPSC_AppendConfigInfoToUrl(paramId, pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_URI:
            if (value->str_handle != NULL)
            {
                l_status = PPSC_AppendURIUrl(value->str_handle[l_index], pre_str, req_url, p_url_len);
            }
            break;

        case PPSC_FILTER_PARAM_TYPE_DEPENDENT:
                l_status = PPSC_AppendDependentFilterTourl(paramId, value, pre_str, p_param_groupArr, l_index, req_url, p_url_len);
            break;

        default:
            break;
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgFormOptParamStr
 *  Description   : This function will append optional params to URL
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in] p_param_groupArr => param group

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if optional param append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgFormOptParamStr(char *req_url, uint32_t *p_url_len, const URLG_Param_Group_t *p_param_groupArr)
{
    uint32_t                        l_index;
    PPSC_Request_Param_Config_t     *param_config;
    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;
    char         *l_pre_str = NULL;

    PPSC_FN_ENTRY("PPSC_UrlgFormOptParamStr");

    for (l_index = 0U; l_index < p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].num_params; l_index++)
    {
        param_config = PPSC_UrlgGetOptParameterConfig(p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_index].filter_param_id);

        if (0U == l_index)
        {
            l_pre_str = (param_config->pre_str+ 1);
        }
        else
        {
            l_pre_str = param_config->pre_str;
        }

        l_status = PPSC_UrlgAppend_BasicDataType(req_url, p_url_len,
                                         l_pre_str, param_config->type,
                                         &(p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_index].value),
                                         (uint32_t)(p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params[l_index].filter_param_id),
                                         0U,
                                         p_param_groupArr);
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgFormOptParamStr
 *  Description   : This function will append optional params to URL
 *
 *  Parameters    : [in/out] p_param_groupArr => param group
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if optional param append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgFreeParamGroup(URLG_Param_Group_t *p_param_groupArr)
{

    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_UrlgFreeParamGroup");

    if (NULL != p_param_groupArr[PPSC_URLG_PARAM_GROUP_URI].filter_params)
    {
        PPSC_FREE(p_param_groupArr[PPSC_URLG_PARAM_GROUP_URI].filter_params);
        p_param_groupArr[PPSC_URLG_PARAM_GROUP_URI].filter_params = NULL;
    }

    if (NULL != p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params)
    {
        PPSC_FREE(p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params);
        p_param_groupArr[PPSC_URLG_PARAM_GROUP_OPT].filter_params = NULL;
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgSortURIParamsArray
 *  Description   : This function will Sort uri params based on sort order specified in request config
 *
 *  Parameters    : [in] p_request_config => request config
 *                  [in/out] filter_params => uri params
 *                  [in]num_params => number of params
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void PPSC_UrlgSortURIParamsArray(PPSC_Urlg_Request_Config_t *p_request_config, PPSC_API_Filter_Info_t *filter_params, uint32_t num_params)
{
    uint32_t uiIndex1 = 0U,uiIndex2 = 0U;
    PPSC_API_Filter_Info_t  temp_var = {0};

    PPSC_FN_ENTRY("PPSC_UrlgSortURIParamsArray");

    /*Simple Bubble sort */
    for (uiIndex1 = 0U; uiIndex1 < (num_params - 1U); uiIndex1++)
    {
        for (uiIndex2 = 0U; uiIndex2 < (num_params - uiIndex1 - 1U); uiIndex2++)
        {
            if (PPSC_UrlgCompareOrder(p_request_config,
                                     (uint32_t)filter_params[uiIndex2].filter_param_id,
                                     (uint32_t)filter_params[uiIndex2 + 1].filter_param_id) == 1)
            {
                memcpy(&temp_var, &(filter_params[uiIndex2]), sizeof(PPSC_API_Filter_Info_t));
                memcpy(&(filter_params[uiIndex2]), &(filter_params[uiIndex2+1]), sizeof(PPSC_API_Filter_Info_t));
                memcpy(&(filter_params[uiIndex2+1]), &temp_var, sizeof(PPSC_API_Filter_Info_t));
            }
        }
    }
    PPSC_FN_EXIT(0U);
    return;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgCompareOrder
 *  Description   : This function will compare the order of filterparamIds based on request config
 *
 *  Parameters    : [in] p_request_config => request config
 *                  [in] filter_param_id_1 => filter param ID
 *                  [in]filter_param_id_2 => filter param ID
 *  Changes       :
 *  Returns       : 1 => if filter_param_id_1 > filter_param_id_2
 *                  -1 => filter_param_id_2 > filter_param_id_1
 ******************************************************************************/
static int PPSC_UrlgCompareOrder(PPSC_Urlg_Request_Config_t *p_request_config,
                                  uint32_t                   filter_param_id_1,
                                  uint32_t                   filter_param_id_2)
{
    uint32_t  l_index;
    int       result = 0;
    uint32_t  order1 = 0U;
    uint32_t  order2 = 0U;

    PPSC_FN_ENTRY("PPSC_UrlgCompareOrder");

    p_request_config = p_request_config; /* MISRA */
    for(l_index = 0U; l_index < p_request_config->number_of_uri_params; l_index++)
    {
        if(filter_param_id_1 == p_request_config->uri_params[l_index].req_param_id)
        {
            order1 = p_request_config->uri_params[l_index].order;
        }
        else if(filter_param_id_2 == p_request_config->uri_params[l_index].req_param_id)
        {
            order2 = p_request_config->uri_params[l_index].order;
        }
        else
        {
            /* MISRA */
        }
        if((order1 > 0U) && (order2 > 0U))
        {
            break;
        }
    }

    if((order1 > 0U) && (order2 > 0U))
    {
        if(order1 > order2)
        {
            result = 1;
        }
        else if(order1 < order2)
        {
            result = -1;
        }
        else
        {
            /* MISRA */
        }
    }

    PPSC_FN_EXIT(result);
    return result;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgFormURIParamStr
 *  Description   : This function will append URI params to URL
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in]req_type => request type
 *                  [in] p_param_groupArr => param group

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if URI param append is successful
 *                  PPSC_INT_STATUS_NOT_OK => if append failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgFormURIParamStr(char *req_url, uint32_t *p_url_len,PPSC_API_REQUEST_TYPE  request_type,const URLG_Param_Group_t *p_param_groupArr)
{

    PPSC_INT_STATUS l_status = PPSC_INT_STATUS_OK;
    uint32_t        l_index = 0U;
    PPSC_Request_Param_Config_t     *param_config = NULL;
    PPSC_Urlg_Request_Config_t      *p_request_config = PPSC_UrlgGetRequestConfig(request_type);

    PPSC_FN_ENTRY("PPSC_UrlgFormURIParamStr");

    if (p_param_groupArr->num_params > 1U)
    {
        PPSC_UrlgSortURIParamsArray(p_request_config, p_param_groupArr->filter_params, p_param_groupArr->num_params);
    }

    l_status = PPSC_AppendURLString((char *)p_request_config->pre_param_string,req_url,p_url_len);

    for (l_index = 0U; l_index < p_param_groupArr->num_params; l_index++)
    {

        param_config = PPSC_UrlgGetUriParameterConfig(request_type, p_param_groupArr->filter_params[l_index].filter_param_id);
        
        if (NULL != param_config)
        {
            l_status = PPSC_UrlgAppend_BasicDataType(req_url, p_url_len,
                                                     param_config->pre_str, param_config->type,
                                                     &(p_param_groupArr->filter_params[l_index].value),
                                                     (uint32_t)(p_param_groupArr->filter_params[l_index].filter_param_id),
                                                     0U,
                                                     p_param_groupArr);
        }
    }

    l_status = PPSC_AppendURLString((char *)p_request_config->post_param_string,req_url,p_url_len);

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgAppendSortStr
 *  Description   : This function will append sort params to URL based on request type.
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in] req_params => request param

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if URL generation is successful
 *                  PPSC_INT_STATUS_NOT_OK => if URL generation failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgAppendSortStr(char *req_url,uint32_t *p_url_len,PPSC_INT_REQUEST_PARAMETERS req_params)
{
    PPSC_INT_STATUS             l_status = PPSC_INT_STATUS_OK;
    bool                        is_param_set = false;
    uint32_t                    l_num_of_params = 0U;
    PPSC_API_REQUEST_PARAM      *listing_params = NULL;
    uint32_t                    param_indx = PPSC_INVALID_REQUEST_PARAM_INDEX;

    PPSC_FN_ENTRY("PPSC_UrlgAppendSortStr");

    switch (req_params.request_type)
    {
        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            l_num_of_params = req_params.request.query_planner_request->num_query_params;
            listing_params = req_params.request.query_planner_request->query_params;
            is_param_set = PPSCUrlgParamSet(listing_params,
                                          l_num_of_params,
                                          (PPSC_API_REQUEST_PARAM_TYPE)PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL,
                                          &param_indx);
            if ((!is_param_set) ||
                (SYSTEMSTRING_NULL_HANDLE == listing_params[param_indx].param.query_item_page_url))
            {
                l_status = PPSC_UrlgAppendSortStrPerReq(req_url,p_url_len,req_params.request.query_planner_request->sort_param);
            }
            break;
        default:
            break;
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSCUrlgParamSet
 *  Description   : This function will check if specific req param is set
 *
 *  Parameters    : [in] req_param => request params
 *                  [in] param_type => param type to be checked
 *                  [in] num_query_params => num of req param set
 *                  [out] param_indx => Reference to set param index
 *
 *  Changes       :
 *  Returns       : true => if param is set
                    false => if param is not set
 ******************************************************************************/
static bool PPSCUrlgParamSet(PPSC_API_REQUEST_PARAM          *req_param,
                            uint32_t                        num_query_params,
                            PPSC_API_REQUEST_PARAM_TYPE     param_type,
                            uint32_t                        *p_param_indx)
{
    bool ret_val = false;
    int l_index = 0U;

    *p_param_indx = PPSC_INVALID_REQUEST_PARAM_INDEX;

    for (l_index = 0U;l_index < num_query_params;l_index++)
    {
        if ((PPSC_API_REQUEST_PARAM_TYPE)(req_param[l_index].param_type) == (PPSC_API_REQUEST_PARAM_TYPE)param_type)
        {
            ret_val = true;
            *p_param_indx = l_index;
            break;
        }
    }

    return ret_val;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlGetSortParamPreStr
 *  Description   : This function will get prefix string for sort param.
 *
 *  Parameters    : [in] req_param_id => request param

 *  Changes       :
 *  Returns       : Valid Address => if sort type is valid.
 *                  NULL => if invalid sort type.
 ******************************************************************************/
static char* PPSC_UrlGetSortParamPreStr(PPSC_API_LIST_SORT_TYPE req_param_id)
{
    char                     *prestr = NULL;
    PPSC_Request_Param_Config_t *sort_info;

    PPSC_FN_ENTRY("PPSC_UrlGetSortParamPreStr");

    sort_info = PPSC_Urlg_Get_SortParamInfo();

    if (req_param_id < (uint32_t)PPSC_API_LIST_SORT_TYPE_END)
    {
        prestr = sort_info[req_param_id].pre_str;
    }

    PPSC_FN_EXIT(0U);
    return prestr;
}

/*******************************************************************************
 *  Function Name : PPSC_UrlgAppendSortStrPerReq
 *  Description   : This function will append sort params to URL based on sort values set
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in] sort_param => sort params

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if URL generation is successful
 *                  PPSC_INT_STATUS_NOT_OK => if URL generation failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_UrlgAppendSortStrPerReq(char *req_url,uint32_t *p_url_len,PPSC_API_LIST_SORT_PARAM sort_param)
{
    PPSC_INT_STATUS         l_status = PPSC_INT_STATUS_OK;
    uint32_t                uiIndex = 0U;
    char                 *sort_str = NULL;

    PPSC_FN_ENTRY("PPSC_UrlgAppendSortStrPerReq");

    for (uiIndex = 0U;uiIndex < sort_param.num_sort_criterias; uiIndex++)
    {
        sort_str = PPSC_UrlGetSortParamPreStr(sort_param.sort_criterias[uiIndex].sort_type);
        if (sort_str != NULL)
        {
            if (0U == uiIndex)
            {
                l_status = PPSC_AppendURLString((char *)"&sort=",req_url,p_url_len);
            }
            else
            {
                l_status = PPSC_AppendURLString((char *)",",req_url,p_url_len);
            }

            if (sort_param.sort_criterias[uiIndex].sort_order == PPSC_API_LIST_SORT_ORDER_DESCENDING)
            {
               l_status = PPSC_AppendURLString((char *)"-",req_url,p_url_len);
            }

            l_status = PPSC_AppendURLString(sort_str,req_url,p_url_len);
        }
    }

    PPSC_FN_EXIT(l_status);
    return l_status;
}

/*******************************************************************************
 *  Function Name : PPSC_GenerateRequestURL
 *  Description   : This function will generate URL based on request type , filter values set
 *
 *  Parameters    : [in/out] req_url => URL
 *                  [in/out] p_url_len => url length
 *                  [in] req_params => request param

 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => if URL generation is successful
 *                  PPSC_INT_STATUS_NOT_OK => if URL generation failed
 ******************************************************************************/
PPSC_INT_STATUS PPSC_GenerateRequestURL(char *req_url,uint32_t *p_url_len,PPSC_INT_REQUEST_PARAMETERS req_params)
{

    PPSC_INT_STATUS         l_status = PPSC_INT_STATUS_OK;
    PPSC_CONFIG_STORE_DATA  store_data;
    URLG_Param_Group_t      paramGroup[2] = {{0U}, {0U}};

    PPSC_FN_ENTRY("PPSC_GenerateRequestURL");

/*Append Server */
    store_data.config_data_type = PPSC_PPS_SERVER_URI;
    store_data.config_data.pps_server_uri = NULL;

    PPSC_GetPPSStoreData(&store_data);

    if (NULL != store_data.config_data.pps_server_uri)
    {
        l_status = PPSC_AppendURLString((const char *)(store_data.config_data.pps_server_uri),req_url,p_url_len);
    }

    /*Group Data*/
    if (PPSC_INT_STATUS_OK != (l_status = PPSC_UrlgGroupReqParams(req_params, paramGroup)))
    {
        PPSC_DBG_ERROR(("Failed to group filter params into URI and optional part"));
    }
    /*Form URI part*/
    else if (PPSC_INT_STATUS_OK != (l_status = PPSC_UrlgFormURIParamStr(req_url, p_url_len, req_params.request_type, &(paramGroup[PPSC_URLG_PARAM_GROUP_URI]))))
    {
        PPSC_DBG_ERROR(("Failed to form URI part"));
    }
    /*Form Opt url part*/
    else if (PPSC_INT_STATUS_OK != (l_status = PPSC_UrlgFormOptParamStr(req_url, p_url_len, paramGroup)))
    {
        PPSC_DBG_ERROR(("Failed to form optional part"));
    }
    /*Append sort params*/
    else if (PPSC_INT_STATUS_OK != (l_status = PPSC_UrlgAppendSortStr(req_url, p_url_len, req_params)))
    {
        PPSC_DBG_ERROR(("Failed to form optional part"));
    }
    else
    {
        l_status = PPSC_INT_STATUS_OK;
    }

    /*Free param group*/
    PPSC_UrlgFreeParamGroup(paramGroup);

    PPSC_FN_EXIT(l_status);
    return l_status;
}

