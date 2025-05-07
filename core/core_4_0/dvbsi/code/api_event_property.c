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
*  File Name        : api_event_property.c
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : Gets event properties from CORE, from CORE cache if available, else
*                     passes the request to CMDC server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "api_event_property_internal.h"


/************************* Session Management Functions *********************/
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
/****************************************************************************
*
*  Function Name : CreateAsyncEventPropertySemaphore
*  Description   : Creates semaphore
*  Returns       : none
*
*****************************************************************************/
void CreateAsyncEventPropertySemaphore(void)
{
    f_event_property_sem = OSSemCreate(1);
}


/****************************************************************************
*
*  Function Name:  LockEventPropertySem
*  Description   : Pend on semaphore
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void LockEventPropertySem(void)
{
    UBYTE err;

    OSSemPend(f_event_property_sem, 0, &err);
}


/****************************************************************************
*
*  Function Name:  UnlockEventPropertySem
*  Description   : Post semaphore
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void UnlockEventPropertySem(void)
{
    OSSemPost(f_event_property_sem);
}


/****************************************************************************
*
*  Function Name:  InitEventPropertySessionObj
*  Description   : Initialise session objects
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void InitEventPropertySessionObj(void)
{
    ULONG indx = 0;

    LockEventPropertySem();

    for(indx = 0; indx < MAX_EVENT_PROPERTY_SESSIONS; indx++)
    {
        f_session_obj[indx].in_use = FALSE;

        (void)memset(&f_session_obj[indx].req, 0, sizeof(f_session_obj[indx].req));

        f_session_obj[indx].resp = NULL;

        f_session_obj[indx].session_id = 0;
    }

    UnlockEventPropertySem();
}


/****************************************************************************
*
*  Function Name:  FindFreeSession
*  Description   : Find free session
*  Parameters    : none
*  Returns       : EVENT_PROPERTY_SESSION *  Free session/null
*
*****************************************************************************/
static EVENT_PROPERTY_SESSION *FindFreeSession(void)
{
    ULONG indx = 0;
    EVENT_PROPERTY_SESSION *session = NULL;

    for(indx = 0; indx < MAX_EVENT_PROPERTY_SESSIONS; indx++)
    {
        if(FALSE == f_session_obj[indx].in_use)
        {
            f_session_obj[indx].in_use = TRUE;
            session = &f_session_obj[indx];

            break;
        }
    }

    return session;
}


/****************************************************************************
*
*  Function Name : RequestEventPropertySession
*  Description   : Get event property session
*  Parameters    : [In] const EVENT_PROPERTY_REQUEST *req,
*                  [In] EVENT_PROPERTY_RESPONSE *resp)
*  Returns       : ULONG session_id
*
*****************************************************************************/
static ULONG RequestEventPropertySession(const EVENT_PROPERTY_REQUEST *req, EVENT_PROPERTY_RESPONSE *resp)
{
    EVENT_PROPERTY_SESSION *session = NULL;
    USHORT session_id = 0;

    session = FindFreeSession();

    if(NULL != session)
    {
        (void)memcpy(&session->req, req, sizeof(session->req));

        session->resp = resp;

        session_id = (USHORT)GetUniqueReqId();

        session->session_id = session_id;
    }

    return session_id;
}


/****************************************************************************
*
*  Function Name : DestroyEventPropertySession
*  Description   : Destroy event property session
*  Parameters    : [In] session_id
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS DestroyEventPropertySession(ULONG session_id)
{
    EVENT_PROPERTY_SESSION *session = NULL;
    STATUS ret_status = NOT_OK;

    LockEventPropertySem();

    session = GetEventPropertySessionBySessionId(session_id);

    if(session != NULL)
    {
        session->in_use = FALSE;
        session->resp = NULL;
        session->session_id = 0;

        (void)memset((void*)&session->req, 0, sizeof(session->req));

        ret_status = OK;
    }

    UnlockEventPropertySem();

    return ret_status;
}


/****************************************************************************
*
*  Function Name : GetEventPropertySessionBySessionId
*  Description   : Get event property session by session id
*  Parameters    : [In] ULONG session_id
*  Returns       : EVENT_PROPERTY_SESSION*  session entry
*
*****************************************************************************/
EVENT_PROPERTY_SESSION* GetEventPropertySessionBySessionId(ULONG session_id)
{
    ULONG indx = 0;
    EVENT_PROPERTY_SESSION *ret_session = NULL;

    for(indx = 0; indx < MAX_EVENT_PROPERTY_SESSIONS; indx++)
    {
        if(session_id == f_session_obj[indx].session_id)
        {
            ret_session = &f_session_obj[indx];
            break;
        }
    }

    return ret_session;
}


