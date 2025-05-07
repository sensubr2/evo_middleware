/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic
*  Task/Module Name    : SYSTEM
*  File Name           : hwei_bo.c
*  Author              : Madhusudan N.
*  Originated          :
*
*  Description         : Implementation of the module that handles all
*                        interactions between the STB & the Huawei Backoffice
*                        server For Eg. Authorization Control Server (ACS).
*                        This just provides the interface between VCAL and HTTP Requestor
*                        and all the operations here will be handled in Util task context
*                        so any memory allocations required must be done in the caller's context
*                        and also be released by the same caller .
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "apirtc.h"

/* Intramodule includes */
#include "hwei_bo.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "httpreq.h"
#include "execreq.h"
#include "rtc.h"
#include "ofs.h"

#define HEARTBEAT_RETRY_COUNT (2)
#define MAX_HEARTBEAT_URL_LENGTH (1024)
#define APPROX_DATA_PAD_LENGTH (60)

typedef enum acs_heartbeat_state
{
    ACS_HEARTBEAT_STATE_INIT = 1,  /* ACS is initialised and ready to send heart-beats */
    ACS_HEARTBEAT_STATE_PLAYOUT_STARTED_SENT, /* Start-playout heart-beat is sent and waiting for response */
    ACS_HEARTBEAT_STATE_FAILED_TO_START_PLAYOUT_SENT, /* Failed - to start playback heart-beat sent and waiting for response */
    ACS_HEARTBEAT_STATE_PLAYOUT_STOP_SENT, /* Playout stopped heart-beat sent and waiting for response */
    ACS_HEARTBEAT_STATE_PROGRESS /* Playback is going on and Normal heart-beats are being sent */
}ACS_HEARTBEAT_STATE;

typedef struct _acs_session_params
{
    ULONG last_heartbeat_req_handle; /* Request handle storing the last heart-beat req handle */
    UBYTE stored_heart_beat_cookie[MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH]; /* Stores the heart-beat cookie header */
    TAG heartbeat_alarm_id; /* Stores the Alarm Id */
    UBYTE stored_heartbeat_url[MAX_HEARTBEAT_URL_LENGTH]; /* Stores the HTTP URL for sending the heart beat */
    ULONG stored_heartbeat_interval_in_ms; /* heart-beat interval in milliseconds */
    HEARTBEAT_STATUS_CB heartbeat_status_cb; /*client callback function to notify heart-beat status  */
    ACS_HEARTBEAT_STATE hb_state; /* stores the current heart-beat state*/
    void *run_heart_beat_daemon_tag; /* stores the client tag which is passed in the client callback that is registered */
    ULONG set_cookie_header_value_length;/* Length of the cookie header field */
}ACS_SESSION_PARAMS;

/*
    CAUTION - Do not modify the enum values, because they
             directly refer to values in the Huawei spec
 */
typedef enum _heartbeat_type
{
    ACS_HEARTBEAT_TYPE_START_PLAYOUT = 1,  /* Playout has started successfully */
    ACS_HEARTBEAT_TYPE_NORMAL = 4,   /* (Internal) Normal heart-beat */
    ACS_HEARTBEAT_TYPE_ERROR_IN_START_OF_PLAYOUT = 3, /* There was an error in starting the playout  */
    ACS_HEARTBEAT_TYPE_END = 2 /* Playout has successfully ended */
}HEARTBEAT_TYPE;

typedef struct _acs_init_info
{
    ACS_INIT_CB acs_initialization_status_cb; /* initialization status callback registered by the client */
    void *acs_init_tag; /* vcal session object to be returned in the callback used by VCAL to identify the session */
    BOOLEAN acs_initialized; /* ACS initialization status is common for all clients */
}ACS_INIT_INFO;

typedef struct _acs_info
{
    ACS_INIT_INFO init_info; /* Information regarding Initialization which shouls
                                common even if multiple clients start using this module */
    ACS_SESSION_PARAMS session_params; /* Session information , currently only one client is supported
                                         This has to be extended to support multiple clients */
}ACS_INFO;

