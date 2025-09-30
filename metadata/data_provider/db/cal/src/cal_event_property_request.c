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
*  File Name        : cal_event_property_request.c
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : Gets event properties from cache, if available, else
*                     passes the request to CMDC server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "event_property_request_internal.h"

#ifdef IP_CMDC_SI_CLIENT

/***************************************************************************/
#define CMDC_EVENT_PROP_REQ_PROPERTY_LIST {CMDC_API_PROPERTY_SERVICE_OBJECT,\
                                           CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,\
                                           CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,\
                                           CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,\
                                           CMDC_API_PROPERTY_CONTENT_I_DURATION,\
                                           CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,\
                                           CMDC_API_PROPERTY_CONTENT_S_TITLE,\
                                           CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,\
                                          };


CMDC_EV_PROP_REQUESTOR_CHAIN f_ev_prop_requestor[] = {CAL_EVENT_PROP_REQUEST_Constructor,
                                                      CAL_EVENT_PROP_REQUEST_Requestor,
                                                      CAL_EVENT_PROP_REQUEST_SetFilterParams,
                                                      CAL_EVENT_PROP_REQUEST_SetRequestParams,
                                                      CAL_EVENT_PROP_REQUEST_SetConfigParams,
                                                      CAL_EVENT_PROP_REQUEST_PerformRequest,
                                                      NULL
                                                       };

CMDC_EV_PROP_FILT_REQUESTOR_CHAIN f_ev_prop_filter_requestor[] = {SetFiltParam_StartDateTime,
                                                                  SetFilterParam_EndDateTime,
                                                                  SetFilterParam_Language,
                                                                  SetFilterParam_ServiceList,
                                                                  SetFilterParam_RegionId,
                                                                  NULL
                                                                   };

/****************************************************************************
*
*  Function Name : Cal_SendEventPropertyRequest
*  Description   : Send event property request
*  Parameters    : [In] ULONG session_id,
*                  [In] UBYTE next_handler_indx,
*                  [In] EventPropertyHandler callback)
*  Returns       : STATUS
*
*****************************************************************************/
STATUS Cal_SendEventPropertyRequest(ULONG event_prop_session_id,
                                    UBYTE next_handler_indx,
                                    EventPropertyHandler callback)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session = NULL;
    STATUS ret_status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);

    FrameRequest(&cal_info_req,
                 event_prop_session_id,
                 next_handler_indx,
                 callback);

    ret_status = RequestCalSessionObj(&cal_info_req, &cal_session);

    if(OK == ret_status)
    {
        SetEventPropertyTimer(cal_session);

        (void)PostEventToCal(cal_session->req_id);

        EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_SendEventPropertyRequest", "posting CAL_EV_EVENT_PROP_REQUEST"));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name : SetEventPropertyTimer
*  Description   : Set the timer ON
*  Parameters    : [In] CAL_SESSION *cal_session
*  Returns       : none
*
*****************************************************************************/
static void SetEventPropertyTimer(CAL_SESSION *cal_session)
{
    ULONG time_out = SetEventPropertyTimeoutVal();

    Cal_SetTimer(time_out, CAL_EV_EVENT_PROP_TIMEOUT, cal_session);
}


/****************************************************************************
*
*  Function Name : PostEventToCal
*  Description   : Post CAL_EV_EVENT_PROP_REQUEST to cal task
*  Parameters    : [In] USHORT req_id
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS PostEventToCal(USHORT req_id)
{
    STATUS ret_status = NOT_OK;
    PL_CAL_INFO_REQ pl_cal_info_req;

    pl_cal_info_req.cal_req_id = req_id;

    if(OS_NO_ERR == OSQEasyPost((void*)&pl_cal_info_req,
                                 sizeof(pl_cal_info_req),
                                 CAL_EV_QUEUE,
                                 OSGetTaskID(),
                                 GetCalTaskSourceId(),
                                 CAL_EV_EVENT_PROP_REQUEST))
    {
        ret_status = OK;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name : FrameRequest
*  Description   : Frame request
*  Parameters    : [Out] CAL_INFO_REQ *cal_info_req
*                   [In]  ULONG event_prop_session_id,
*                  [In]  UBYTE next_handler_indx,
*                  [In]  EventPropertyHandler callback
*  Returns       : none
*
*****************************************************************************/
static void FrameRequest(CAL_INFO_REQ *cal_info_req,
                         ULONG event_prop_session_id,
                         UBYTE next_handler_indx,
                         EventPropertyHandler callback)
{
    CAL_EVENT_PROPERTY_REQ *req = NULL;

    cal_info_req->synch = FALSE;
    cal_info_req->callback = NULL;

    /* Set request type, ULive01721935*/
    cal_info_req->req_type = EV_PROP_REQ;

    req = &cal_info_req->info_req.cmdc_req.event_property_req;

    req->callback = callback; /* EventPropertyHandlerCB */
    req->event_prop_session_id = event_prop_session_id;
    req->next_handler_indx = next_handler_indx;
}


/****************************************************************************
*
*  Function Name : SetEventPropertyTimeoutVal
*  Description   : Set event property time out value
*  Parameters    : none
*  Returns       : ULONG time_out
*
*****************************************************************************/
static ULONG SetEventPropertyTimeoutVal(void)
{
    ULONG time_out = 0;

    if(TRUE == IsIpAddressAcquired())
    {
        time_out = CAL_EVENT_PROPERTY_TIME_OUT;
    }
    else
    {
        time_out = CAL_EVENT_PROPERTY_TIME_OUT_ERROR;
    }

    return time_out;
}


/****************************************************************************
*
*  Function Name : Cal_EventPropertyCallback
*  Description   : Does internal callback
*  Parameters    : [In] void *cal_session
*  Returns       : none
*
*****************************************************************************/
void Cal_EventPropertyCallback(void *cal_session)
{
    CAL_EVENT_PROPERTY_REQ *req = NULL;

    req = &((CAL_SESSION*)cal_session)->cal_info_request.info_req.cmdc_req.event_property_req;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_EventPropertyCallback",
                    "Doing Callback event_prop_session_id %u next_handler_indx %u",
                    req->event_prop_session_id,
                    req->next_handler_indx));

    req->callback(req->event_prop_session_id, req->next_handler_indx, req->callback);
}