/****************************************************************************
*
*  Function Name : GetEventPropertyReqParams
*  Description   : Get event property request parameters
*  Parameters    : [In] ULONG session_id
*  Returns       : EVENT_PROPERTY_REQUEST *  request parameters
*
*****************************************************************************/
EVENT_PROPERTY_REQUEST *GetEventPropertyReqParams(ULONG session_id)
{
    EVENT_PROPERTY_SESSION *session = NULL;
    EVENT_PROPERTY_REQUEST *req_params = NULL;

    session = GetEventPropertySessionBySessionId(session_id);

    if(NULL != session)
    {
        req_params = &session->req;
    }

    return req_params;
}


/****************************************************************************
*
*  Function Name : GetEventPropertyCallbackFunction
*  Description   : Get event property callback function
*  Parameters    : [In] ULONG session_id
*  Returns       : EventPropertyCallback
*
*****************************************************************************/
static EventPropertyCallback GetEventPropertyCallbackFunction(ULONG session_id)
{
    EVENT_PROPERTY_REQUEST *req_params = NULL;
    EventPropertyCallback callback = NULL;

    req_params = GetEventPropertyReqParams(session_id);

    if(NULL != req_params)
    {
        callback = req_params->callback;
    }

    return callback;
}


/****************************************************************************
*
*  Function Name:  GetUniqueReqId
*  Description   : Get unique identifier for event property session
*  Parameters    : none
*  Returns       : ULONG unique_req_id
*
*****************************************************************************/
static ULONG GetUniqueReqId(void)
{
    static ULONG unique_req_id = 0;

    unique_req_id++;

    if(unique_req_id > MAX_REQ_IDENTIFIER_VALUE)
    {
        unique_req_id = 1;
    }

    return unique_req_id;
}


/****************************************************************************
*
*  Function Name:  Cal_InitEventProperty
*  Description   : Initialise session object pool and register object handlers
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_InitEventProperty(void)
{
    /* Initialize sessions */
    InitEventPropertySessionObj();

    /* Register Handlers */
    RegisterObjectHandlers();
}


/****************************************************************************
*
*  Function Name : RegisterObjectHandlers
*  Description   : Register various handlers, the design pattern used here is
*                  Chain of Responsibility Behavioural Pattern, in order to
*                  share the responsibility between different objects (cal, dvb,
*                  and the aggregator) we need to register different function
*                  handlers.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void RegisterObjectHandlers(void)
{
    RegisterCalHandler();

    RegisterDvbHandler();

    RegisterAggregator();
}


/****************************************************************************
*
*  Function Name : RegisterCalHandler
*  Description   : Register cal handler
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void RegisterCalHandler(void)
{
    f_EventPropertyHandler[0] = (EventPropertyHandler)CalHandler;
}


/****************************************************************************
*
*  Function Name:  RegisterDvbHandler
*  Description   : Register DVB handler
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void RegisterDvbHandler(void)
{
    f_EventPropertyHandler[1] = (EventPropertyHandler)DvbHandler;
}


/****************************************************************************
*
*  Function Name:  RegisterAggregator
*  Description   : Register Aggregator
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void RegisterAggregator(void)
{
    f_EventPropertyHandler[2] = (EventPropertyHandler)Aggregator;
}


/****************************************************************************
*
*  Function Name : CalHandler
*  Description   : Cal handler
*  Parameters    : [In] ULONG session_id,
*                  [In] UBYTE next_handler_indx,
*                  [In] EventPropertyHandler callback)
*  Returns       : none
*
*****************************************************************************/
static void CalHandler(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback)
{
    STATUS ret_status = NOT_OK;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalHandler", "Cal request"));

#ifdef IP_CMDC_SI_CLIENT
    ret_status = Cal_SendEventPropertyRequest(session_id, next_handler_indx, callback);
#endif /* IP_CMDC_SI_CLIENT */

    if(OK != ret_status)
    {
        /* Pass the responsibility to the next level */
/*lint -e611*/
        callback(session_id, next_handler_indx, (void*)callback);
/*lint +e611*/
    }
}