typedef struct _run_heartbeat_daemon_execcontext_params
{
    ACS_START_HEARTBEAT_TYPE hb_type;
    HEARTBEAT_REASON reason;
}RUN_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS;

typedef struct _stop_heartbeat_daemon_execcontext_params
{
    HEARTBEAT_REASON reason;
}STOP_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS;

/*This structure will contain all the info required for ACS module */
static ACS_INFO f_acs_info;

static void AcsHttpRequestorCallback(ULONG event, void *payload, UBYTE payload_size);
static void HeartbeatAlarmCallback(void *alarm_id);
static STATUS AcsSendHeartbeats(HEARTBEAT_TYPE hb_type, HEARTBEAT_REASON reason);
static void ResetSessionParams(void);

/*******************************************************************************
*
*  Function Name : RunHeartbeatDaemonExecContextCB
*  Description   : starts running the heart-beat daemon
*
*
*  Parameters    : Input : func_params - pointer to RUN_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS
*                                        session_id_cookie - JSESSIONID to be included in HTTP Cookie header
*                                        heartbeat_url - http url to which heart-beat is sent
*                                        heartbeat_interval_in_ms - heart-beat interval
*                                        hb_type - type of heart-beat to be sent
*                                        reason - reason of heart-beat
*                                        status_cb - status callback function
*                                        tag - pointer to vcal session data NDS_VCAL_SESSION
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*
******************************************************************************/
static STATUS RunHeartbeatDaemonExecContextCB(void *func_params)
{
    STATUS status = NOT_OK;
    HEARTBEAT_TYPE generic_hb_type = (HEARTBEAT_TYPE)0;
    ACS_HEARTBEAT_STATE next_state = ACS_HEARTBEAT_STATE_INIT;
    RUN_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS *exec_params = (RUN_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS *)func_params;

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "RunHeartbeatDaemonExecContextCB",
             "Entered "));


    if(exec_params)
    {
        /* Convert ACS heart beat type to Generic heart-beat(internal) type here */
        if(ACS_START_HEARTBEAT_TYPE_PLAYOUT_STARTED == exec_params->hb_type)
        {
            generic_hb_type = ACS_HEARTBEAT_TYPE_START_PLAYOUT;
            next_state = ACS_HEARTBEAT_STATE_PLAYOUT_STARTED_SENT;
        }

        if(ACS_START_HEARTBEAT_TYPE_ERROR == exec_params->hb_type)
        {
            generic_hb_type = ACS_HEARTBEAT_TYPE_ERROR_IN_START_OF_PLAYOUT;
            next_state = ACS_HEARTBEAT_STATE_FAILED_TO_START_PLAYOUT_SENT;
        }

        /* Send the heart-beats of requested type and reason */
        status = AcsSendHeartbeats(generic_hb_type, exec_params->reason);

        if((status != OK) && (status != STATUS_ASYNCHRONOUS))
        {
            /* Nothing can be done here */
        }
        else
        {
            /* If successfully sent the heart-beats change the state here */
            f_acs_info.session_params.hb_state = next_state;
        }
    }


    return status;
}

/*******************************************************************************
*
*  Function Name : AcsSendHeartbeats
*  Description   : Sends an Heart-beat of specified type and reason by sending a
*                  request to HTTPRequestor
*
*  Parameters    : Input : hb_type : Type of heart-beat to be sent.
*                          reason :  Reason of heart-beat valid only for hb_type 2 or 3
*
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*                  ILLEGAL_PARAMETER - Illegal parameter passed
******************************************************************************/

