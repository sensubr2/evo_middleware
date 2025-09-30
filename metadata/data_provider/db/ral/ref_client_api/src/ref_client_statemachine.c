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
*  Task/Module Name : REF Client
*  File Name        : ref_client_statemachine.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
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

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

SYSTEMUTIL_THR_Mutex_t switch_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/*STATE EVENT MAPING TABLE*/

REF_STATE ready_table[REF_EVENT_LAST] =
{
    REF_STATE_READY,                /*CREATE*/
    REF_STATE_REQUEST_IN_PROGRESS,  /*PERFORM_REQUEST*/
    REF_STATE_INVALID,              /*PERFORM_DATA_CAPTURE*/
    REF_STATE_INVALID,              /*PARSE_DATA*/
    REF_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    REF_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    REF_STATE_INVALID,              /*CANCEL*/
    REF_STATE_INVALID,              /*INITIATE_DESTROY Sate doesnt matter as request will get destroyed*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE*/
};

REF_STATE capture_data_table[REF_EVENT_LAST]  =
{
    REF_STATE_INVALID,              /*CREATE*/
    REF_STATE_INVALID,              /*PERFORM_REQUEST*/
    REF_STATE_CAPTURE_DATA,         /*REF_EVENT_PERFORM_DATA_CAPTURE*/
    REF_STATE_PROCESS_DATA,         /*PARSE_DATA*/
    REF_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    REF_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    REF_STATE_READY,                /*CANCEL*/
    REF_STATE_INVALID,              /*INITIATE_DESTROY, It will destroy and put state to invalid*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
REF_STATE process_data_table[REF_EVENT_LAST]  =
{
    REF_STATE_INVALID,              /*CREATE*/
    REF_STATE_INVALID,              /*PERFORM_REQUEST*/
    REF_STATE_INVALID,              /*REF_EVENT_PERFORM_DATA_CAPTURE*/
    REF_STATE_INVALID,              /*PARSE_DATA*/
    REF_STATE_NOTIFY_CLIENT,        /*NOTIFY_RESPONSE*/
    REF_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    REF_STATE_READY,                /*CANCEL*/
    REF_STATE_PENDING_DESTROY,      /*INITIATE_DESTROY*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
REF_STATE notify_client_table[REF_EVENT_LAST] =
{
    REF_STATE_INVALID,              /*CREATE*/
    REF_STATE_INVALID,              /*PERFORM_REQUEST*/
    REF_STATE_INVALID,              /*REF_EVENT_PERFORM_DATA_CAPTURE*/
    REF_STATE_INVALID,              /*PARSE_DATA*/
    REF_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    REF_STATE_READY,                /*RESPONSE_NOTIFIED*/
    REF_STATE_INVALID,              /*CANCEL*/
    REF_STATE_PENDING_DESTROY,      /*INITIATE_DESTROY*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE*/
};

REF_STATE pending_destroy_table[REF_EVENT_LAST] =
{
    REF_STATE_INVALID,              /*CREATE*/
    REF_STATE_INVALID,              /*PERFORM_REQUEST*/
    REF_STATE_INVALID,              /*REF_EVENT_PERFORM_DATA_CAPTURE*/
    REF_STATE_INVALID,              /*PARSE_DATA*/
    REF_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    REF_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    REF_STATE_INVALID,              /*CANCEL*/
    REF_STATE_INVALID,              /*INITIATE_DESTROY*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE Sate doesnt matter as request will get destroyed, we never reach this */

};

