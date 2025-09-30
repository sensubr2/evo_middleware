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
*  Author           : Rohit Ballurgi
*  Originated       : 18/9/2012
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


#ifdef IP_CMDC_SI_CLIENT


#define CMDC_CONTENT_LIST_PROPERTY_REQUEST {CMDC_API_PROPERTY_CONTENT_OBJECT, \
                                              CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL, \
                                              CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID, \
                                              CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER, \
                                              CMDC_API_PROPERTY_CONTENT_I_DURATION, \
                                              CMDC_API_PROPERTY_CONTENT_S_GENRE, \
                                              CMDC_API_PROPERTY_CONTENT_S_TITLE, \
                                              CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING, \
                                              CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME}


static STATUS CAL_CONTENT_LIST_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request,
                                                   const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request,
                                                 const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                       const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                     const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                        const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                       const CONTENT_LIST_REQUEST *cl_req_params);
static STATUS CAL_CONTENT_LIST_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request,
                                                      const CONTENT_LIST_REQUEST *cl_req_params);

static void CmdcContentListRequest(const CAL_INFO_REQ *cal_info_req);

static STATUS SetFilterParam_RegionId(CAL_CMDC_REQUEST_CLASS *this_request,
                                      const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_CatalogueId(CAL_CMDC_REQUEST_CLASS *this_request,
                                         const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_Genre(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_BroadCastDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                               const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_Count(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_Language(CAL_CMDC_REQUEST_CLASS *this_request,
                                      const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterParam_Source(CAL_CMDC_REQUEST_CLASS *this_request,
                                    const CONTENT_LIST_REQUEST *cl_req_params);

static void FormCalContentListRequest(CAL_INFO_REQ *cal_info_req,
                                      USHORT cl_session_id,
                                      ContentListHandleCb callback,
                                      UBYTE next_handle_indx);

static void GetGenreHandle(SYSTEMSTRING_Handle *genre_handle,
                           const CONTENT_LIST_REQUEST *cl_req_params);

static void ExtractGenreSubGenre(UBYTE *buffer,
                                 const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterStartDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                     const CONTENT_LIST_REQUEST *cl_req_params);

static TIME_STAMP GetStartDateTime(const CONTENT_LIST_REQUEST *cl_req_params);

static STATUS SetFilterEndDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params);

static CMDC_API_PB_Sort_Type_t GetSortCriteria(const CONTENT_LIST_REQUEST *cl_req_params);

static ULONG GetSortDirection(const CONTENT_LIST_REQUEST *cl_req_params);

static ULONG SetCListTimeoutValue(STATUS status);

static TIME_STAMP GetEndDateTime(const CONTENT_LIST_REQUEST *cl_req_params);

static void ContentList_SetTimer(ULONG delay, ULONG msg_ev, CAL_SESSION *cal_session);

static STATUS PostContentListReqToCalTask(USHORT req_id);

static STATUS RequestContentList(CAL_SESSION * cal_session);

static void UpdateCmdcReqClassForContentList(CAL_CMDC_REQUEST_CLASS *req_class,
                                             USHORT req_id);

static STATUS CAL_REQUEST_ContentList(CAL_CMDC_REQUEST_CLASS *this_request,
                                      CONTENT_LIST_REQUEST *cl_req_params);

static STATUS GetContentListReqParams(CONTENT_LIST_REQUEST *cl_req,
                                      CAL_SESSION *cal_session);

typedef STATUS (*CMDC_CONTENT_LIST_REQUESTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *this_request,
                                                    const CONTENT_LIST_REQUEST *cl_req_params);



static CMDC_CONTENT_LIST_REQUESTOR_CHAIN f_cmdc_content_list_request[] = {
                                                             CAL_CONTENT_LIST_REQUEST_Constructor,
                                                             CAL_CONTENT_LIST_REQUEST_Requestor,
                                                             CAL_CONTENT_LIST_REQUEST_SetFilterParams,
                                                             CAL_CONTENT_LIST_REQUEST_SetSortParams,
                                                             CAL_CONTENT_LIST_REQUEST_SetRequestParams,
                                                             CAL_CONTENT_LIST_REQUEST_SetConfigParams,
                                                             CAL_CONTENT_LIST_REQUEST_PerformRequest,
                                                             NULL
                                                            };

static CMDC_CONTENT_LIST_REQUESTOR_CHAIN f_cmdc_set_filter_param[] = {
                                                         SetFilterParam_RegionId,
                                                         SetFilterParam_CatalogueId,
                                                         SetFilterParam_Genre,
                                                         SetFilterParam_BroadCastDateTime,
                                                         SetFilterParam_Count,
                                                         SetFilterParam_Language,
                                                         SetFilterParam_Source,
                                                         NULL
                                                        };


/****************************************************************************
*
*  Function Name    :  CAL_CONTENT_LIST_REQUEST_Constructor
*  Description      :  Initialse handles
*  Parameters       :
*  Returns          :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request,
                                                   const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = OK;

    cl_req_params = cl_req_params;

    this_request->prop_coll_req_handle = 0;
    this_request->request_handle = CMDC_API_INVALID_HANDLE;

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_Requestor
*  Description   :  Get CMDC request handle
*  Parameters    :
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request,
                                                 const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cl_req_params = cl_req_params;

    cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_SetFilterParams
*  Description   :  Call visitor chain for setting filter params for content
*                   list request
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                       const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_CONTENT_LIST_REQUESTOR_CHAIN *filter_requestor = f_cmdc_set_filter_param;
    STATUS ret_status = OK;
    ULONG indx = 0;

    /* Using the visitor pattern to set all the filters */
    while((NULL != filter_requestor[indx]) && (OK == ret_status))
    {
        ret_status |= filter_requestor[indx](this_request, cl_req_params);
        indx++;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_SetSortParams
*  Description   :  Set sort paarameters
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                     const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Sort_Info_t sort_param = {0};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    sort_param.sort_criteria = GetSortCriteria(cl_req_params);
    sort_param.sort_direction = GetSortDirection(cl_req_params);

    sort_param.num_of_values = 0;

    cmdc_api_status = CMDC_API_Set_SortParams(this_request->request_handle, 1, &sort_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);


    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_SetRequestParams
*  Description   :  Set property collection handle for content list request
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                        const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_CONTENT_LIST_PROPERTY_REQUEST;

    cl_req_params = cl_req_params;

    cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                                                          (sizeof(property_collection)/sizeof(uint32_t)),
                                                          property_collection,
                                                          &this_request->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_SetConfigParams
*  Description   :  Configure CMDC reuest for content list request
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request,
                                                       const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t  config_params;

    cl_req_params = cl_req_params;

    memset((void *)&config_params, 0, sizeof(CMDC_API_Request_Config_Params_t)) ;

    config_params.callback = this_request->callback;
    config_params.prop_collection_handle = this_request->prop_coll_req_handle;
    config_params.prop_set_id = NULL;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    config_params.user_tag = this_request->user_tag;

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 &config_params);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CONTENT_LIST_REQUEST_PerformRequest
*  Description   :  Perform content list request
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_CONTENT_LIST_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request,
                                                      const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cl_req_params = cl_req_params;

    cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_RegionId
*  Description   :  Set region id
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_RegionId(CAL_CMDC_REQUEST_CLASS *this_request,
                                      const CONTENT_LIST_REQUEST *cl_req_params)
{
    SYSTEMSTRING_Handle bouquet_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cl_req_params = cl_req_params;

    filter_param.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filter_param.num_of_values = 1;

    GetBouquetIDAsSystemStringHandle(&bouquet_handle);

    filter_param.value.str_handle = &bouquet_handle;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    Cal_SystemStringDestroy(bouquet_handle);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_CatalogueId
*  Description   :  Set catalogue id
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_CatalogueId(CAL_CMDC_REQUEST_CLASS *this_request,
                                         const CONTENT_LIST_REQUEST *cl_req_params)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    CMDC_API_Filter_Sort_Value_t sort_value = {0};
    SYSTEMSTRING_Handle bouquet_handle = SYSTEMSTRING_NULL_HANDLE;
    STATUS ret_status = NOT_OK;

    cl_req_params = cl_req_params;

    filter_param.filter_param_id = CMDC_API_FILTER_S_CATALOGUE_ID;
    filter_param.num_of_values = 1;

    GetBouquetIDAsSystemStringHandle(&bouquet_handle);
    sort_value.str_handle = &bouquet_handle;

    filter_param.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    Cal_SystemStringDestroy(bouquet_handle);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_Genre
*  Description   :  Set filter content
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_Genre(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    SYSTEMSTRING_Handle genre_handle = SYSTEMSTRING_NULL_HANDLE;


    /* ULive01742569 */
    if(0x00 != cl_req_params->filter_content)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_GENRE;
        filter_param.num_of_values = 1;

        GetGenreHandle(&genre_handle,cl_req_params);

        filter_param.value.str_handle = &genre_handle;

        cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

        GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

        Cal_SystemStringDestroy(genre_handle);
    }
    else
    {
        ret_status = OK;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetGenreHandle
*  Description   :  Get system string handle for filter content
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static void GetGenreHandle(SYSTEMSTRING_Handle *genre_handle,
                           const CONTENT_LIST_REQUEST *cl_req_params)
{
    ISO639 language;
    UBYTE buffer[10] = {0};     /*ULive01920012*/

    /* extract genre and sub-genre */
    ExtractGenreSubGenre(buffer, cl_req_params);

    GetPreferredLanguage(&language);

    /* create system-sting for genre */
    Cal_CreateSystemString(buffer, strlen((char *)buffer), &language, genre_handle);

    /* Else: it is expected never to fail */
}


/****************************************************************************
*
*  Function Name :  ExtractGenreSubGenre
*  Description   :  Extract genre and sub genre
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static void ExtractGenreSubGenre(UBYTE *buffer,
                                 const CONTENT_LIST_REQUEST *cl_req_params)
{
    sprintf((char*)buffer, "%02X", cl_req_params->filter_content);

    if(!(OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2 & cl_req_params->flags))
    {
        /* filter based on only genre, not sub-genre */
        buffer[1] = '\0';
    }
    else
    {
        buffer[2] = buffer[1];
        buffer[1] = '~';
        buffer[3] = '\0';
    }
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_BroadCastDateTime
*  Description   :  Set request start and end date time
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_BroadCastDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                               const CONTENT_LIST_REQUEST *cl_req_params)
{
    STATUS ret_status = NOT_OK;

    ret_status = SetFilterStartDateTime(this_request, cl_req_params);

    ret_status |= SetFilterEndDateTime(this_request, cl_req_params);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  SetFilterStartDateTime
*  Description   :  Set filter start date time
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterStartDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                     const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    TIME_STAMP start_time = 0;

    memset((void*)&filter_param, 0, sizeof(CMDC_API_Filter_Info_t));

    filter_param.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filter_param.num_of_values = 1;

    start_time = GetStartDateTime(cl_req_params);
    filter_param.value.time_value = (SYSTEMTIME_TIMEDATE*)&start_time;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetStartDateTime
*  Description   :  Get start date time
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static TIME_STAMP GetStartDateTime(const CONTENT_LIST_REQUEST *cl_req_params)
{
    TIME_STAMP start_time = 0;
    NDS_TIME content_time = {0, 0};

    if(0 != cl_req_params->start_date_time.mjd)
    {
        start_time = ConvertNdsTimeToTimeStamp(&cl_req_params->start_date_time);
    }
    else
    {
        GetUtcNdsCurrentTime(&content_time);
        start_time = ConvertNdsTimeToTimeStamp(&content_time);
    }

    return start_time;
}


/****************************************************************************
*
*  Function Name :  SetFilterEndDateTime
*  Description   :  Set filter end date time
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterEndDateTime(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    TIME_STAMP end_time = 0;

    memset((void*)&filter_param, 0, sizeof(filter_param));

    filter_param.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filter_param.num_of_values = 1;

    end_time = GetEndDateTime(cl_req_params);
    filter_param.value.time_value = (SYSTEMTIME_TIMEDATE*)&end_time;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetEndDateTime
*  Description   :  Get end date time
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static TIME_STAMP GetEndDateTime(const CONTENT_LIST_REQUEST *cl_req_params)
{
    TIME_STAMP end_time = 0;
    TIME_STAMP start_time = 0;

    if(0 != cl_req_params->end_date_time.mjd)
    {
        end_time = ConvertNdsTimeToTimeStamp(&cl_req_params->end_date_time);
    }
    else
    {
        start_time = GetStartDateTime(cl_req_params);
        end_time = start_time + (24*60*60); /* 24hrs */
    }

    return end_time;
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_Count
*  Description   :  Set filter count
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_Count(CAL_CMDC_REQUEST_CLASS *this_request,
                                   const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Filter_Sort_Value_t filter_value = {0};
    uint32_t count = MAX_CONTENTS_CMDC_SERVER_CAN_RETURN;
    uint32_t num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cl_req_params = cl_req_params;

    filterParam.filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterParam.num_of_values = 1;

    filter_value.int_value = &count;

    filterParam.value = filter_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;

}


/****************************************************************************
*
*  Function Name :  SetFilterParam_Language
*  Description   :  Set language
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_Language(CAL_CMDC_REQUEST_CLASS *this_request,
                                      const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    SYSTEMLANG_ISO639 system_lang = 0;
    STATUS ret_status = NOT_OK;
    CMDC_API_Filter_Sort_Value_t sort_value = {0};

    cl_req_params = cl_req_params;

    filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filter_param.num_of_values = 1;

    Cal_GetSystemLangISO639(&system_lang);

    sort_value.syslang_handle = &system_lang;
    filter_param.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  SetFilterParam_Source
*  Description   :  Set filter source
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS SetFilterParam_Source(CAL_CMDC_REQUEST_CLASS *this_request,
                                    const CONTENT_LIST_REQUEST *cl_req_params)
{
#if 0
    CMDC_API_Filter_Info_t filter_param;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CMDC_API_Filter_Sort_Value_t sort_value;
    uint32_t int_value = CMDC_API_PB_CONTENT_SOURCE_LTV;

    cl_req_params = cl_req_params;

    filter_param.filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filter_param.num_of_values = 0;

    sort_value.int_value = &int_value;
    filter_param.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
#else
    return OK;
#endif
}


/****************************************************************************
*
*  Function Name :  GetSortCriteria
*  Description   :  Get sort criteria
*  Returns       :  CMDC_API_PB_Sort_Type_t
*
*****************************************************************************/
static CMDC_API_PB_Sort_Type_t GetSortCriteria(const CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_API_PB_Sort_Type_t sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;

    if(OOB_EI_GL_SORT_BY_AZ & cl_req_params->flags)
    {
        sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    }

    return sort_criteria;
}


/****************************************************************************
*
*  Function Name :  GetSortDirection
*  Description   :  Get sort direction
*  Returns       :  ULONG sort_direction
*
*****************************************************************************/
static ULONG GetSortDirection(const CONTENT_LIST_REQUEST *cl_req_params)
{
    ULONG sort_direction = CMDC_API_PB_DIRECTION_FORWARD;

    if((OOB_EI_GL_DIRECTION & cl_req_params->flags) == OOB_EI_GL_DIRECTION)
    {
        sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    }

    return sort_direction;
}


/******************************************************************************
 *
 *  Function Name : CmdcContentListRequest
 *  Description   : Dispatches only cmdc eventlist request
 *
 *  Params        : [IN] CAL_INFO_REQ *cal_info_req     request structure
 *                : [IN] MEMORY_TAG cal_info_resp_tag    response tag
 *                : [IN] BOOLEAN oob    TRUE- on demand query
 *                                      FALSE- inband query
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
static void CmdcContentListRequest(const CAL_INFO_REQ *cal_info_req)
{
    CAL_SESSION *cal_session = NULL;
    ULONG time_out = 0;
    STATUS status = NOT_OK;

    if(OK == (status = RequestCalSessionObj(cal_info_req, &cal_session)))
    {
        status = PostContentListReqToCalTask(cal_session->req_id);

        time_out = SetCListTimeoutValue(status);

        /* Set timer for content list request */
        ContentList_SetTimer(time_out, CAL_EV_CONTENT_LIST_REQ_TIMEOUT, cal_session);
    }/* else, this should never fail*/
}


/****************************************************************************
*
*  Function Name :  PostContentListReqToCalTask
*  Description   :  Post a msg to cal task, for content list request
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS PostContentListReqToCalTask(USHORT req_id)
{
    PL_CAL_INFO_REQ pl_cal_info_req = {0};
    STATUS ret_status = NOT_OK;

    pl_cal_info_req.cal_req_id = req_id;

    if(OS_NO_ERR == OSQEasyPost((void *)&pl_cal_info_req,
                                sizeof(pl_cal_info_req),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_CONTENT_LIST_REQUEST))
    {
        ret_status = OK;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  ActionCmdcContentListRequest
*  Description   :  Handler function called in cal task context, which passes
*                   content list request to cmdc.
*  Returns       :  none
*
*****************************************************************************/
void ActionCmdcContentListRequest(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    USHORT cal_req_id = ((PL_CAL_INFO_REQ *)payload)->cal_req_id;

    (void)GetCalSessionObjByReqId(cal_req_id, &cal_session);

    if(NULL != cal_session)
    {
        RequestContentList(cal_session);
    }
}


/******************************************************************************
*
*  Function Name : Cal_PerformContentListRequest
*  Description   : Perform request
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS RequestContentList(CAL_SESSION * cal_session)
{
    CAL_CMDC_REQUEST_CLASS content_list_req = {0};
    STATUS ret_status = NOT_OK;
    CONTENT_LIST_REQUEST cl_req_params = {0};

    UpdateCmdcReqClassForContentList(&content_list_req, cal_session->req_id);

    /* Get Content List Req Params */
    if(OK == GetContentListReqParams(&cl_req_params, cal_session))
    {
        /* Initiate request to CMDC */
        ret_status = CAL_REQUEST_ContentList(&content_list_req, &cl_req_params);

        cal_session->cmdc_req_handle = content_list_req.request_handle;
        cal_session->prop_coll_handle = content_list_req.prop_coll_req_handle;

        PRINT_RETURN_STATUS((ret_status));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  UpdateCmdcReqClassForContentList
*  Description   :  Update cmdc request class
*  Returns       :  none
*
*****************************************************************************/
static void UpdateCmdcReqClassForContentList(CAL_CMDC_REQUEST_CLASS *req_class,
                                             USHORT req_id)
{
    req_class->client_handle = (uint32_t)GetCmdcClientRegisteredHandle();
    req_class->user_tag = (CMDC_API_UserTag)req_id;
    req_class->callback = CAL_CmdcContentListResponseCb;
}


/****************************************************************************
*
*  Function Name :  GetContentListReqParams
*  Description   :  Get content list request parameters
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS GetContentListReqParams(CONTENT_LIST_REQUEST *cl_req,
                                      CAL_SESSION *cal_session)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    ASYNC_CL_SESSION *cl_session = NULL;
    USHORT cl_session_id = cal_session->cal_info_request.info_req.cmdc_req.cl_req_params.cl_session_id;


    cl_session = GetAsyncClSessionById(cl_session_id);

    if(NULL != cl_session)
    {
        (void)memcpy((void*)cl_req, (void*)&cl_session->request, sizeof(cl_session->request));

        ret_status = OK;
    }

    PRINT_RETURN_STATUS(ret_status);
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SetCListTimeoutValue
 *  Description   : Set content list timout value
 *  Returns       : ULONG time_out
 *
 ******************************************************************************/
static ULONG SetCListTimeoutValue(STATUS status)
{
    ULONG time_out = 0;

    if((OK == status)&&
       (TRUE == IsIpAddressAcquired()))
    {
        time_out = CAL_EVENT_LIST_REQUEST_TIMEOUT;
    }
    else
    {
        time_out = CAL_EVENT_LIST_SKIP_REQUEST_TIMEOUT;
    }

    return time_out;
}


/******************************************************************************
 *
 *  Function Name : ContentList_SetTimer
 *  Description   : Set timer
 *  Returns       : none
 *
 ******************************************************************************/
static void ContentList_SetTimer(ULONG delay, ULONG msg_ev, CAL_SESSION *cal_session)
{
    ULONG timer_id = 0;

    /* set timer so that application doesn't wait indefinately */
    (void)TimerSetTimerEx(&timer_id,
                        delay,
                        CAL_EV_QUEUE,
                        GetCalTaskSourceId(),
                        GetCalTaskSourceId(),
                        msg_ev);

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ContentList_SetTimer", "timer_id %u", timer_id));

    /* Update timer id with the cal session */
    (void)Cal_SetSessionTimerId(cal_session, timer_id);
}


/******************************************************************************
 *
 *  Function Name : CAL_REQUEST_ContentList
 *  Description   : Performs chain of actions to complete content list request
 *                  with cmdc
*  Returns       :  OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CAL_REQUEST_ContentList(CAL_CMDC_REQUEST_CLASS *this_request,
                                      CONTENT_LIST_REQUEST *cl_req_params)
{
    CMDC_CONTENT_LIST_REQUESTOR_CHAIN *content_list_request_chain = f_cmdc_content_list_request;
    STATUS ret_status = OK;
    ULONG indx = 0;

    while((NULL != content_list_request_chain[indx]) && (OK == ret_status))
    {
        ret_status |= content_list_request_chain[indx](this_request, cl_req_params);
        indx++;
    }

    if(OK != ret_status)
    {
        indx--;
        CAL_Release_Individual_Handles(this_request, (BYTE)indx);
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_ContentListRequest
 *  Description   : request
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_ContentListRequest(USHORT cl_session_id, UBYTE next_handle_indx, ContentListHandleCb callback)
{
    CAL_INFO_REQ cal_info_req;

    ClearCalInfoReq(&cal_info_req);

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_ContentListRequest","session_id %u next_handle_indx %u",cl_session_id,next_handle_indx));

    FormCalContentListRequest(&cal_info_req, cl_session_id, callback, next_handle_indx);

    CmdcContentListRequest(&cal_info_req);
}


/******************************************************************************
 *
 *  Function Name : FormCalContentListRequest
 *  Description   : Frame request
 *  Returns       : none
 *
 ******************************************************************************/
static void FormCalContentListRequest(CAL_INFO_REQ *cal_info_req,
                                      USHORT cl_session_id,
                                      ContentListHandleCb callback,
                                      UBYTE next_handle_indx)
{
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    ASYNC_CL_SESSION *clist_session = NULL;
    ULONG max_contents_required = 0;

    /* Fill up the request structure */
    cal_info_req->synch = FALSE;

    /* Set request type, ULive01721935*/
    cal_info_req->req_type = CONTENT_LIST_REQ;

    cal_info_req->info_req.cmdc_req.cl_req_params.cl_session_id = cl_session_id;
    cal_info_req->info_req.cmdc_req.cl_req_params.callback = callback;
    cal_info_req->info_req.cmdc_req.cl_req_params.next_handle_indx = next_handle_indx;

    clist_session = GetAsyncClSessionById(cl_session_id);

    if(NULL != clist_session)
    {
        max_contents_required = (clist_session->request.max_contents - clist_session->request.num_of_contents_copied);
    }

    cal_info_req->info_req.cmdc_req.cl_req_params.max_contents_required = max_contents_required;
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
}

#endif /* IP_CMDC_SI_CLIENT */