/****************************************************************************
*
*  Function Name : DvbHandler
*  Description   : DVB handler
*  Parameters    : [In] ULONG session_id,
*                  [In] UBYTE next_handler_indx,
*                  [In] EventPropertyHandler callback)
*  Returns       : none
*
*****************************************************************************/
static void DvbHandler(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback)
{
    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DvbHandler", "Dvb request"));

    Dvb_SendEventPropertyRequest(session_id, next_handler_indx, callback);
}


/****************************************************************************
*
*  Function Name : Dvb_SendEventPropertyRequest
*  Description   : Send request to DVB module
*  Parameters    : [In] ULONG session_id,
*                  [In] UBYTE next_handler_indx,
*                  [In] EventPropertyHandler callback)
*  Returns       : none
*
*****************************************************************************/
void Dvb_SendEventPropertyRequest(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback)
{
    EVENT_PROPERTY_SESSION *session = NULL;
    ULONG indx = 0;

    next_handler_indx = next_handler_indx;

    session = GetEventPropertySessionBySessionId(session_id);

    if(NULL != session)
    {
        for(indx = 0; indx < session->resp->num_of_services; indx++)
        {
#ifdef IP_CMDC_SI_CLIENT
            if(OK != IsServiceAvailableInCAL(&session->resp->service_list[indx].service_ref))
#endif /* IP_CMDC_SI_CLIENT */
            {
                session->resp->service_list[indx].num_of_events = 0;
            }
        }
    }

    /* Currently there is no support from DVB, passing responsibility to the next chain */
/*lint -e611*/
    callback(session_id, next_handler_indx, (void*)callback);
/*lint +e611*/
}


/****************************************************************************
*
*  Function Name : Aggregator
*  Description   : Aggregates the responses, does app callback
*  Parameters    : [In] ULONG session_id,
*                  [In] UBYTE next_handler_indx,
*                  [In] EventPropertyHandler callback)
*  Returns       : none
*
*****************************************************************************/
static void Aggregator(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback)
{
    EventPropertyCallback app_callback = NULL;

    next_handler_indx = next_handler_indx;
    callback = callback;

    LockEventPropertySem();

    app_callback = GetEventPropertyCallbackFunction(session_id);

    if(NULL != app_callback)
    {
        EVENT_PROP_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "Aggregator",
                        "Do application callback request_handle %u", session_id));

        /* Do application callback */
        app_callback(OK, session_id);
    }

    UnlockEventPropertySem();

    DestroyEventPropertySession(session_id);
}


/****************************************************************************
*
*  Function Name : CallEventPropertyHandler
*  Description   : Calls event property handler registered
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void EventPropertyHandlerCB(ULONG session_id,
                                UBYTE next_handler_indx,
                                EventPropertyHandler callback)
{
    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EventPropertyHandlerCB",
                    "session_id %u next_handler_indx %u",
                    session_id,
                    next_handler_indx));

/*lint -e611*/
    f_EventPropertyHandler[next_handler_indx](session_id, (next_handler_indx + 1), (void*)callback);
/*lint +e611*/
}


/****************************************************************************
*
*  Function Name : ValidateParamters
*  Description   : Validates request parameters
*  Parameters    : [In]  const EVENT_PROPERTY_REQUEST *request,
*                  [In]  EVENT_PROPERTY_RESPONSE *response,
*                  [In] ULONG *request_handle
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS ValidateParamters(const EVENT_PROPERTY_REQUEST *request,
                                EVENT_PROPERTY_RESPONSE *response,
                                ULONG *request_handle)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if((NULL != request)&&
       (NULL != request->callback)&&
       (NULL != request->property_list)&&
       (0 != request->start_date_time.mjd)&&
       (0 != request->window_duration)&&
       (NULL != response)&&
       (0 != response->num_of_services)&&
       (NULL != request_handle))
    {
        ret_status = OK;
    }

    return ret_status;
}
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */


/************************* CORE Engine APIs ********************************/

/****************************************************************************
*
*  Function Name : APIRequestEventProperty
*  Description   : API is called to request CORE for event property
*  Parameters    : [In]  const EVENT_PROPERTY_REQUEST *request,
*                  [In]  EVENT_PROPERTY_RESPONSE *response,
*                  [Out] ULONG *request_handle
*  Returns       : STATUS
*
*****************************************************************************/
STATUS APIRequestEventProperty(const EVENT_PROPERTY_REQUEST *request,
                               EVENT_PROPERTY_RESPONSE *response,
                               ULONG *request_handle)
{
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    STATUS ret_status = ILLEGAL_PARAMETER;
    ULONG session_id = 0;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRequestEventProperty", "Entry"));

    if(OK == ValidateParamters(request, response, request_handle))
    {
        session_id = RequestEventPropertySession(request, response);

        if(0 != session_id)
        {
            EventPropertyHandlerCB(session_id, 0, (EventPropertyHandler)EventPropertyHandlerCB);

            /* The request is taken by CORE, now the API can be returned with
               STATUS_ASYNCHRONOUS as return status, once the reponse is ready
               CORE will do an application callback */

            *request_handle = session_id;
            ret_status = STATUS_ASYNCHRONOUS;
        }
    }

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRequestEventProperty", "Exit ret_status 0x%x", ret_status));

    return ret_status;
#else
    return ILLEGAL_FEATURE;
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */
}

/****************************************************************************
*
*  Function Name : APICancelEventPropertyRequest
*  Description   : Cancels event property request
*  Parameters    : [In] ULONG request_handle
*  Returns       : STATUS
*
*****************************************************************************/
STATUS APICancelEventPropertyRequest(ULONG request_handle)
{
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APICancelEventPropertyRequest",
                    "request_handle %u",
                    request_handle));

    return DestroyEventPropertySession(request_handle);
#else
    return ILLEGAL_FEATURE;
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */
}


#ifdef EVENT_PROPERTY_TEST_SUIT
#define NUMBER_OF_EVENTS 2
#define NUMBER_OF_SERVICES 1
#define LONG_SYN_LEN (1023)

static EVENT_PROPERTY_REQUEST request = {0};
static EVENT_PROPERTY_RESPONSE response = {0};
static EVENT_PROPERTY_TYPE property_list[1] = {EVENT_PROPERTY_LONG_SYNOPSIS};
static EVENT_PROPERTY_SERVICE service_list[NUMBER_OF_SERVICES] = {0};
static EVENT_PROPERTY_LIST event_list[NUMBER_OF_SERVICES][NUMBER_OF_EVENTS] = {0};
static EVENT_PROPERTY event_property_list[NUMBER_OF_SERVICES][NUMBER_OF_EVENTS] = {0};
static UBYTE long_synopsis[NUMBER_OF_SERVICES][NUMBER_OF_EVENTS][LONG_SYN_LEN] = {0};
static EVENT_STRING_PROPERTY string_prop[NUMBER_OF_SERVICES][NUMBER_OF_EVENTS] = {0};

static SERVICE_REF service_ref[NUMBER_OF_SERVICES] = {0x259, 0x22, 0xa033};

static ULONG request_handle = 0;

static void Init(void);
static void SetRequestParams(void);
static void SetResponseBuffer(void);
static void SetServiceListBuffer(void);
static void SetEventPropertyList(void);
static void EventPropertyTestCallback(STATUS request_status, ULONG request_handle);


/* Call this function on a key press */
void EventPropertyTestSuit_1(void)
{
    STATUS status = NOT_OK;

    Init();

    SetRequestParams();
    SetResponseBuffer();

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EventPropertyTestSuit_1",
                    "Calling APIRequestEventProperty"));

    status = APIRequestEventProperty(&request, &response, &request_handle);

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EventPropertyTestSuit_1",
                    "status of APIRequestEventProperty 0x%x request_handle %u",
                    status,
                    request_handle));
}


