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
*  File Name        : cal_cmdc_grid_request.c
*  Author           : Divya V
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
#include "dp_common.h"
/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

#ifdef IP_CMDC_SI_CLIENT

static STATUS CAL_Grid_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Grid_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Grid_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Grid_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Grid_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_Grid_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request) ;

static CMDC_REQUESTOR_CHAIN f_cmdc_grid_request[] = {
                                                        CAL_Grid_REQUEST_Constructor,
                                                        CAL_Grid_REQUEST_Requestor,
                                                        CAL_Grid_REQUEST_SetFilterParams,
                                                        CAL_Grid_REQUEST_SetRequestParams,
                                                        CAL_Grid_REQUEST_SetConfigParams,
                                                        CAL_Grid_REQUEST_PerformRequest,
                                                        NULL
                                                      };

#define CMDC_GRID_PROPERTY_REQUEST          {   CMDC_API_PROPERTY_SERVICE_OBJECT,\
                                                CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,\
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
                                                CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES\
                                            }


static STATUS CAL_SetFilterParam_EventStartDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_SetFilterParam_EventEndDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_SetFilterParam_ServiceList(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;

typedef STATUS (*GRID_FILTER_REQUESTOR_CHAIN)(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
static GRID_FILTER_REQUESTOR_CHAIN f_grid_filter_request[] = {  CAL_SetFilterParam_EventStartDateTime,
                                                                CAL_SetFilterParam_EventEndDateTime,
                                                                CAL_SetFilterParam_Language,
                                                                CAL_SetFilterParam_ServiceList,
                                                                CAL_SetFilterParam_RegionID,
                                                                NULL
                                                             } ;


/****************************************************************************
*
*  Function Name    :   CAL_Perform_GridWindowRequest
*  Description      :   Call visitor chain for grid request,
*                 call destructor
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CAL_Perform_GridWindowRequest(CAL_CMDC_REQUEST_CLASS * this_request)
{
    STATUS retStatus = OK;
    CMDC_REQUESTOR_CHAIN* gridRequestChain = f_cmdc_grid_request ;
    BYTE indx = -1;

    while((*gridRequestChain != NULL) && (retStatus == OK))
    {
        retStatus = (*gridRequestChain++)(this_request);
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
*  Function Name:  CAL_Grid_REQUEST_Constructor
*  Description   :  Initialise handles
*  Parameters    :
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = OK ;

    this_request->request_handle = CMDC_API_INVALID_HANDLE ;
    this_request->prop_coll_req_handle = 0 ;

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_REQUEST_Requestor
*  Description   : Get CMDC request handle
*  Parameters    :
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_REQUEST_SetFilterParams
*  Description   : Call visitor chain for setting filter params for grid request
*  Parameters    :
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    CAL_SESSION *calSession = NULL ;
    GRID_FILTER_REQUESTOR_CHAIN *gridFilterRequestChain = f_grid_filter_request ;

    retStatus = GetCalSessionObjByReqId(this_request->user_tag, &calSession) ;
    if(retStatus != OK)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_REQUEST_SetFilterParams", "GetCalSessionObjByReqId Failed"));
    }
    else
    {
        while( (*gridFilterRequestChain != NULL) && (retStatus == OK) )
        {
            retStatus = (*gridFilterRequestChain++)(calSession, this_request) ;
        }
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name:  CAL_SetFilterParam_EventStartDateTime
*  Description   :  Set event start date time filter param
*  Parameters    :
*  Returns       :  OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_SetFilterParam_EventStartDateTime(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus ;
    CMDC_API_Filter_Info_t filterParams ;

    filterParams.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME ;
    filterParams.num_of_values = 1 ;
    filterParams.value.time_value = (SYSTEMTIME_TIMEDATE *)&(calSession->cal_info_request.info_req.cmdc_req.grid_window_req.req_time.start_time) ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;

}


/****************************************************************************
*
*  Function Name:  CAL_SetFilterParam_EventEndDateTime
*  Description   : Set event end date time
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_SetFilterParam_EventEndDateTime(CAL_SESSION * calSession,CAL_CMDC_REQUEST_CLASS * this_request)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus ;
    CMDC_API_Filter_Info_t filterParams ;

    filterParams.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME ;
    filterParams.num_of_values = 1 ;
    filterParams.value.time_value = (SYSTEMTIME_TIMEDATE *)&(calSession->cal_info_request.info_req.cmdc_req.grid_window_req.req_time.end_time) ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;
}

/****************************************************************************
*
*  Function Name:  CAL_SetFilterParam_ServiceList
*  Description   : Set CMDC service id list in filter param
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_SetFilterParam_ServiceList(CAL_SESSION *calSession,
                                             CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEMLOCATOR_Handle sysLocHandles[CAL_MAX_GRID_WINDOW_SERVICES] = {0};
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams;
    ULONG numOfServices = 0U;
    SERVICE_REF *service_ref = NULL;

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t));
    numOfServices = calSession->cal_info_request.info_req.cmdc_req.grid_window_req.serv_list.num_of_services;

    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    service_ref = calSession->cal_info_request.info_req.cmdc_req.grid_window_req.serv_list.service_ref;

    retStatus = GetSysLocHandlesFromServiceRef(service_ref, sysLocHandles, numOfServices);
    if(retStatus == OK)
    {
        filterParams.filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
        filterParams.num_of_values = (uint32_t)numOfServices;
        filterParams.value.sysloc_handle = sysLocHandles;

        cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                  1,
                                                  &filterParams);

        DestroySysLocHandles(numOfServices, sysLocHandles);

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    }
    return retStatus;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_REQUEST_SetRequestParams
*  Description   : Set property collection handle for grid request
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_GRID_PROPERTY_REQUEST ;

    cmdcApiStatus = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                            sizeof(property_collection)/sizeof(uint32_t),
                            property_collection,
                            &this_request->prop_coll_req_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_REQUEST_SetConfigParams
*  Description   : Configure CMDC request for grid
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t  configParams;
    uint8_t pset_group[] = CAL_PSET_GROUP_4;
    /*Ulive1745121*/

    memset((void *)&configParams, 0, sizeof(CMDC_API_Request_Config_Params_t));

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
*  Function Name:  CAL_Grid_REQUEST_PerformRequest
*  Description   : Perform grid request to CMDC
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus;
}

#endif /* IP_CMDC_SI_CLIENT */