static STATUS AcsSendHeartbeats(HEARTBEAT_TYPE hb_type, HEARTBEAT_REASON reason)
{

    HTTP_REQ_HEADER_FIELD cookie_header_to_set = {0};
    HTTP_REQ_HEADER_FIELD cookie_header_to_get = {0};
    STATUS status = NOT_OK;
    HTTP_REQUESTOR_SEND_REQ_PARAMS req_params;
    UBYTE set_entry[8] = {0};
    UBYTE get_entry[12] = {0};
    UBYTE temp_url[MAX_HEARTBEAT_URL_LENGTH] = {0};

    /* Initialize req_params */
    memset((void *)&req_params, 0 , sizeof(req_params));

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "AcsSendHeartbeats",
             "Entered heart_beat type = %d reason = %d",hb_type,reason));

    /* Set up the Cookie Header here which has to be sent in the HTTP heart-beat  */
    /* Set up the header -entry here */
    strcpy((char *)set_entry, COOKIE);
    cookie_header_to_set.entry = set_entry;
    cookie_header_to_set.entry_length = strlen((char *)(set_entry));

    /* Set up the header value here(i.e the stored heartbeat cookie ) */
    cookie_header_to_set.value = f_acs_info.session_params.stored_heart_beat_cookie;
    f_acs_info.session_params.set_cookie_header_value_length = strlen((char *)f_acs_info.session_params.stored_heart_beat_cookie);
    cookie_header_to_set.value_length = &f_acs_info.session_params.set_cookie_header_value_length;

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "AcsSendHeartbeats",
             "Set Cookie Entry length = %d", cookie_header_to_set.entry_length));



    /* Set the details for which header we want the response for
        Note: We won't allocate memory for receiving the response here
        so the same should be done by HTTP_Requestor */

    strcpy((char *)get_entry, SET_COOKIE);
    cookie_header_to_get.entry = &get_entry[0];
    cookie_header_to_get.entry_length = strlen((char *)get_entry);

    ACS_MSG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "AcsSendHeartbeats",
            "HB URL = %s", (char *)f_acs_info.session_params.stored_heartbeat_url));

    /* Here we append the type and errornum(if heart-beat type is Error) or endnum(IF heart-beat type is end)
       to the heart-beat URL
       For more details Refer doc. HUAWEI_NDS_IF2_20100816.doc Section 3.7 */
    switch(hb_type)
    {
        case ACS_HEARTBEAT_TYPE_NORMAL:
        case ACS_HEARTBEAT_TYPE_START_PLAYOUT:
            (void)sprintf((char *)temp_url, "%s&type=%d", f_acs_info.session_params.stored_heartbeat_url, hb_type);
            break;
        case ACS_HEARTBEAT_TYPE_ERROR_IN_START_OF_PLAYOUT:
            (void)sprintf((char *)temp_url, "%s&type=%d&errornum=%d", f_acs_info.session_params.stored_heartbeat_url, ACS_HEARTBEAT_TYPE_ERROR_IN_START_OF_PLAYOUT, reason);
            break;
        case ACS_HEARTBEAT_TYPE_END:
            (void)sprintf((char *)temp_url, "%s&type=%d&endnum=%d", f_acs_info.session_params.stored_heartbeat_url, ACS_HEARTBEAT_TYPE_END, reason);
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }
    if(ILLEGAL_PARAMETER == status)
    {
        ACS_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ACS_RunHeartbeatDaemon",
                "ERROR !!! HTTP Request Error Status = %d", status));

    }
    else
    {
        status = OK;

        if((ACS_HEARTBEAT_TYPE_START_PLAYOUT == hb_type) ||
            (ACS_HEARTBEAT_TYPE_NORMAL == hb_type))
        {
            /* We set the alarm only if its start-playout or normal heart-beat */
            f_acs_info.session_params.heartbeat_alarm_id = SetAlarm(((f_acs_info.session_params.stored_heartbeat_interval_in_ms + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS),
                                                           HeartbeatAlarmCallback);

            if(NULL == f_acs_info.session_params.heartbeat_alarm_id)
            {
                ACS_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AcsSendHeartbeats",
                        "ERROR !!! failed to set alarm "));

                status = NOT_OK;
            }
        }
        if(OK == status)
        {
            /* Set up all the request parameters to request HTTP Requestor */

            req_params.req_handle = &f_acs_info.session_params.last_heartbeat_req_handle;
            req_params.http_url = temp_url;
            req_params.timeout_in_ms = (f_acs_info.session_params.stored_heartbeat_interval_in_ms / 2);
            req_params.to_set = &cookie_header_to_set;
            req_params.num_of_header_fields_to_set = 1;
            req_params.to_get = &cookie_header_to_get;
            req_params.num_of_header_fields_to_get = 1;
            req_params.retries = HEARTBEAT_RETRY_COUNT;
            req_params.callback = AcsHttpRequestorCallback;

            /* request HTTP Requestor to send the HTTP GET request */
            status = HTTPREQUESTOR_SendRequest(&req_params);
        }
    }

    return status;
}


