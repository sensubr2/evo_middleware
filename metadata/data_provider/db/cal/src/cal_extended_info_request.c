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
*  Originated       : 12/10/2012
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
static STATUS EXTENDED_EVENT_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS OOB_EVENT_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS OOB_EVENT_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS EXTENDED_EVENT_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_Filter_DVBUrl(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS EXTENDED_EVENT_Filter_Language(CAL_CMDC_REQUEST_CLASS *this_request);

typedef STATUS (*EXTENDED_EVENT_ReqestorChain)(CAL_CMDC_REQUEST_CLASS *this_request);

static EXTENDED_EVENT_ReqestorChain f_cmdc_extended_info_filter[] =    {EXTENDED_EVENT_Filter_DVBUrl,
                                                                       EXTENDED_EVENT_Filter_RegionId,
                                                                       EXTENDED_EVENT_Filter_Language,
                                                                          NULL};

static EXTENDED_EVENT_ReqestorChain f_cmdc_extended_info_request[]= {EXTENDED_EVENT_REQUEST_Constructor,
                                                                     EXTENDED_EVENT_REQUEST_Requestor,
                                                                     EXTENDED_EVENT_REQUEST_SetFilterParams,
                                                                     EXTENDED_EVENT_REQUEST_SetPropertyParams,
                                                                     EXTENDED_EVENT_REQUEST_SetConfigParams,
                                                                     EXTENDED_EVENT_REQUEST_PerformRequest,
                                                                     NULL};

static EXTENDED_EVENT_ReqestorChain f_cmdc_oob_event_info_request[]= {EXTENDED_EVENT_REQUEST_Constructor,
                                                                     EXTENDED_EVENT_REQUEST_Requestor,
                                                                     EXTENDED_EVENT_REQUEST_SetFilterParams,
                                                                     OOB_EVENT_REQUEST_SetPropertyParams,
                                                                     OOB_EVENT_REQUEST_SetConfigParams,
                                                                     EXTENDED_EVENT_REQUEST_PerformRequest,
                                                                     NULL};

#define CMDC_EXTENDED_INFO_PROPERTY_COLLECTION {CMDC_API_PROPERTY_CONTENT_OBJECT,\
                                                CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,\
                                                CMDC_API_PROPERTY_CONTENT_S_TITLE,\
                                                CMDC_API_PROPERTY_CONTENT_S_GENRE,\
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,\
                                                CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                                CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                                CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                                CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES \
                                               }

