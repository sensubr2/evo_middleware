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
*  File Name        : cal_cmdc_inband_request.c
*  Author           : Divya V
*  Originated       : 28/6/2011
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

/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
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
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

static STATUS CAL_Inband_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Inband_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Inband_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Inband_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Inband_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Inband_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request) ;

static CMDC_REQUESTOR_CHAIN f_cmdc_inband_request[] = {
                                                        CAL_Inband_REQUEST_Constructor,
                                                        CAL_Inband_REQUEST_Requestor,
                                                        CAL_Inband_REQUEST_SetFilterParams,
                                                        CAL_Inband_REQUEST_SetRequestParams,
                                                        CAL_Inband_REQUEST_SetConfigParams,
                                                        CAL_Inband_REQUEST_PerformRequest,
                                                        NULL
                                                      };

static STATUS CAL_SetFilterParam_BCastStartDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_SetFilterParam_BCastEndDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_SetFilterParam_ServiceList(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;

typedef STATUS (*INBAND_FILTER_REQUESTOR_CHAIN)(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static INBAND_FILTER_REQUESTOR_CHAIN f_inband_filter_request[] = {  CAL_SetFilterParam_BCastStartDateTime,
                                                                    CAL_SetFilterParam_BCastEndDateTime,
                                                                    CAL_SetFilterParam_Language,
                                                                    CAL_SetFilterParam_ServiceList,
                                                                    CAL_SetFilterParam_RegionID,
                                                                    NULL
                                                                 } ;

extern void GetBouquetIDAsSystemStringHandle(SYSTEMSTRING_Handle *bouquet_handle) ;

#ifdef ENABLE_CACHE_LONGSYNOPSIS
#define CMDC_INBAND_PROPERTY_REQUEST    {CMDC_API_PROPERTY_SERVICE_OBJECT,\
                                         CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,\
                                         CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                         CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                         CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                         CMDC_API_PROPERTY_CONTENT_S_GENRE,\
                                         CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,\
                                         CMDC_API_PROPERTY_CONTENT_S_TITLE,\
                                         CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,\
                                         CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,\
                                         CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,\
                                         CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,\
                                         CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE\
                                        }
#else
#define CMDC_INBAND_PROPERTY_REQUEST    {CMDC_API_PROPERTY_SERVICE_OBJECT,\
                                         CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,\
                                         CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                         CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                         CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                         CMDC_API_PROPERTY_CONTENT_S_GENRE,\
                                         CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,\
                                         CMDC_API_PROPERTY_CONTENT_S_TITLE,\
                                         CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,\
                                         CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,\
                                         CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,\
                                         CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,\
                                         CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,\
                                         CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE\
                                        }
#endif /* ENABLE_CACHE_LONGSYNOPSIS */


/****************************************************************************
*
*  Function Name    :   CAL_Perform_InbandScheduleRequest   
*  Description      :   Call visitor chain for inband request to CMDC,
*                   trigger destructor
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
STATUS CAL_Perform_InbandScheduleRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = OK;
    CMDC_REQUESTOR_CHAIN* inbandRequestChain = f_cmdc_inband_request ;
    BYTE indx = -1;

    while((*inbandRequestChain != NULL) && (retStatus == OK))
    {
        retStatus = (*inbandRequestChain++)(this_request);
        indx++;
    }
    if (retStatus != OK)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }
    return retStatus;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_Constructor   
*  Description      :   Initialse handles
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = OK ;

    this_request->request_handle = CMDC_API_INVALID_HANDLE ;
    this_request->prop_coll_req_handle = 0 ;

    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_Requestor   
*  Description      :   Get CMDC request handle
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_SetFilterParams   
*  Description      :   Call visitor chain for setting filter params for inband request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    CAL_SESSION *calSession = NULL ;
    INBAND_FILTER_REQUESTOR_CHAIN *inbandFilterRequestChain = f_inband_filter_request ;

    retStatus = GetCalSessionObjByReqId(this_request->user_tag, &calSession) ;
    if(retStatus != OK)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_REQUEST_SetFilterParams", "GetCalSessionObjByReqId Failed"));
    }
    else
    {
        while( (*inbandFilterRequestChain != NULL) && (retStatus == OK) )
        {
            retStatus = (*inbandFilterRequestChain++)(calSession, this_request) ;
        }
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name    :   CAL_SetFilterParam_BCastStartDateTime   
*  Description      :   Set Broadcast Start DateTime filter param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_SetFilterParam_BCastStartDateTime(CAL_SESSION * calSession,CAL_CMDC_REQUEST_CLASS * this_request)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    filterParams.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME ;
    filterParams.num_of_values = 1 ;
    filterParams.value.time_value = (SYSTEMTIME_TIMEDATE *)&(calSession->cal_info_request.info_req.cmdc_req.get_inband_sch_req.window_start) ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_SetFilterParam_BCastEndDateTime   
*  Description      :   Set Broadcast End DateTime filter param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_SetFilterParam_BCastEndDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    filterParams.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterParams.num_of_values = 1 ;
    filterParams.value.time_value = (SYSTEMTIME_TIMEDATE *)&(calSession->cal_info_request.info_req.cmdc_req.get_inband_sch_req.window_end) ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   CAL_SetFilterParam_ServiceList   
*  Description      :   Set CMDC service ids filter param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_SetFilterParam_ServiceList(CAL_SESSION *calSession,
                                             CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEMLOCATOR_Handle sysLocHandles[CAL_MAX_GRID_SERVICES] = {0};
    USHORT numOfServices = 0U;
    SERVICE_REF *service_ref = NULL;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t));
    numOfServices = calSession->cal_info_request.info_req.cmdc_req.get_inband_sch_req.num_of_service;
    service_ref = calSession->cal_info_request.info_req.cmdc_req.get_inband_sch_req.service_ref;

    GetSysLocHandlesFromServiceRef(service_ref, sysLocHandles, (ULONG)numOfServices);

    filterParams.filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
    filterParams.num_of_values = (uint32_t)numOfServices;
    filterParams.value.sysloc_handle = sysLocHandles;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                              1,
                                              &filterParams);

    DestroySysLocHandles((ULONG)numOfServices, sysLocHandles);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_SetRequestParams   
*  Description      :   Set property collection handle for inband request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_INBAND_PROPERTY_REQUEST ;

    cmdcApiStatus = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                            sizeof(property_collection)/sizeof(uint32_t),
                            property_collection,
                            &this_request->prop_coll_req_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_SetConfigParams   
*  Description      :   Configure CMDC reuest for inband
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t  configParams = {0};
    uint8_t pset_group[] = CAL_PSET_GROUP_4;
    /*Ulive1745121*/

    memset((void *)&configParams, 0, sizeof(CMDC_API_Request_Config_Params_t)) ;
    
    configParams.reqId = CMDC_API_RETRIEVAL_TYPE_GRID_LIST ;
    configParams.prop_collection_handle = this_request->prop_coll_req_handle;
    configParams.prop_set_id = pset_group;
    configParams.user_tag = this_request->user_tag;
    configParams.callback = this_request->callback;

    cmdcApiStatus = CMDC_API_Configure_Request(this_request->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void *)&configParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_PerformRequest   
*  Description      :   Perform inband schedule request
*  Parameters       :   
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CAL_Inband_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus;
}