/*******************************************************************************
*
*  Function Name : StopHeartbeatDaemonExecContextCB
*  Description   : Stops the heart-beat daemon if it still running by sending a stop playback heart-beat
*
*  Parameters    : Input : func_params - pointer to STOP_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*                  ILLEGAL_PARAMETER - Illegal parameter passed
******************************************************************************/

static STATUS StopHeartbeatDaemonExecContextCB(void *func_params)
{
    STATUS status = NOT_OK;
    STOP_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS *exec_params = (STOP_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS *)func_params;

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "StopHeartbeatDaemonExecContextCB",
             "Entered"));


    if(NULL != exec_params)
    {
        /* Check whether the ACS is in a valid state to send Stop heart-beat */
        if((ACS_HEARTBEAT_STATE_PROGRESS == f_acs_info.session_params.hb_state) ||
           (ACS_HEARTBEAT_STATE_PLAYOUT_STARTED_SENT == f_acs_info.session_params.hb_state))
        {
            /* Send the last heart-beat here */
            status = AcsSendHeartbeats(ACS_HEARTBEAT_TYPE_END, exec_params->reason);

            /* If we fail to send the heart -beats we reset the acs info here */
            if((status != OK) && (status != STATUS_ASYNCHRONOUS))
            {
                ACS_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ACS_StopHeartbeatDaemon",
                            "ERROR !!! AcsSendHeartbeats failed Status = %d ", status));

                memset((void *)&f_acs_info.session_params, 0, sizeof(f_acs_info.session_params));
                /* Move the state to INIT so that for Next VOD session Heart-beats can be sent
                   without initializing ACS again */
                f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_INIT;

            }
            else
            {
                f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_PLAYOUT_STOP_SENT;
            }
        }

        /* Cancel the alarm that was set for Normal Heart-beats if any  */
        if(0 != f_acs_info.session_params.heartbeat_alarm_id)
        {
            CancelAlarm(f_acs_info.session_params.heartbeat_alarm_id);
        }
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : AcsHttpRequestorCallback
*  Description   : Callback registered with HTTPRequestor to handle all the events
*
*
*  Parameters    : Input : event - HTTPRequestor event.
*                          payload - event payload
*                          payload_size - size of payload
*  Changes       :
*  Returns       :
******************************************************************************/
static void AcsHttpRequestorCallback(ULONG event, void *payload, UBYTE payload_size)
{
    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "AcsHttpRequestorCallback",
             "received event = %d ",event));

    payload_size = payload_size;

    if(NULL != payload)
    {
        switch(event)
        {
            case HTTP_REQUESTOR_EV_INIT_STATUS:
            {
                 PL_ACS_INIT_STATUS init_status;
                 BOOLEAN valid_status = TRUE;

                 /* Convert the HTTP Requestr INIT status to ACS init status and notify client */
                 switch(((HTTP_REQUESTOR_PL_INIT_STATUS *)payload)->status)
                 {
                     case HTTP_REQ_INIT_STATUS_NOT_OK:
                          init_status.status = ACS_INIT_STATUS_NOT_OK;
                          break;
                     case HTTP_REQ_INIT_STATUS_OK_LINK_UP:/* Init success change the state */
                          f_acs_info.init_info.acs_initialized = TRUE;
                          f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_INIT;
                          init_status.status = ACS_INIT_STATUS_OK_LINK_UP;
                          break;
                     case HTTP_REQ_INIT_STATUS_OK_LINK_DOWN:
                          init_status.status = ACS_INIT_STATUS_OK_LINK_DOWN;
                          break;
                     default :
                          valid_status = FALSE;
                          break;

                 }

                 /* Give a callback to client if a valid status is present */
                 if((valid_status) && (f_acs_info.init_info.acs_initialization_status_cb))
                 {
                   f_acs_info.init_info.acs_initialization_status_cb(ACS_EV_INIT_STATUS, &init_status, sizeof(PL_ACS_INIT_STATUS), f_acs_info.init_info.acs_init_tag);
                 }
            }
            break;
            case HTTP_REQUESTOR_EV_SENDREQUEST_STATUS:
            {
                HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS *pl = (HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS *)payload;
                PL_ACS_HEARTBEAT_STATUS pl_hb_status;

                /* TODO - Timeout & retry handling in httpreq.c */
                /* Only the last hearbeat request handle is stored. Hence, if the interval timer
                   elapses and a heartbeat response arrives later, it is just ignored */

                if((f_acs_info.session_params.hb_state > ACS_HEARTBEAT_STATE_INIT) &&
                   (f_acs_info.session_params.hb_state <= ACS_HEARTBEAT_STATE_PROGRESS) &&
                   (pl->req_handle == f_acs_info.session_params.last_heartbeat_req_handle))
                {
                    if((HTTP_REQ_SEND_REQUEST_STATUS_OK == pl->status)
                        || (HTTP_REQ_SEND_REQUEST_STATUS_OK_PARTIAL == pl->status))
                    {
                        if((HTTP_REQ_SEND_REQUEST_STATUS_OK == pl->status))
                        {
                            /* If it comes here it means we have received a new cookie in the heart-beat
                               response so we update our variable which will be used in
                               further heart-beats */

                            memset(f_acs_info.session_params.stored_heart_beat_cookie, 0,
                                   sizeof(f_acs_info.session_params.stored_heart_beat_cookie));
                            memcpy(f_acs_info.session_params.stored_heart_beat_cookie,
                                   pl->from_response[0].value, *(pl->from_response[0].value_length));

                        }
                        switch(f_acs_info.session_params.hb_state)
                        {
                            /* Change the heart-beat state here based on the current state */
                            case ACS_HEARTBEAT_STATE_PLAYOUT_STARTED_SENT:
                            {
                                f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_PROGRESS;
                                pl_hb_status.code = ACS_HEARTBEAT_STATUS_STARTED;
                            }
                            break;
                            case ACS_HEARTBEAT_STATE_FAILED_TO_START_PLAYOUT_SENT:
                            case ACS_HEARTBEAT_STATE_PLAYOUT_STOP_SENT:
                            {
                                f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_INIT;
                                pl_hb_status.code = ACS_HEARTBEAT_STATUS_ENDED;
                            }
                            break;
                            case ACS_HEARTBEAT_STATE_PROGRESS:
                                 pl_hb_status.code = ACS_HEARTBEAT_STATUS_IN_PROGRESS;
                                 break;
                            default:
                                 break;
                        }
                    }
                    else if(HTTP_REQ_SEND_REQUEST_STATUS_NOT_OK == pl->status)
                    {
                        if(f_acs_info.session_params.hb_state == ACS_HEARTBEAT_STATE_PLAYOUT_STOP_SENT)
                        {
                           /* Reset the hb_state to Init if the last heart-beat was sent */
                           f_acs_info.session_params.hb_state = ACS_HEARTBEAT_STATE_INIT;
                        }
                        pl_hb_status.code = ACS_HEARTBEAT_STATUS_ERROR;
                    }

                    /* Notify client about the heart-beat status */
                    if(f_acs_info.session_params.heartbeat_status_cb)
                    {
                        f_acs_info.session_params.heartbeat_status_cb(ACS_EV_HEARTBEAT_STATUS,
                                                           &pl_hb_status,
                                                           sizeof(PL_ACS_HEARTBEAT_STATUS),
                                                           f_acs_info.session_params.run_heart_beat_daemon_tag);
                    }
                }

                if(f_acs_info.session_params.hb_state == ACS_HEARTBEAT_STATE_INIT)
                {
                    /* If we are moving back to Init state we need to reset the session params */
                    ResetSessionParams();
                }

            }
            break;
            default :
                break;
        }
    }
    else
    {
        ACS_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "AcsHttpRequestorCallback",
                 "payload is NULL !!!"));

    }
}
/*******************************************************************************
*
*  Function Name : AcsNormalHeartbeatExecContextCallback
*  Description   : Called in Util task conext when an Alarm callback is received
*                  when the Alarm expires
*                  Sends a normal heart-beat and sets an alarm again
*
*  Parameters    : Input : func_params - not used  (reserved for future)
*  Changes       :
*  Returns       :
******************************************************************************/