#define CMDC_OOB_EVENT_INFO_PROPERTY_COLLECTION {CMDC_API_PROPERTY_CONTENT_OBJECT,\
                                                CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,\
                                                CMDC_API_PROPERTY_CONTENT_S_TITLE,\
                                                CMDC_API_PROPERTY_CONTENT_S_GENRE,\
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,\
                                                CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                                CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                                CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                                CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES, \
                                                CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,\
                                                CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,\
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,\
                                                CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,\
                                                CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,\
                                                CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,\
                                                CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,\
                                                CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE\
                                               }

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_REQUEST_Constructor
*  Description      :   Initialse handles
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    this_request->prop_coll_req_handle = 0;
    this_request->request_handle = CMDC_API_INVALID_HANDLE;

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_REQUEST_Requestor
*  Description      :   Creates Request Handle
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS * this_request)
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
*  Function Name    :   EXTENDED_EVENT_REQUEST_SetFilterParams
*  Description      :   Sets the filter Params
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    EXTENDED_EVENT_ReqestorChain *crid_filter_chain = f_cmdc_extended_info_filter;
    STATUS status = NOT_OK;

    while (NULL != *crid_filter_chain)
    {
        status = (*crid_filter_chain++)(this_request);
    }
    return status;
}

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_Filter_RegionId
*  Description      :   Sets Region ID as filetr Param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request)
{
    uint32_t num_filters = 1;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS status = NOT_OK;
    SYSTEMSTRING_Handle sys_string_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Sort_Value_t filter_sort_value = {0};

    filter_info.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filter_info.num_of_values = 1;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "EXTENDED_EVENT_Filter_RegionId", "Setting the region id"));

    GetBouquetIDAsSystemStringHandle(&sys_string_handle);

    filter_sort_value = (CMDC_API_Filter_Sort_Value_t)&sys_string_handle;
    filter_info.value = filter_sort_value;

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
*  Function Name    :   EXTENDED_EVENT_Filter_Language
*  Description      :   Language as the filter Param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/*ULive01753584*/
static STATUS EXTENDED_EVENT_Filter_Language(CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEMLANG_ISO639 syslang_lang = 0;
    ISO639 pref_lang = {{0}};
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    filterParams.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterParams.num_of_values = 1;

    GetPreferredLanguage(&pref_lang);

    syslang_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(pref_lang.lang[0],
                                                           pref_lang.lang[1],
                                                           pref_lang.lang[2]);

    filterParams.value.syslang_handle = &syslang_lang ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_Filter_DVBUrl
*  Description      :   DVB URL as the filter Param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_Filter_DVBUrl(CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_filters = 1;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;
    UBYTE event_url[DVB_URL_MAX] = {0};
    ISO639 pref_lang;
    CAL_SESSION *cal_session = NULL;
    USHORT event_id = 0;
    SERVICE_REF service_ref = {0};
     (void *)memset(event_url, 0,DVB_URL_MAX);
    memset(&pref_lang,0,sizeof(ISO639));
    GetCalSessionObjByReqId(this_request->user_tag, &cal_session);

    event_id = cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.event_id;
    service_ref = cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.service_reference;

    sprintf((char *)event_url,"dvb~dvb://%04X.%04X.%04X.%04X",service_ref.original_network_id, service_ref.transport_stream_id, service_ref.service_id,event_id);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "EXTENDED_EVENT_Filter_DVBUrl", "Event url is %s ", event_url));

    GetPreferredLanguage(&pref_lang);

    Cal_CreateSystemString(event_url, DVB_URL_MAX, &pref_lang, &sys_handle);

       filter_info.filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
    filter_info.num_of_values = 1;
    filter_info.value.str_handle =  &sys_handle;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                num_filters,
                                &filter_info);

    Cal_SystemStringDestroy(sys_handle);
    /*ULive01505070*/

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_REQUEST_SetPropertyParams
*  Description      :   Sets Property COllection
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    uint32_t property_collection[] = CMDC_EXTENDED_INFO_PROPERTY_COLLECTION;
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
*  Function Name    :   EXTENDED_EVENT_REQUEST_SetConfigParams
*  Description      :   Sets Config Params
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    CMDC_API_Request_Config_Params_t config_values = {0};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint8_t pset_group[] = CAL_PSET_GROUP_4;
    /*Ulive1745121*/

    config_values.callback = this_request->callback;
    config_values.prop_collection_handle = this_request->prop_coll_req_handle;
    config_values.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    config_values.prop_set_id = pset_group;
    config_values.user_tag = this_request->user_tag;

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                  CMDC_API_REQUEST_CONFIG_PARAMS,
                                  (void *)&config_values);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   OOB_EVENT_REQUEST_SetPropertyParams
*  Description      :   Sets Property COllection
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS OOB_EVENT_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    uint32_t property_collection[] = CMDC_OOB_EVENT_INFO_PROPERTY_COLLECTION;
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
*  Function Name    :   OOB_EVENT_REQUEST_SetConfigParams
*  Description      :   Sets Config Params
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS OOB_EVENT_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    CMDC_API_Request_Config_Params_t config_values = {0};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    //TODO  what should this be G3/G4?
    uint8_t pset_group[] = CAL_PSET_GROUP_3;

    config_values.callback = this_request->callback;
    config_values.prop_collection_handle = this_request->prop_coll_req_handle;
    //TODO  should this be CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL?
    config_values.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    config_values.prop_set_id = pset_group;
    config_values.user_tag = this_request->user_tag;

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                  CMDC_API_REQUEST_CONFIG_PARAMS,
                                  (void *)&config_values);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   EXTENDED_EVENT_REQUEST_PerformRequest
*  Description      :   Performs Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS EXTENDED_EVENT_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS * this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   PerformExtendedInfoRequest
*  Description      :   Vistor Chain for Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS PerformExtendedInfoRequest(CAL_CMDC_REQUEST_CLASS* this_request)
{
    EXTENDED_EVENT_ReqestorChain *extended_info_request_chain = f_cmdc_extended_info_request;
       STATUS status = OK;
    BYTE indx = -1;

    while((NULL != *extended_info_request_chain) && (OK == status))
    {
        status = (*extended_info_request_chain++)(this_request);
        indx++;
    }

    if (NOT_OK == status)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }
    return status;
}

/****************************************************************************
*
*  Function Name    :   PerformOOBEventInfoRequest
*  Description      :   Vistor Chain for Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS PerformOOBEventInfoRequest(CAL_CMDC_REQUEST_CLASS* this_request)
{
    EXTENDED_EVENT_ReqestorChain *oob_event_info_request_chain = f_cmdc_oob_event_info_request;
    STATUS status = OK;
    BYTE indx = -1;

    while((NULL != *oob_event_info_request_chain) && (OK == status))
    {
        status = (*oob_event_info_request_chain++)(this_request);
        indx++;
    }

    if (NOT_OK == status)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }
    return status;
}

