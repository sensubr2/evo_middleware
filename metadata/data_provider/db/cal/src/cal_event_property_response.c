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
*  File Name        : cal_event_property_response.c
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : Parses cmdc response for event property request
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "cal_event_property_response_internal.h"

#ifdef IP_CMDC_SI_CLIENT
static CMDC_EV_PROP_RESPONSE_CHAIN f_ev_prop_resp_chain[] = {CAL_EV_PROP_EventId,
                                                             CAL_EV_PROP_EventDuration,
                                                             CAL_EV_PROP_EventStartDateTime,
                                                             CAL_EV_PROP_LongSynopsis,
                                                             NULL};

/****************************************************************************
*
*  Function Name : CAL_CmdcEventPropertyResponseCb
*  Description   : CMDC callback function for event property request
*  Parameters    : [In] CMDC_API_Notify_Response_t *response
*  Returns       : none
*
*****************************************************************************/
void CAL_CmdcEventPropertyResponseCb(CMDC_API_Notify_Response_t *response)
{
    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_CmdcEventPropertyResponseCb", "cmdc callback"));

    PostPayloadToCAL(response, CAL_EV_EVENT_PROP_RESPONSE);
}


/****************************************************************************
*
*  Function Name : ActionEventPropertyResponse
*  Description   : Handler function called by cal tast for event property response
*  Parameters    : [In] void *payload  pointer to CAL_CMDC_RESPONSE_PL
*  Returns       : none
*
*****************************************************************************/
void ActionEventPropertyResponse(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = (CAL_CMDC_RESPONSE_PL*)payload;


    if(OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {
        response_object.response_handle = cmdc_response_payload->response_handle;

        CAL_RESPONSE_EventProperty(&response_object, cal_session);

        CalSession_free(cal_session, cmdc_response_payload);
    }
}

/****************************************************************************
*
*  Function Name : CAL_RESPONSE_EventProperty
*  Description   : Extract and process response
*  Parameters    : [In] CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [In] CAL_SESSION *cal_session
*  Returns       : none
*
*****************************************************************************/
static void CAL_RESPONSE_EventProperty(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                       CAL_SESSION *cal_session)
{
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    /* Clear timer */
    Cal_ClearTimer(&(cal_session->cal_timer_id));

    LockEventPropertySem();

    /* Extract Response */
    ExtractResponse(current_response, cal_session);

    UnlockEventPropertySem();

    /* Pass the responsibility to the next object handler */
    Cal_EventPropertyCallback(cal_session);
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */
}


/****************************************************************************
*
*  Function Name : ExtractResponse
*  Description   : Extract event properties from cmdc response
*  Parameters    : [In] CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [In] CAL_SESSION *cal_session
*  Returns       : none
*
*****************************************************************************/
static void ExtractResponse(CAL_CMDC_RESPONSE_OBJECT *current_response,
                            CAL_SESSION *cal_session)
{
    uint32_t num_result_elems = 1;
    ULONG indx = 0;
    ULONG num_of_services = 0;
    SERVICE_REF service_ref;
    EVENT_PROPERTY_SESSION *ev_prop_session = NULL;
    ULONG app_buff_indx = 0;

    ev_prop_session = GetEventPropSessionFromCalSession(cal_session);

    (void)CMDC_API_Get_PropertyCount(current_response->response_handle,
                                     CMDC_API_PROPERTY_SERVICE_OBJECT,
                                     (uint32_t*)&num_of_services);

    for(indx = 0; (indx < num_of_services)&&(NULL != ev_prop_session); indx++)
    {
        (void)CMDC_API_Get_PropertyObject(current_response->response_handle,
                                          CMDC_API_PROPERTY_SERVICE_OBJECT,
                                          (uint32_t)indx,
                                          &num_result_elems,
                                          &current_response->object_handle);

        ExtractServiceRef(current_response, &service_ref);

        if(TRUE == FindServiceInDestBuffer(&service_ref, ev_prop_session->resp, &app_buff_indx))
        {
            ExtractEventList(&(ev_prop_session->resp->service_list[app_buff_indx]),
                               current_response,
                               &(ev_prop_session->req));
        }

        num_result_elems = 1;
    }
}

/****************************************************************************
*
*  Function Name : ExtractEventList
*  Description   : Extract event list
*  Parameters    : [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [Out] EVENT_PROPERTY_SERVICE *dest
*                  [In]  EVENT_PROPERTY_REQUEST *req
*  Returns       : ULONG num_of_events
*
*****************************************************************************/
static ULONG ExtractEventList(EVENT_PROPERTY_SERVICE *dest,
                              CAL_CMDC_RESPONSE_OBJECT *current_response,
                              EVENT_PROPERTY_REQUEST *req)
{
    ULONG num_of_events = 0;
    ULONG ev_indx = 0;
    ULONG num_of_result_elements = 1;
    CAL_CMDC_RESPONSE_OBJECT subObject;
    ULONG events_copied = 0;
    ONE_EVENT_PROPERTY one_ev_prop;


    (void)CMDC_API_Get_PropertyCount(current_response->object_handle,
                                     CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                     (uint32_t*)&num_of_events);

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractEventList", "num_of_events %u", num_of_events));

    for(ev_indx = 0; (ev_indx < num_of_events)&&(events_copied < req->max_events_per_service); ev_indx++)
    {
        (void)CMDC_API_Get_PropertyObject(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                          (uint32_t)ev_indx,
                                          (uint32_t*)&num_of_result_elements,
                                          &subObject.object_handle); //will hold handle for content object

        if((OK == GetEvPropDataForOneEvent(&one_ev_prop, &subObject))&&
           (OK == CopyPropertiesToAppBuff(&(dest->event_list[events_copied]), &one_ev_prop, req)))
        {
            events_copied++;
        }

        num_of_result_elements = 1;    
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractEventList", "events_copied %u", events_copied));

    return events_copied;
}

/****************************************************************************
*
*  Function Name : CopyPropertiesToAppBuff
*  Description   : Copy properties to application buffer
*  Parameters    : [Out] EVENT_PROPERTY_LIST *dest
*                  [In]  ONE_EVENT_PROPERTY *one_ev_prop
*                  [In]  EVENT_PROPERTY_REQUEST *req)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CopyPropertiesToAppBuff(EVENT_PROPERTY_LIST *dest,
                                      ONE_EVENT_PROPERTY *one_ev_prop,
                                      EVENT_PROPERTY_REQUEST *req)
{
    EV_START_AND_END_TIME_STAMP req_time = {0};
    STATUS ret_status = NOT_OK;

    GetEventPropertyReqTime(req, &req_time);

    if(TRUE == GridEvBoundaryCheck(&req_time, &one_ev_prop->start_date_time, one_ev_prop->duration))
    {
        CopyAllProperties(dest, one_ev_prop);

        ret_status = OK;
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CopyAllProperties
*  Description   : Copy all properties
*  Parameters    : [Out] EVENT_PROPERTY_LIST *dest,
*                  [In]  ONE_EVENT_PROPERTY *one_ev_prop
*  Returns       : none
*
*****************************************************************************/
static void CopyAllProperties(EVENT_PROPERTY_LIST *dest,
                              ONE_EVENT_PROPERTY *one_ev_prop)
{
    ULONG indx = 0;
    EVENT_STRING_PROPERTY *string_prop;
    USHORT length = 0;

    for(indx = 0; indx < dest->num_of_properties; indx++)
    {
        if(EVENT_PROPERTY_LONG_SYNOPSIS == dest->event_property_list[indx].type)
        {
            string_prop = (EVENT_STRING_PROPERTY*)dest->event_property_list[indx].property_val.void_ptr;

            length = string_prop->length;

            CopyStringFromSourceToDestBuffer(one_ev_prop->long_synopsis,
                                             string_prop->data,
                                             (USHORT)one_ev_prop->long_synopsis_length,
                                             &length);

            EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyAllProperties", "Copying long synopsis in to app buffer length %u", length));

            string_prop->length = length;
         }
    }
}

/****************************************************************************
*
*  Function Name : GetEvPropDataForOneEvent
*  Description   : Get event property data for one event
*  Parameters    : [Out] ONE_EVENT_PROPERTY *one_ev_prop,
*                  [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS GetEvPropDataForOneEvent(ONE_EVENT_PROPERTY *one_ev_prop,
                                       CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    CMDC_EV_PROP_RESPONSE_CHAIN *resp_chain = f_ev_prop_resp_chain;
    STATUS ret_status = OK;
    UBYTE indx = 0;

    while((NULL != resp_chain[indx])&&(OK == ret_status))
    {
        ret_status = resp_chain[indx](one_ev_prop, current_response);
        indx++;
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEvPropDataForOneEvent","ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EV_PROP_EventId
*  Description   : Get event id
*  Parameters    : [Out] ONE_EVENT_PROPERTY *one_ev_prop,
*                  [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EV_PROP_EventId(ONE_EVENT_PROPERTY *one_ev_prop,
                                  CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    uint32_t int_prop_data = 0;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                      CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                      (ULONG *)&int_prop_data) ;

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    one_ev_prop->event_id = (USHORT)int_prop_data;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EV_PROP_EventId", "event_id %u ret_status 0x%x", one_ev_prop->event_id, ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EV_PROP_EventDuration
*  Description   : Get event duration
*  Parameters    : [Out] ONE_EVENT_PROPERTY *one_ev_prop,
*                  [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EV_PROP_EventDuration(ONE_EVENT_PROPERTY *one_ev_prop,
                                        CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    uint32_t int_prop_data = 0;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status= NOT_OK;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                      CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                      (ULONG*)&int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        one_ev_prop->duration = (int_prop_data / 1000);

        if(500 <= (int_prop_data % 1000))
        {
            one_ev_prop->duration = (one_ev_prop->duration + 1);
        }
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EV_PROP_EventDuration", "duration %u status 0x%x", one_ev_prop->duration, ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EV_PROP_EventStartDateTime
*  Description   : Get event start date time
*  Parameters    : [Out] ONE_EVENT_PROPERTY *one_ev_prop,
*                  [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EV_PROP_EventStartDateTime(ONE_EVENT_PROPERTY *one_ev_prop,
                                             CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEMTIME_TIMEDATE syst_start_date_time;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status;

    cmdc_api_status = CAL_Get_PropertyTime(current_response->object_handle,
                                           CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                           &syst_start_date_time);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);
    if(OK == ret_status)
    {
        ConvertTimeStampToNdsTime(syst_start_date_time, &one_ev_prop->start_date_time);
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EV_PROP_EventStartDateTime", "ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_EV_PROP_LongSynopsis
*  Description   : Get long synopsis
*  Parameters    : [Out] ONE_EVENT_PROPERTY *one_ev_prop,
*                  [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_EV_PROP_LongSynopsis(ONE_EVENT_PROPERTY *one_ev_prop,
                                       CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status;
    uint32_t num_result_elements = 1;
    SYSTEMSTRING_Handle long_synopsis_handle = SYSTEMSTRING_NULL_HANDLE;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,
                                                     0,
                                                     &num_result_elements,
                                                     &long_synopsis_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);
    if(OK == ret_status)
    {
        (void)memset((void*)one_ev_prop->long_synopsis, 0, sizeof(one_ev_prop->long_synopsis));

        EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EV_PROP_LongSynopsis", "Extracting long synopsis"));

        (void)Cal_SystemStringGetBytesPrefEncoding(long_synopsis_handle,
                                                   one_ev_prop->long_synopsis,
                                                   sizeof(one_ev_prop->long_synopsis),
                                                   &one_ev_prop->long_synopsis_length);
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_EV_PROP_LongSynopsis", "ret_status 0x%x", ret_status));

    return ret_status;
}


/****************************************************************************
*
*  Function Name : FindServiceInDestBuffer
*  Description   : It will find service slot in application given buffer
*  Parameters    : [In]  const SERVICE_REF *service_ref
*                  [In]  EVENT_PROPERTY_RESPONSE *resp,
*                  [Out] ULONG *dest_indx)
*  Returns       : BOOLEAN service_found  TRUE/FALSE
*
*****************************************************************************/
static BOOLEAN FindServiceInDestBuffer(const SERVICE_REF *service_ref,
                                       EVENT_PROPERTY_RESPONSE *resp,
                                       ULONG *dest_indx)
{
    ULONG indx = 0;
    BOOLEAN service_found = FALSE;

    for(indx = 0; indx < resp->num_of_services; indx++)
    {
        if(TRUE == MatchServiceRef(service_ref, &(resp->service_list[indx].service_ref)))
        {
            service_found = TRUE;
            *dest_indx = indx;
            break;
        }
    }

    return service_found;
}


/****************************************************************************
*
*  Function Name : ActionEventPropertyTimeout
*  Description   : Handler function called by cal task, on event property
*                  timer expiration
*  Parameters    : [In] void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionEventPropertyTimeout(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    EV_PL_TIMER_TIMEOUT *timeout_pld = payload;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEventPropertyTimeout", "TimerId %u", timeout_pld->TimerId));

    (void)GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session);

    if(NULL != cal_session)
    {
        Cal_EventPropertyCallback(cal_session);

        /* Free cal session and associated cmdc handles */
        CalSession_free(cal_session, NULL);
    }
}

#endif /* IP_CMDC_SI_CLIENT */