static STATUS AcsNormalHeartbeatExecContextCallback(void *func_params)
{
    STATUS status = NOT_OK;
    func_params = func_params;/* To shut the compiler */

    /* Send the Normal heart-beat as the Alarm has expired */
    status = AcsSendHeartbeats(ACS_HEARTBEAT_TYPE_NORMAL, ACS_HEARTBEAT_NO_REASON);

    if((status != OK) && (status != STATUS_ASYNCHRONOUS))
    {
        ACS_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "AcsNormalHeartbeatExecContextCallback",
                 "ERROR !!! AcsSendHeartbeats failed Status = %d ", status));
    }


    return status;
}

/*******************************************************************************
*
*  Function Name : HeartbeatAlarmCallback
*  Description   : callback registered with RTC when Alarm was set for normal heart-beats
*                  Sends a normal heart-beat by calling HeartbeatAlarmCallback in Util task's context
*
*  Parameters    : Input : alarm_id  - alarm id to identify the alarm
*  Changes       : None
*  Returns       : None
******************************************************************************/

static void HeartbeatAlarmCallback(void *alarm_id)
{
    ACS_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "HeartbeatAlarmCallback",
             "Alarm expired"));

    if((NULL != alarm_id) && (alarm_id == f_acs_info.session_params.heartbeat_alarm_id))
    {
        if(OK != EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, AcsNormalHeartbeatExecContextCallback, NULL, 0))
        {
            ACS_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "HeartbeatAlarmCallback",
                     "EXECCONTEXT_Request failed for function AcsNormalHeartbeatExecContextCallback !!!!" ));
        }

    }
}

