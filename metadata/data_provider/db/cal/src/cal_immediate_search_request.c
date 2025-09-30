/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 17/10/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdint.h>
/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
/*Intermodule Includes*/
#include "crcommon.h"
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */

#define IMMEDIATE_SEARCH_PROPERTY_COLLECTION    {CMDC_API_PROPERTY_CONTENT_OBJECT,\
                                                    CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,\
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                                    CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                                    CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,\
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,\
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,\
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,\
                                                    CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,\
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,\
                                                    }

static STATUS Immediate_Search_Request_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_Requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_SetConfigParameters(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_Perform_Request(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS Immediate_Search_Filter_SeriesID(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_Filter_Count (CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_Filter_Language (CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Immediate_Search_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);

static CMDC_REQUESTOR_CHAIN f_Immediate_Search_Filter[] = {Immediate_Search_Filter_SeriesID,
                                                Immediate_Search_Filter_RegionId,
                                                Immediate_Search_Filter_Count,
                                                Immediate_Search_Filter_Language,
                                                NULL};

static CMDC_REQUESTOR_CHAIN f_cmdc_immediate_search[] = {Immediate_Search_Request_Constructor,
                                                         Immediate_Search_Requestor,
                                                         Immediate_Search_SetRequestParams,
                                                         Immediate_Search_SetFilterParams,
                                                         Immediate_Search_SetSortParams,
                                                         Immediate_Search_SetConfigParameters,
                                                         Immediate_Search_Perform_Request,
                                                         NULL};

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Request_Constructor   
*  Description      :   Initialse handles
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/			
static STATUS Immediate_Search_Request_Constructor(CAL_CMDC_REQUEST_CLASS *this_request) 
{
    STATUS status = OK;
    
    this_request->request_handle = CMDC_API_INVALID_HANDLE;
    this_request->prop_coll_req_handle = 0;     

    return status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Requestor   
*  Description      :   Gets Request Handle
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle, 
                                    &this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_SetRequestParams   
*  Description      :   Sets the Property Collection 
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    uint32_t property_collection[] = IMMEDIATE_SEARCH_PROPERTY_COLLECTION;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK; 

    cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle, 
                                        sizeof(property_collection)/sizeof(uint32_t), 
                                        property_collection, 
                                        &this_request->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_SetSortParams   
*  Description      :   Sets the sort Params
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Sort_Info_t sortParams = {0};
    
    memset(&sortParams, 0, sizeof(CMDC_API_Sort_Info_t));
    
    sortParams.sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
    sortParams.sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortParams.num_of_values = 0U;

    cmdc_api_status = CMDC_API_Set_SortParams(this_request->request_handle,
                                              1,
                                              &sortParams);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_SetFilterParams   
*  Description      :   Visitor chain for filetr params
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_REQUESTOR_CHAIN *filter_chain = f_Immediate_Search_Filter;
    STATUS ret_status = NOT_OK;
    
    while (NULL != *filter_chain)
    {
        ret_status = (*filter_chain++)(this_request);
    }   
    
    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Filter_SeriesID   
*  Description      :   Sets Series ID as filetr
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Filter_SeriesID(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CAL_SESSION *cal_session = NULL;
    uint32_t num_filters = 1 ;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    
    ret_status = GetCalSessionObjByReqId(this_request->user_tag, &cal_session);

    if (OK == ret_status)
    {
        filter_info.filter_param_id = CMDC_API_FILTER_I_SERIES_ID;
        filter_info.num_of_values = 1;
        filter_info.value.int_value = (uint32_t*)&(cal_session->cal_info_request.info_req.cmdc_req.get_immd_search_info.series_id);
        
        cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 
                                    num_filters, 
                                    &filter_info);
        
        GetStatusFromCMDCStatus(cmdc_api_status,&ret_status, INS_FILE_LINE);
    }
    
    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Filter_RegionId   
*  Description      :   Sets Region ID as filetr
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request)
{
    uint32_t num_filters = 1;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS status = NOT_OK;
    SYSTEMSTRING_Handle sys_string_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Sort_Value_t filter_value = {0};
    
    filter_info.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filter_info.num_of_values = 1;

    GetBouquetIDAsSystemStringHandle(&sys_string_handle);   

    filter_value = (CMDC_API_Filter_Sort_Value_t)&sys_string_handle;
    filter_info.value = filter_value;
    
    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 
                                    num_filters, 
                                    &filter_info);
    
    Cal_SystemStringDestroy(sys_string_handle);
    /*ULive01505070*/

    GetStatusFromCMDCStatus(cmdc_api_status, &status, INS_FILE_LINE);

    return status;  
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Filter_Count   
*  Description      :   Sets Count as the filter
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Filter_Count (CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    CMDC_API_Filter_Sort_Value_t filter_sort_value = {0};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t count = CMDC_MAX_NUM_GROUP_EVENTS;
    uint32_t num_filters = 1;
    
    filter_info.filter_param_id = CMDC_API_FILTER_I_COUNT;
    filter_info.num_of_values = 1;

    filter_sort_value = (CMDC_API_Filter_Sort_Value_t)&count;
    filter_info.value = filter_sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                num_filters,
                                                &filter_info);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Filter_Language   
*  Description      :   Sets LAnguage as the filter
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Filter_Language (CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Sort_Value_t sort_value = {0};
    SYSTEMLANG_ISO639 syslang_pref_lang = {0};
    ISO639 pref_lang;
    uint32_t  num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    memset(&pref_lang,0,sizeof(ISO639));
    filterParam.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterParam.num_of_values = 1;

    GetPreferredLanguage(&pref_lang);

    syslang_pref_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(pref_lang.lang[0],
                                                                pref_lang.lang[1],
                                                                pref_lang.lang[2]);
    sort_value.syslang_handle = &syslang_pref_lang;

    filterParam.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

     GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

     return ret_status;
 }

/****************************************************************************
*
*  Function Name    :   Immediate_Search_SetConfigParameters   
*  Description      :   Configures the Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_SetConfigParameters(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Request_Config_Params_t config_params = {0};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint8_t pset_group[] = CAL_PSET_GROUP_4;
    /*Ulive1745121*/
    
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    config_params.prop_collection_handle = this_request->prop_coll_req_handle;
    config_params.prop_set_id = pset_group;
    config_params.user_tag = this_request->user_tag;
    config_params.callback = this_request->callback;
    
    
    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle, 
                                CMDC_API_REQUEST_CONFIG_PARAMS, 
                                (void *) &config_params);
    
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Perform_Request   
*  Description      :   Performs the Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Immediate_Search_Perform_Request(CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdc_api_status =  CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    
    cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   PerformImmediateSearchRequest   
*  Description      :   Performs Immediate Search Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
STATUS PerformImmediateSearchRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_REQUESTOR_CHAIN *visitor_chain = f_cmdc_immediate_search;
    STATUS status = OK;
    BYTE indx = -1;
    
    while ((NULL != *visitor_chain) && (OK == status))
    {
        status = (*visitor_chain++)(this_request);
        indx++;
    }

    if (NOT_OK == status)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }   
    return status;
}