void EventPropertyTestSuit_2(void)
{
    STATUS status = NOT_OK;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EventPropertyTestSuit_2",
                    "calling APICancelEventPropertyRequest"));

    status = APICancelEventPropertyRequest(request_handle);

    EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EventPropertyTestSuit_2",
                    "status 0x%x", status));

}


static void Init(void)
{
    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    memset(&service_list, 0, sizeof(service_list));
    memset(&event_list, 0, sizeof(event_list));
    memset(&event_property_list, 0, sizeof(event_property_list));
    memset(&long_synopsis, 0, sizeof(long_synopsis));
    memset(&string_prop, 0, sizeof(string_prop));
}

static void SetRequestParams(void)
{
    GetUtcNdsCurrentTime(&request.start_date_time);
    AddSecondsToNdsTime(&request.start_date_time, (8 * 60 *60));

    request.window_duration = (2 * 60 * 60);
    request.num_of_services = NUMBER_OF_SERVICES;
    request.max_events_per_service = NUMBER_OF_EVENTS;
    request.property_list = &property_list[0];
    request.num_of_properties = 1;
    request.callback = EventPropertyTestCallback;
}


static void SetResponseBuffer(void)
{
    SetServiceListBuffer();

    SetEventPropertyList();
}


static void SetServiceListBuffer(void)
{
    response.num_of_services = NUMBER_OF_SERVICES;
    response.service_list = &service_list[0];
}


static void SetEventPropertyList(void)
{
    ULONG serv_indx = 0;
    ULONG ev_indx = 0;
    EVENT_STRING_PROPERTY *P_string_prop = NULL;

    for(serv_indx = 0; serv_indx < response.num_of_services; serv_indx++)
    {
        memcpy(&response.service_list[serv_indx].service_ref, &service_ref[serv_indx], sizeof(SERVICE_REF));

        response.service_list[serv_indx].num_of_events = NUMBER_OF_EVENTS;
        response.service_list[serv_indx].event_list = &event_list[serv_indx][0];

        for(ev_indx = 0; ev_indx < response.service_list[serv_indx].num_of_events; ev_indx++)
        {
            response.service_list[serv_indx].event_list[ev_indx].num_of_properties = 1;
            response.service_list[serv_indx].event_list[ev_indx].event_property_list = &event_property_list[serv_indx][ev_indx];

            response.service_list[serv_indx].event_list[ev_indx].event_property_list[0].type = EVENT_PROPERTY_LONG_SYNOPSIS;
            response.service_list[serv_indx].event_list[ev_indx].event_property_list[0].property_val.void_ptr = \
                (void*)&string_prop[serv_indx][ev_indx];

            P_string_prop = (EVENT_STRING_PROPERTY*)response.service_list[serv_indx].event_list[ev_indx].event_property_list[0].property_val.void_ptr;

            P_string_prop->data= &long_synopsis[serv_indx][ev_indx][0];
            P_string_prop->length = LONG_SYN_LEN;

            EVENT_PROP_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "SetEventPropertyList",
                            "void_ptr 0x%x data 0x%x",
                            response.service_list[serv_indx].event_list[ev_indx].event_property_list[0].property_val.void_ptr,
                            string_prop[serv_indx][ev_indx].data));
        }
    }
}


static void EventPropertyTestCallback(STATUS request_status, ULONG request_handle)
{
    ULONG serv_indx = 0;
    ULONG ev_indx = 0;
    EVENT_STRING_PROPERTY *string_prop;

    EVENT_PROP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "EventPropertyTestCallback",
                    "request_status 0x%x request_handle %u",
                    request_status, request_handle));

    for(serv_indx = 0; serv_indx < response.num_of_services; serv_indx++)
    {
        for(ev_indx = 0; ev_indx < response.service_list[serv_indx].num_of_events; ev_indx++)
        {
            string_prop = response.service_list[serv_indx].event_list[ev_indx].event_property_list[0].property_val.void_ptr;

            printf("\nlong synopsis[%u] %s\n", ev_indx, string_prop->data);
        }
    }

}

#endif /* EVENT_PROPERTY_TEST_SUIT */