/*******************************************************************************
*
*  Function Name : ResetSessionParams
*  Description   : Resets all the session params except for the Heart-beat state
*
*  Parameters    : Input : alarm_id  - alarm id to identify the alarm
*  Changes       : None
*  Returns       : None
******************************************************************************/

static void ResetSessionParams()
{
    /* reset all the session params except the Hb state because the HB state should be
       INIT for Heart beats to be sent for next VOD session */

    f_acs_info.session_params.heartbeat_alarm_id = NULL;
    f_acs_info.session_params.heartbeat_status_cb = NULL;
    f_acs_info.session_params.last_heartbeat_req_handle = 0;
    f_acs_info.session_params.run_heart_beat_daemon_tag = NULL;
    f_acs_info.session_params.set_cookie_header_value_length = 0;
    f_acs_info.session_params.stored_heartbeat_interval_in_ms = 0;
    memset(&f_acs_info.session_params.stored_heart_beat_cookie[0], 0 ,
           MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH );
    memset(&f_acs_info.session_params.stored_heartbeat_url[0] , 0 ,
           MAX_HEARTBEAT_URL_LENGTH);
}

/*
    This function should be called once during the lifetime of the STB for
    ACS intialization i.e. the EPG dispatch, Login interactions.
*/
/*******************************************************************************
*
*  Function Name : ACS_Initialize
*  Description   : Initializes ACS which includes registering itself with HTTPRequestor
*
*
*  Parameters    : Input : params - pointer to ACS_INIT_PARAMETERS
*
*  Changes       :
*  Returns       : OK : success
*                  STATUS_ASYNCHRONOUS - Initialastion in progress.
*                  NOT_OK - Failure.
*
******************************************************************************/
STATUS ACS_Initialize(ACS_INIT_PARAMETERS *params, ACS_INIT_CB acs_init_status_callback, void *tag)
{
    STATUS status = NOT_OK;
    params = params;

    /* Initialize ACS only for the first session creation call */
    if(FALSE == f_acs_info.init_info.acs_initialized)
    {
        f_acs_info.init_info.acs_initialization_status_cb = acs_init_status_callback;

        f_acs_info.init_info.acs_init_tag = tag;

        /* Initialize HTTP Requestor */
        status = HTTPREQUESTOR_Initialize(IP_IF_ETHERNET, AcsHttpRequestorCallback);

        /* Send EPG Dispatch request to the EDS and obtain the regional server to which
           subsequent ACS interactions would happen to. The EDS server URL is assumed to
           be constant across multiple interaction sessions with the ACS */

        /* The regional server interaction should be applicable for all subsequent
           ACS interactions, even if multiple VOD sessions are active from the STB.
        */

        /* In case of communication failure with the regional server during the
           ACS interactions, the STB should perform the EPG dispatch again. This
           needs to be handled within this module.
        */
    }
    else
    {
        status = OK;
    }

    /* ACS Login has to be done here, as it is specific to a session */

    return status;
}