REF_STATE invalid_table[REF_EVENT_LAST] =
{
    REF_STATE_INVALID,              /*CREATE*/
    REF_STATE_INVALID,              /*PERFORM_REQUEST*/
    REF_STATE_INVALID,              /*PERFORM_DATA_CAPTURE*/
    REF_STATE_INVALID,              /*PARSE_DATA*/
    REF_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    REF_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    REF_STATE_INVALID,              /*CANCEL*/
    REF_STATE_INVALID,              /*INITIATE_DESTROY*/
    REF_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
REF_STATE request_in_progress_table[REF_EVENT_LAST] =
{
   REF_STATE_INVALID,                  /*CREATE*/
   REF_STATE_INVALID,                  /*PERFORM_REQUEST*/
   REF_STATE_CAPTURE_DATA,             /*PERFORM_DATA_CAPTURE*/
   /*The following state is changed from REF_STATE_INVALID to REF_STATE_PROCESS_DATA as we might receive
   HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED with out the writecb, in some cases. for eg: in case
   Content rating API, where we recieve HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED with http code 204
   without any data*/
   REF_STATE_PROCESS_DATA,             /*PARSE_DATA*/
   REF_STATE_INVALID,                  /*NOTIFY_RESPONSE*/
   REF_STATE_INVALID,                  /*RESPONSE_NOTIFIED*/
   REF_STATE_READY,                    /*CANCEL*/
   REF_STATE_PENDING_DESTROY ,         /*INITIATE_DESTROY*/
   REF_STATE_INVALID                   /*DESTROY_COMPLETE*/
};
/*STATE TABLE*/
static REF_STATE * statetable[REF_STATE_LAST] =
{
    ready_table,
    request_in_progress_table,
    capture_data_table,
    process_data_table,
    notify_client_table,
    pending_destroy_table,
    invalid_table
};

/* Request that may be currently getting parsed */
static REF_API_Request_Handle f_CurrentRequestParsed;
char *cmdc_state_names[REF_STATE_LAST] =
{
    "REF_STATE_READY",
    "REF_STATE_REQUEST_IN_PROGRESS",
    "REF_STATE_CAPTURE_DATA",
    "REF_STATE_PROCESS_DATA",
    "REF_STATE_NOTIFY_CLIENT",
    "REF_STATE_PENDING_DESTROY",
    "REF_STATE_INVALID"
};
char *cmdc_event_names[REF_EVENT_LAST] =
{
    "REF_EVENT_CREATE",
    "REF_EVENT_PERFORM_REQUEST",
    "REF_EVENT_RECV_DATA",
    "REF_EVENT_PARSE_DATA",
    "REF_EVENT_NOTIFY_RESPONSE",
    "REF_EVENT_RESPONSE_NOTIFIED",
    "REF_EVENT_CANCEL",
    "REF_EVENT_INITIATE_DESTROY",
    "REF_EVENT_DESTROY_COMPLETE"
};

int REF_SM_LOCK(void)
{
    int retStatus = REF_SM_STATUS_NOT_OK;
    REF_FN_ENTRY("REF_SM_LOCK");

    retStatus = (SYSTEMUTIL_THR_MutexLock(&switch_mutex) == SYSTEMUTIL_STATUS_OK)? REF_SM_STATUS_OK : REF_SM_STATUS_NOT_OK;
    REF_FN_EXIT(retStatus);
    return retStatus;
}

int REF_SM_UNLOCK(void)
{
    int retStatus = REF_SM_STATUS_NOT_OK;
    REF_FN_ENTRY("REF_SM_UNLOCK");

    retStatus = (SYSTEMUTIL_THR_MutexUnlock(&switch_mutex) == SYSTEMUTIL_STATUS_OK)? REF_SM_STATUS_OK : REF_SM_STATUS_NOT_OK;
    REF_FN_EXIT(retStatus);
    return retStatus;
}


/** @cond PRIVATE_API */
/*!
 * @brief
 * This function is used for the state transition within life cycle of a request, from level of creation
 * till the response retrieved for it, has been notified to the client and closed.
 *
 *
 *
 *
 *
 *
 * @param[in]
 * request_handle     - Client's request Handle registered with REF
 * @param[in]
 * httpSession_Handle - response context HTTP session handle,
 *                        This will be required for the verification of session handle attach with the request
 *                      is still active/alive or has been updated. This can happen just after triggering the
 *                      request session handle has been created, and at time of call to HttpHandleAsyncV2 again
 *                      other request with the same requestHandle with different filters has been triggered canceling
 *                      the previous request.In such case we will be reciveing the invalid response.
 * @param[in]
 * event              - different events will posted for event driven state machine, at different context, event will
 *                      be posted to the function which will be doing state transition imperatively with according to
 *                      the matrix of stateMachine.
 * @param[out]
 * previous_state     - this param is for verification check, of the previous state, for referencial check of the scinarios.
 *                      in process of cancelation and destroy presently we are verifying the previous state of the request
 *                      as per the states, Transition is taking specific action on cancel/destroy call to the cmdc requests.
 *
 * @retval REF_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval REF_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS attempt_to_state_Change(REF_API_Request_Handle request_handle,
                                       HTTP_API_Handle_t *httpSession_Handle,
                                       REF_EVENT event,
                                       REF_STATE *previous_state)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;
    HTTP_API_Handle_t *current_httpSession_handle;
    REF_STATE  new_state      = REF_STATE_INVALID;
    REF_STATE  current_state  = REF_STATE_INVALID;

    REF_FN_ENTRY("attempt_to_state_Change");

    httpSession_Handle = httpSession_Handle;    /* Avoiding MISRA */

    if(REF_SM_STATUS_OK == REF_SM_LOCK())
    {
        if( REF_API_STATUS_OK ==
            (status = REF_GetReqState(request_handle, &current_state)) )

        {
/* This handle we get it from the response side of the context */
/* And if this is given, it means response context is doing something for this HTTP Session */

            if( REF_API_STATUS_OK ==
                (status = REF_getReqhttpSessionHdl(request_handle, &current_httpSession_handle)) )

                {
/* Event Comming from Client API side */
                    if(httpSession_Handle == NULL)
                    {
                        if( (NULL != current_httpSession_handle)        &&
                            (REF_STATE_PROCESS_DATA == current_state)  &&
                            (f_CurrentRequestParsed == request_handle)  &&
                            (REF_EVENT_CANCEL == event) )
                        {
                            status = REF_API_STATUS_REQUEST_IN_PROGRESS;
                            f_CurrentRequestParsed = REF_API_INVALID_HANDLE;
/* We move the state to READY because after PARSING, any attemp to NOTIFY should FAIL */
                            REF_SetReqState(request_handle, REF_STATE_READY);

                            REF_LOG_INFO(("Cancel Called when PARSING : Returning  REF_API_STATUS_REQUEST_IN_PROGRESS"));
                        }
                        else
                        {
                            status = REF_API_STATUS_OK;
                        }

                    }
                    else    /* Event Comming from RESP THREAD side */
                    {
/* Check for HTTP Session Consistency : HTTP Event being processed
   is for the same session as REQUEST is having */
                        if( NULL != current_httpSession_handle &&
                            httpSession_Handle == current_httpSession_handle )

                        {
/* If these two match, then request CTX and resp CTX are in sync */
                            status = REF_API_STATUS_OK;
                        }
                        else
                        {
                            status = REF_API_STATUS_FAILED;
                            REF_LOG_INFO(("Event from Resp Thread side is NOT OK, httpHandle not CONSISTENT "));
                        }
                    }
                }
                else
                {
                    status = REF_API_STATUS_FAILED;
                    REF_LOG_INFO(("Failed to getReqHttpSessionHdl : State Transition INVALID EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
                }
            }
            else
            {
                status = REF_API_STATUS_FAILED;
                REF_LOG_INFO(("Failed to Get Request State : State Transition INVALID EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
            }


        if(REF_API_STATUS_OK == status)
        {
            new_state = ((REF_STATE *)statetable[(uint32_t)current_state])[(uint32_t)event];

            *previous_state = current_state;

            if((REF_STATE_INVALID ==  new_state ) && (REF_EVENT_INITIATE_DESTROY != event) )
            {
                status = REF_API_STATUS_FAILED;
                REF_LOG_INFO((" attempt_to_state_change : State Transition is INVALID, EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
            }
            else
            {
                if(REF_API_STATUS_OK == REF_SetReqState(request_handle, new_state) )
                {
                    status = REF_API_STATUS_OK;
                    if( REF_STATE_PROCESS_DATA == new_state )
                    {
                        f_CurrentRequestParsed = request_handle;
                    }
                    else if(REF_STATE_REQUEST_IN_PROGRESS == new_state)
                    {
                        REF_setReqhttpSessionHdl(request_handle, NULL);
                    }
                    else if( REF_STATE_NOTIFY_CLIENT == new_state
                            && f_CurrentRequestParsed == request_handle )
                    {
                        f_CurrentRequestParsed = REF_API_INVALID_HANDLE;
                    }
                    else
                    {
                        ; /* For MISRA */
                    }
                }

            }
        }

        (void)REF_SM_UNLOCK();
    }


    REF_FN_EXIT(status);
    return status;
}

#endif /* IP_REF_SI_CLIENT */