/****************************************************************************
*
*  Function Name : PassEventPropertyRequetToCmdc
*  Description   : Pass event property request to cmdc
*  Parameters    : [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : [In/Out] CAL_SESSION *cal_session
*
*****************************************************************************/
static STATUS PassEventPropertyRequetToCmdc(OOB_EVENT_PROP_QUERY *oob_query,
                                            CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cmdc_req_obj = {0};
    STATUS ret_status = NOT_OK;

    UpdateCmdcReqClassForEventProp(&cmdc_req_obj, cal_session->req_id);

    ret_status = CAL_REQUEST_EventProperty(&cmdc_req_obj, oob_query);

    cal_session->cmdc_req_handle = cmdc_req_obj.request_handle;

    cal_session->prop_coll_handle = cmdc_req_obj.prop_coll_req_handle;

    return ret_status;
}


/****************************************************************************
*
*  Function Name : CAL_REQUEST_EventProperty
*  Description   : Sets request properties with cmdc client
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_REQUEST_EventProperty(CAL_CMDC_REQUEST_CLASS *req_obj,
                                        OOB_EVENT_PROP_QUERY *oob_query)
{
    CMDC_EV_PROP_REQUESTOR_CHAIN *requestor = f_ev_prop_requestor;
    ULONG indx = 0;
    STATUS ret_status = OK;

    while((NULL != requestor[indx]) && (OK == ret_status))
    {
        ret_status = requestor[indx](req_obj, oob_query);
        indx++;
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CAL_REQUEST_EventProperty","ret_status 0x%x", ret_status));

    return ret_status;
}


/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_Constructor
*  Description   : Request constructor
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *req_obj,
                                                 OOB_EVENT_PROP_QUERY *oob_query)
{
    oob_query = oob_query;

    req_obj->request_handle = CMDC_API_INVALID_HANDLE;
    req_obj->prop_coll_req_handle = 0;

    return OK;
}

/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_Requestor
*  Description   : Creates request handle with cmdc client
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *req_obj,
                                               OOB_EVENT_PROP_QUERY *oob_query)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    oob_query = oob_query;

    cmdc_api_status = CMDC_API_Create_RequestHandle(req_obj->client_handle, &req_obj->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_SetFilterParams
*  Description   : Set request filters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *req_obj,
                                                     OOB_EVENT_PROP_QUERY *oob_query)
{
    EVENT_PROPERTY_REQUEST req_params;
    CMDC_EV_PROP_FILT_REQUESTOR_CHAIN *filter_requestor = f_ev_prop_filter_requestor;
    STATUS ret_status = NOT_OK;
    ULONG indx = 0;

    ret_status = GetRequestParams(&req_params, (USHORT)req_obj->user_tag);

    while((NULL != filter_requestor[indx]) && (OK == ret_status))
    {
        ret_status = filter_requestor[indx](req_obj, &req_params, oob_query);
        indx++;
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name : SetFiltParam_StartDateTime
*  Description   : Set request start date and time
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*                  [In] EVENT_PROPERTY_REQUEST *req_params
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetFiltParam_StartDateTime(CAL_CMDC_REQUEST_CLASS *req_obj,
                                          EVENT_PROPERTY_REQUEST *req_params,
                                          OOB_EVENT_PROP_QUERY *oob_query)
{
    TIME_STAMP req_start_time = 0;

    oob_query = oob_query;

    req_start_time = ConvertNdsTimeToTimeStamp(&(req_params->start_date_time));

    return SetRequestTime(req_obj, req_start_time, CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME);
}


/****************************************************************************
*
*  Function Name : SetRequestTime
*  Description   : Set request time
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] TIME_STAMP req_time,
*                  [In] CMDC_API_Filter_Params_t filter_param_id
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetRequestTime(CAL_CMDC_REQUEST_CLASS *req_obj,
                             TIME_STAMP req_time,
                             CMDC_API_Filter_Params_t filter_param_id)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t filter_params = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEMTIME_TIMEDATE time_value = (SYSTEMTIME_TIMEDATE)req_time;

    memset((void*)&filter_params, 0, sizeof(filter_params));

    filter_params.filter_param_id = filter_param_id;
    filter_params.num_of_values = 1;
    filter_params.value.time_value = &time_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(req_obj->request_handle,
                                                1,
                                                &filter_params);


    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name : SetFilterParam_EndDateTime
*  Description   : Set filter param end date time
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] EVENT_PROPERTY_REQUEST *req_params
*                  [In] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetFilterParam_EndDateTime(CAL_CMDC_REQUEST_CLASS *req_obj,
                                          EVENT_PROPERTY_REQUEST *req_params,
                                          OOB_EVENT_PROP_QUERY *oob_query)
{
    TIME_STAMP req_end_time = 0;

    oob_query = oob_query;

    req_end_time = ConvertNdsTimeToTimeStamp(&(req_params->start_date_time));
    req_end_time = (req_end_time + req_params->window_duration);

    return SetRequestTime(req_obj, req_end_time, CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME);
}


/****************************************************************************
*
*  Function Name : SetFilterParam_Language
*  Description   : Set filter param language
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] EVENT_PROPERTY_REQUEST *req_params,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetFilterParam_Language(CAL_CMDC_REQUEST_CLASS *req_obj,
                                       EVENT_PROPERTY_REQUEST *req_params,
                                       OOB_EVENT_PROP_QUERY *oob_query)
{
    CMDC_API_Filter_Info_t filter_param = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    SYSTEMLANG_ISO639 system_lang = 0;
    STATUS ret_status = NOT_OK;
    CMDC_API_Filter_Sort_Value_t sort_value = {0};

    req_params = req_params;
    oob_query = oob_query;

    filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filter_param.num_of_values = 1;

    Cal_GetSystemLangISO639(&system_lang);

    sort_value.syslang_handle = &system_lang;
    filter_param.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(req_obj->request_handle, 1, &filter_param);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : SetFilterParam_ServiceList
*  Description   : Set filter param list of services
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] EVENT_PROPERTY_REQUEST *req_params,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetFilterParam_ServiceList(CAL_CMDC_REQUEST_CLASS *req_obj,
                                          EVENT_PROPERTY_REQUEST *req_params,
                                          OOB_EVENT_PROP_QUERY *oob_query)
{
    CMDC_API_Filter_Info_t filter_params;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    req_params = req_params;

    memset((void*)&filter_params, 0, sizeof(filter_params));

    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    ret_status = GetSysLocHandlesFromServiceRef(oob_query->service_ref,
                                   oob_query->serv_id_handle,
                                   oob_query->num_of_services);
    if(ret_status == OK)
    {
        filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST ;
        filter_params.num_of_values = oob_query->num_of_services;
        filter_params.value.sysloc_handle = oob_query->serv_id_handle;

        cmdc_api_status = CMDC_API_Set_FilterParams(req_obj->request_handle,
                                                    1,
                                                    &filter_params);

        GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

        DestroySysLocHandles(oob_query->num_of_services, oob_query->serv_id_handle);
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name : SetFilterParam_RegionId
*  Description   : Set region id
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] EVENT_PROPERTY_REQUEST *req_params,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetFilterParam_RegionId(CAL_CMDC_REQUEST_CLASS *req_obj,
                                       EVENT_PROPERTY_REQUEST *req_params,
                                       OOB_EVENT_PROP_QUERY *oob_query)
{
    req_params = req_params;
    oob_query = oob_query;

    return CAL_SetFilterParam_RegionID(NULL, req_obj);
}

/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_SetRequestParams
*  Description   : Set request parameters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *req_obj,
                                                      OOB_EVENT_PROP_QUERY *oob_query)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t prop_collection[] = CMDC_EVENT_PROP_REQ_PROPERTY_LIST;

    oob_query = oob_query;

    cmdc_api_status = CMDC_API_Create_PropertyCollection(req_obj->client_handle,
                                                         sizeof(prop_collection)/sizeof(uint32_t),
                                                         prop_collection,
                                                         &req_obj->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_SetConfigParams
*  Description   : Set configuration parameters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *req_obj,
                                                     OOB_EVENT_PROP_QUERY *oob_query)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t configParams = {0};

    oob_query = oob_query;

    memset((void *)&configParams, 0, sizeof(CMDC_API_Request_Config_Params_t)) ;

    configParams.reqId = CMDC_API_RETRIEVAL_TYPE_GRID_LIST ;
    configParams.prop_collection_handle = req_obj->prop_coll_req_handle;
    configParams.prop_set_id = NULL;
    configParams.user_tag = req_obj->user_tag;
    configParams.callback = req_obj->callback;

    cmdc_api_status = CMDC_API_Configure_Request(req_obj->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void*)&configParams);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EVENT_PROP_REQUEST_PerformRequest
*  Description   : Perform request
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *req_obj,
*                  [In] OOB_EVENT_PROP_QUERY *oob_query)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EVENT_PROP_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *req_obj,
                                                    OOB_EVENT_PROP_QUERY *oob_query)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    oob_query = oob_query;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EVENT_PROP_REQUEST_PerformRequest", "Perform Request"));

    cmdc_api_status = CMDC_API_Perform_Request(req_obj->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name : GetRequestParams
*  Description   : Get event property request parameters from session
*  Parameters    : [In]  USHORT cal_session_id
*                  [Out] EVENT_PROPERTY_REQUEST *req_params
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS GetRequestParams(EVENT_PROPERTY_REQUEST *req_params,
                               USHORT cal_session_id)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    EVENT_PROPERTY_REQUEST *req = NULL;
    ULONG ev_prop_req_id = 0;
    CAL_SESSION *cal_session = NULL;

    (void)memset((void*)req_params, 0, sizeof(*req_params));

    if(OK == GetCalSessionObjByReqId(cal_session_id, &cal_session))
    {
        ev_prop_req_id = cal_session->cal_info_request.info_req.cmdc_req.event_property_req.event_prop_session_id;

        req = GetEventPropertyReqParams(ev_prop_req_id);

        if(NULL != req)
        {
            memcpy((void*)req_params, (void*)req, sizeof(*req_params));
            ret_status = OK;
        }
    }
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */

    return ret_status;
}

/****************************************************************************
*
*  Function Name : UpdateCmdcReqClassForEventProp
*  Description   : Update request class
*  Parameters    : [Out] CAL_CMDC_REQUEST_CLASS *req_class,
*                  [In]  USHORT req_id)
*  Returns       : none
*
*****************************************************************************/
static void UpdateCmdcReqClassForEventProp(CAL_CMDC_REQUEST_CLASS *req_class,
                                           USHORT req_id)
{
    req_class->client_handle = (uint32_t)GetCmdcClientRegisteredHandle();
    req_class->user_tag = (CMDC_API_UserTag)req_id;
    req_class->callback = CAL_CmdcEventPropertyResponseCb;
}


/****************************************************************************
*
*  Function Name : ActionEventPropertyRequest
*  Description   : cal task handler for event prop req
*  Parameters    : [In] void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionEventPropertyRequest(void *payload)
{
    PL_CAL_INFO_REQ *pld = (PL_CAL_INFO_REQ *)payload;
    EVENT_PROPERTY_SESSION *session = NULL;
    OOB_EVENT_PROP_QUERY oob_query;
    CAL_SESSION *cal_session = NULL;

    memset((void*)&oob_query, 0, sizeof(oob_query));

    /* Step 1: Extract Request Parameter */
    session = GetEventPropSessionByCalReqId(pld->cal_req_id, &cal_session);

    if(NULL != session)
    {
        /* Step 2: Copy Data From Cache */
        CopyEventPropertiesFromCache(session, &oob_query);

        if(0 < oob_query.num_of_services)
        {
            /* This indicates, there are services for which we need to query server for
            event properties */

            /* Step 3: Call cmdc api for on demand query */
            (void)PassEventPropertyRequetToCmdc(&oob_query, cal_session);
        }
        else
        {
            /* Clear timer */
            Cal_ClearTimer(&cal_session->cal_timer_id);

            /* Pass the responsibility to the next object handler */
            Cal_EventPropertyCallback(cal_session);

            /* ULive01480292: [OTT CA] Schedule data beyond 6hrs is lost for all OTT
            Services on navigating to program info screen to view Extended synopsis */
            (void)ReleaseCalSessionObj(cal_session);
        }
    }
}


/****************************************************************************
*
*  Function Name : GetEventPropSessionByCalReqId
*  Description   : Get event prop session by cal request id
*  Parameters    : [In]  USHORT cal_req_id,
*                   [Out] CAL_SESSION **cal_session
*  Returns       :
*
*****************************************************************************/
static EVENT_PROPERTY_SESSION *GetEventPropSessionByCalReqId(USHORT cal_req_id,
                                                             CAL_SESSION **cal_session)
{
    EVENT_PROPERTY_SESSION *event_prop_session = NULL;

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    GetCalSessionObjByReqId(cal_req_id, cal_session);

    if(NULL != *cal_session)
    {
        event_prop_session = GetEventPropertySessionBySessionId((*cal_session)->cal_info_request.info_req.cmdc_req.event_property_req.event_prop_session_id);
    }
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */

    return event_prop_session;
}


/****************************************************************************
*
*  Function Name : GetEventPropSessionFromCalSession
*  Description   : Get event prop session from cal session
*  Parameters    : [In] const void *cal_session
*  Returns       : EVENT_PROPERTY_SESSION *
*
*****************************************************************************/
EVENT_PROPERTY_SESSION *GetEventPropSessionFromCalSession(const void *cal_session)
{
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    return GetEventPropertySessionBySessionId(((CAL_SESSION*)cal_session)->cal_info_request.info_req.cmdc_req.event_property_req.event_prop_session_id);
#else
    return NULL;
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */
}


/****************************************************************************
*
*  Function Name : CopyEventPropertiesFromCache
*  Description   : Copy event properties from cache
*  Parameters    : [In]  EVENT_PROPERTY_SESSION *session
*                   [Out] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : none
*
*****************************************************************************/
static void CopyEventPropertiesFromCache(EVENT_PROPERTY_SESSION *session,
                                         OOB_EVENT_PROP_QUERY *oob_query)
{
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    ULONG indx = 0;
    EV_START_AND_END_TIME_STAMP req_time;

    LockEventPropertySem();

    oob_query->num_of_services = 0;
    GetEventPropertyReqTime(&session->req, &req_time);

    for(indx = 0; indx < session->resp->num_of_services; indx++)
    {
        if(OK == IsServiceAvailableInCAL(&session->resp->service_list[indx].service_ref))
        {
        /*ULive01708185:Memory savings is achieved by not caching Extended Synopsis for In-Band OTT events.
         Long synopsis will be obtained on demand*/
#ifdef ENABLE_CACHE_LONGSYNOPSIS
            if(TRUE == IsCacheDataEnough(&session->resp->service_list[indx].service_ref, &req_time))
            {
                CopyEventPropertyFromCache(&session->resp->service_list[indx], &session->req, &req_time);
            }
            else
#endif /* ENABLE_CACHE_LONGSYNOPSIS */
            {
                NoteServiceForOobQuery(&session->resp->service_list[indx].service_ref,
                                       oob_query);
            }
        }
    }

    UnlockEventPropertySem();
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */
}

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT

/****************************************************************************
*
*  Function Name : NoteServiceForOobQuery
*  Description   : Mark service as oob required
*  Parameters    : [In]  const SERVICE_REF *service_ref,
*                  [Out] OOB_EVENT_PROP_QUERY *oob_query
*  Returns       : none
*
*****************************************************************************/
static void NoteServiceForOobQuery(const SERVICE_REF *service_ref,
                                   OOB_EVENT_PROP_QUERY *oob_query)
{
    if(oob_query->num_of_services < MAX_SERVICES_IN_OOB_EVENT_PROP_QUERY)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        CopyServiceRefFromSourceToDest(&(oob_query->service_ref[oob_query->num_of_services]),
                                       service_ref, 1);

        oob_query->num_of_services++; /* Since num_of_services is increamented
        after each call, we are using it as index to array oob_query->service_ref */
    }
}



/****************************************************************************
*
*  Function Name : CopyEventPropertyFromCache
*  Description   : Copy event properties from cache
*  Parameters    : [In/Out] EVENT_PROPERTY_SERVICE *service_list,
*                   [In] const EVENT_PROPERTY_REQUEST *req,
*                  [In] EV_START_AND_END_TIME_STAMP *req_time
*  Returns       : STATUS
*****************************************************************************/
static STATUS CopyEventPropertyFromCache(EVENT_PROPERTY_SERVICE *service_list,
                                         const EVENT_PROPERTY_REQUEST *req,
                                         EV_START_AND_END_TIME_STAMP *req_time)
{
    ULONG indx = 0;
    ULONG num_of_events_copied = 0;
    CAL_EVENT_INFO *ev_list = NULL;
    ULONG num_of_events_in_cache = 0;
    NDS_TIME ev_start_time;
    UBYTE err = OS_TIMEOUT;

    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        ev_list = GetInbandEitService(&service_list->service_ref, &num_of_events_in_cache);

        while((NULL != ev_list)&&
                (indx < num_of_events_in_cache)&&
                (num_of_events_copied < req->max_events_per_service))
        {
            ConvertDayAndTimeToNdsTime(ev_list[indx].event_start_day, ev_list[indx].event_start_time, &ev_start_time);

            if(TRUE == GridEvBoundaryCheck(req_time, &ev_start_time, ev_list[indx].event_duration))
            {
                CopyEventProperties(&service_list->event_list[num_of_events_copied],
                &ev_list[indx]);

                num_of_events_copied++;
            }

            indx++;
        }

        service_list->num_of_events = num_of_events_copied;

        EVENT_LIST_SEM_POST();
    }

    return OK;
}


/****************************************************************************
*
*  Function Name : CopyEventProperties
*  Description   : Copy event properties
*  Parameters    : [Out] EVENT_PROPERTY_LIST *ev_dest,
*                  [In]  CAL_EVENT_INFO *ev_source
*  Returns       : none
*
*****************************************************************************/
static void CopyEventProperties(EVENT_PROPERTY_LIST *ev_dest, CAL_EVENT_INFO *ev_source)
{
    ULONG indx = 0;
    EVENT_STRING_PROPERTY *string_prop;
    UBYTE *long_synopsis = NULL;
    USHORT length = 0;

    /* Currently we support only one property i,e long synopsis */
    for(indx = 0; indx < ev_dest->num_of_properties; indx++)
    {
        if(EVENT_PROPERTY_LONG_SYNOPSIS == ev_dest->event_property_list[indx].type)
        {
            string_prop = (EVENT_STRING_PROPERTY*)ev_dest->event_property_list[indx].property_val.void_ptr;

            if(NULL != (long_synopsis = ev_source->long_synopsis_mem_block.ptr))
            {
                EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "CopyEventProperties",
                                "Copying event property from cache"));

                length = string_prop->length;

                CopyStringFromSourceToDestBuffer(long_synopsis,
                                                 string_prop->data,
                                                 (USHORT)ev_source->long_synopsis_length,
                                                 &length);

                string_prop->length = length;
            }
        }
    }
}

/****************************************************************************
*
*  Function Name : ConvertDayAndTimeToNdsTime
*  Description   : Convert day and time to nds time
*  Parameters    : [In]  USHORT day,
*                  [In]  ULONG day_time,
*                  [Out] NDS_TIME *nds_time
*  Returns       :
*
*****************************************************************************/
static void ConvertDayAndTimeToNdsTime(USHORT day, ULONG day_time, NDS_TIME *nds_time)
{
    nds_time->mjd = day;
    nds_time->mutc = day_time;
}

#endif

/****************************************************************************
*
*  Function Name : GetEventPropertyReqTime
*  Description   : Get event property request time
*  Parameters    : [In]  EVENT_PROPERTY_REQUEST *req,
*                  [Out] EV_START_AND_END_TIME_STAMP *req_time
*  Returns       : none
*
*****************************************************************************/
void GetEventPropertyReqTime(EVENT_PROPERTY_REQUEST *req,
                             EV_START_AND_END_TIME_STAMP *req_time)
{
    req_time->start_time = ConvertNdsTimeToTimeStamp(&req->start_date_time);
    req_time->end_time = (req_time->start_time + req->window_duration);

    PrintReqTime(req_time);
}


/****************************************************************************
*
*  Function Name : PrintReqTime
*  Description   : Prints request times
*  Parameters    : [In] EV_START_AND_END_TIME_STAMP *req_time
*  Returns       : none
*
*****************************************************************************/
static void PrintReqTime(EV_START_AND_END_TIME_STAMP *req_time)
{
#ifdef CORE_EVENT_PROPERTY_DBG
    NDS_TIME time;

    ConvertTimeStampToNdsTime(req_time->start_time, &time);

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintReqTime", "printing request start time"));
    PrintDateTime(&time);

    ConvertTimeStampToNdsTime(req_time->end_time, &time);

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintReqTime", "printing request end time"));
    PrintDateTime(&time);
#else
    req_time = req_time;
#endif /* CORE_EVENT_PROPERTY_DBG */
}


/****************************************************************************
*
*  Function Name : IsCacheDataEnough
*  Description   : Checks if cache data is enough
*  Parameters    : [In] const SERVICE_REF *service_ref,
*                  [In] EV_START_AND_END_TIME_STAMP *req_time
*  Returns       : BOOLEAN cache_data_enough true/false
*
*****************************************************************************/
#ifdef ENABLE_CACHE_LONGSYNOPSIS

static BOOLEAN IsCacheDataEnough(const SERVICE_REF *service_ref,
                                 EV_START_AND_END_TIME_STAMP *req_time)
{
    TIME_STAMP last_ev_end_time = 0;
    TIME_STAMP first_ev_start_time = 0;
    BOOLEAN cache_data_enough = FALSE;

    last_ev_end_time = GetLastCachedEvEndTime(service_ref);
    first_ev_start_time = GetFirstCachedEvStartTime(service_ref);

    if((0 < last_ev_end_time)&&
       (0 < first_ev_start_time)&&
       (last_ev_end_time >= req_time->end_time)&&
       (first_ev_start_time <= req_time->start_time))
    {
        cache_data_enough = TRUE;
    }

    return cache_data_enough;
}
#endif


#endif /* IP_CMDC_SI_CLIENT */