/*******************************************************************************
*
*  Function Name : ACS_RunHeartbeatDaemon
*  Description   : starts running the heart-beat daemon by calling
*                  RunHeartbeatDaemonExecContextCB in Util Task context
*
*
*  Parameters    : STructure ACS_RUN_HEARTBEAT_DAEMON_PARAMS containing below mentioned params
*                  IN:  session_id_cookie - JSESSIONID to be included in HTTP Cookie header
*                  IN: heartbeat_url - http url to which heart-beat is sent
*                  IN: heartbeat_interval_in_ms - heart-beat interval
*                  IN: hb_type - type of heart-beat to be sent
*                  IN: reason - reason of heart-beat
*                  IN: status_cb - status callback function
*                  IN: tag - pointer to vcal session data NDS_VCAL_SESSION
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*                  ILLEGAL_PARAMETER - Illegal parameter passed
******************************************************************************/
STATUS ACS_RunHeartbeatDaemon(ACS_RUN_HEARTBEAT_DAEMON_PARAMS *run_params)
{
    STATUS status = NOT_OK;
    RUN_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS params;
    ULONG session_id_cookie_length = 0,
          heartbeat_url_length = 0;

    memset((void*)&params, 0 , sizeof(params));

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "ACS_RunHeartbeatDaemon",
             "Entered "));

    /* We can start the Heart-beat daemon only if the ACS has been already initialised */
    if(ACS_HEARTBEAT_STATE_INIT == f_acs_info.session_params.hb_state)
    {
        do
        {
            /* Parameter Validation */
            if((NULL == run_params) ||
               (NULL == run_params->heartbeat_url) ||
               (NULL == run_params->session_id_cookie) ||
               (run_params->hb_type < ACS_START_HEARTBEAT_TYPE_PLAYOUT_STARTED) ||
               (run_params->hb_type > ACS_START_HEARTBEAT_TYPE_ERROR) ||
               (run_params->reason < ACS_HEARTBEAT_NO_REASON) ||
               (run_params->reason > ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INSUFFICIENT_SERVER_BANDWIDTH) ||
               (run_params->status_cb == NULL))
            {
                ACS_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ACS_RunHeartbeatDaemon",
                        "ERROR !!! Illegal parameters"));
                status = ILLEGAL_PARAMETER;
                break;
            }

            heartbeat_url_length = strlen((char *)run_params->heartbeat_url);
            session_id_cookie_length = strlen((char *)run_params->session_id_cookie);

            if((heartbeat_url_length > MAX_HEARTBEAT_URL_LENGTH - APPROX_DATA_PAD_LENGTH) /* approx. length of &type=%d&errornum=%d&errormsg=%s */ ||
                (session_id_cookie_length > MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH))
            {
                ACS_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ACS_RunHeartbeatDaemon",
                        "ERROR !!! Length exceeded "));
                break;
            }

            /* Copy the heart-beat cookie into session params for later use */
            memset((void *)&f_acs_info.session_params.stored_heart_beat_cookie[0], 0 ,
                    MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH);
            strncpy((char *)&f_acs_info.session_params.stored_heart_beat_cookie[0] ,
                    (char *)run_params->session_id_cookie,
                     MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH);

            /* Copy the heart-beat URL into session params for later use */
            memset((void *)&f_acs_info.session_params.stored_heartbeat_url[0], 0 ,
                   MAX_HEARTBEAT_URL_LENGTH);
            strncpy((char *)&f_acs_info.session_params.stored_heartbeat_url[0],
                    (char *)run_params->heartbeat_url,
                    MAX_HEARTBEAT_URL_LENGTH);

            /* Copy all the relevant client info in session params */
            f_acs_info.session_params.heartbeat_status_cb = run_params->status_cb;
            f_acs_info.session_params.run_heart_beat_daemon_tag = run_params->tag;
            f_acs_info.session_params.stored_heartbeat_interval_in_ms = run_params->heartbeat_interval_in_ms;


            ACS_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ACS_RunHeartbeatDaemon",
                    "session_id_cookie = %s", run_params->session_id_cookie));

            ACS_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ACS_RunHeartbeatDaemon",
                    "heartbeat_url = %s", run_params->heartbeat_url));

            /* Set up request params for RunHeartbeatDaemonExecContextCB()*/
            params.hb_type = run_params->hb_type;
            params.reason =  run_params->reason;

            /* we do a context switch to execute RunHeartbeatDaemonExecContextCB in Util task context */
            status = EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, RunHeartbeatDaemonExecContextCB, (void *)&params, sizeof(params));

            if(OK != status)
            {
                ACS_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ACS_RunHeartbeatDaemon",
                        "EXECCONTEXT_Request failed for function RunHeartbeatDaemonExecContextCB with status = %d"
                        ,status));
            }

        }while(0);
    }
    else
    {
        ACS_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "ACS_RunHeartbeatDaemon",
                   "ERROR !!! Heart beat daemon already running "));
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : ACS_StopHeartbeatDaemon
*  Description   : Stops the heart-beat daemon if it still running by calling
*                  StopHeartbeatDaemonExecContextCB in Util-task context
*
*  Parameters    : Input : reason for stopping thea heart--beat daemon
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
******************************************************************************/

STATUS ACS_StopHeartbeatDaemon(HEARTBEAT_REASON reason)
{
    STATUS status = NOT_OK;
    STOP_HEARTBEAT_DAEMON_EXECCONTEXT_PARAMS exec_params;

    ACS_MSG((CORE_SEVERITY_ENTRY,
             INS_FILE_LINE,
             "ACS_StopHeartbeatDaemon",
             "called reason = %d ",reason));

    exec_params.reason = reason;
    status = EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, StopHeartbeatDaemonExecContextCB, (void *)&exec_params, sizeof(exec_params));

    return status;
}
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */

