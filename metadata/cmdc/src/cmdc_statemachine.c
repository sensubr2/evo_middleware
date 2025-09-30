/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_common_struct_pb.h"
#include "cmdc_rcm.h"
#include "cmdc_statemachine.h"


SYSTEMUTIL_THR_Mutex_t switch_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/*STATE EVENT MAPING TABLE*/

CMDC_STATE ready_table[CMDC_EVENT_LAST] =
{
    CMDC_STATE_READY,                /*CREATE*/
    CMDC_STATE_REQUEST_IN_PROGRESS,  /*PERFORM_REQUEST*/
    CMDC_STATE_INVALID,              /*PERFORM_DATA_CAPTURE*/
    CMDC_STATE_INVALID,              /*PARSE_DATA*/
    CMDC_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    CMDC_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    CMDC_STATE_INVALID,              /*CANCEL*/
    CMDC_STATE_INVALID,              /*INITIATE_DESTROY Sate doesnt matter as request will get destroyed*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE*/
};

CMDC_STATE capture_data_table[CMDC_EVENT_LAST]  =
{
    CMDC_STATE_INVALID,              /*CREATE*/
    CMDC_STATE_INVALID,              /*PERFORM_REQUEST*/
    CMDC_STATE_CAPTURE_DATA,         /*CMDC_EVENT_PERFORM_DATA_CAPTURE*/
    CMDC_STATE_PROCESS_DATA,         /*PARSE_DATA*/
    CMDC_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    CMDC_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    CMDC_STATE_READY,                /*CANCEL*/
    CMDC_STATE_INVALID,              /*INITIATE_DESTROY, It will destroy and put state to invalid*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
CMDC_STATE process_data_table[CMDC_EVENT_LAST]  =
{
    CMDC_STATE_INVALID,              /*CREATE*/
    CMDC_STATE_INVALID,              /*PERFORM_REQUEST*/
    CMDC_STATE_INVALID,              /*CMDC_EVENT_PERFORM_DATA_CAPTURE*/
    CMDC_STATE_INVALID,              /*PARSE_DATA*/
    CMDC_STATE_NOTIFY_CLIENT,        /*NOTIFY_RESPONSE*/
    CMDC_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    CMDC_STATE_READY,                /*CANCEL*/
    CMDC_STATE_PENDING_DESTROY,      /*INITIATE_DESTROY*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
CMDC_STATE notify_client_table[CMDC_EVENT_LAST] =
{
    CMDC_STATE_INVALID,              /*CREATE*/
    CMDC_STATE_INVALID,              /*PERFORM_REQUEST*/
    CMDC_STATE_INVALID,              /*CMDC_EVENT_PERFORM_DATA_CAPTURE*/
    CMDC_STATE_INVALID,              /*PARSE_DATA*/
    CMDC_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    CMDC_STATE_READY,                /*RESPONSE_NOTIFIED*/
    CMDC_STATE_INVALID,              /*CANCEL*/
    CMDC_STATE_PENDING_DESTROY,      /*INITIATE_DESTROY*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE*/
};

CMDC_STATE pending_destroy_table[CMDC_EVENT_LAST] =
{
    CMDC_STATE_INVALID,              /*CREATE*/
    CMDC_STATE_INVALID,              /*PERFORM_REQUEST*/
    CMDC_STATE_INVALID,              /*CMDC_EVENT_PERFORM_DATA_CAPTURE*/
    CMDC_STATE_INVALID,              /*PARSE_DATA*/
    CMDC_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    CMDC_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    CMDC_STATE_INVALID,              /*CANCEL*/
    CMDC_STATE_INVALID,              /*INITIATE_DESTROY*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE Sate doesnt matter as request will get destroyed, we never reach this */

};

CMDC_STATE invalid_table[CMDC_EVENT_LAST] =
{
    CMDC_STATE_INVALID,              /*CREATE*/
    CMDC_STATE_INVALID,              /*PERFORM_REQUEST*/
    CMDC_STATE_INVALID,              /*PERFORM_DATA_CAPTURE*/
    CMDC_STATE_INVALID,              /*PARSE_DATA*/
    CMDC_STATE_INVALID,              /*NOTIFY_RESPONSE*/
    CMDC_STATE_INVALID,              /*RESPONSE_NOTIFIED*/
    CMDC_STATE_INVALID,              /*CANCEL*/
    CMDC_STATE_INVALID,              /*INITIATE_DESTROY*/
    CMDC_STATE_INVALID,              /*DESTROY_COMPLETE*/
};
CMDC_STATE request_in_progress_table[CMDC_EVENT_LAST] =
{
   CMDC_STATE_INVALID,                  /*CREATE*/
   CMDC_STATE_INVALID,                  /*PERFORM_REQUEST*/
   CMDC_STATE_CAPTURE_DATA,             /*PERFORM_DATA_CAPTURE*/
   /*The following state is changed from CMDC_STATE_INVALID to CMDC_STATE_PROCESS_DATA as we might receive
   HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED with out the writecb, in some cases. for eg: in case
   Content rating API, where we recieve HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED with http code 204
   without any data*/
   CMDC_STATE_PROCESS_DATA,             /*PARSE_DATA*/
   CMDC_STATE_INVALID,                  /*NOTIFY_RESPONSE*/
   CMDC_STATE_INVALID,                  /*RESPONSE_NOTIFIED*/
   CMDC_STATE_READY,                    /*CANCEL*/
   CMDC_STATE_PENDING_DESTROY ,         /*INITIATE_DESTROY*/
   CMDC_STATE_INVALID                   /*DESTROY_COMPLETE*/
};
/*STATE TABLE*/
static CMDC_STATE * statetable[CMDC_STATE_LAST] =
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
static CMDC_API_Request_Handle f_CurrentRequestParsed;
char *cmdc_state_names[CMDC_STATE_LAST] =
{
    "CMDC_STATE_READY",
    "CMDC_STATE_REQUEST_IN_PROGRESS",
    "CMDC_STATE_CAPTURE_DATA",
    "CMDC_STATE_PROCESS_DATA",
    "CMDC_STATE_NOTIFY_CLIENT",
    "CMDC_STATE_PENDING_DESTROY",
    "CMDC_STATE_INVALID"
};
char *cmdc_event_names[CMDC_EVENT_LAST] =
{
    "CMDC_EVENT_CREATE",
    "CMDC_EVENT_PERFORM_REQUEST",
    "CMDC_EVENT_RECV_DATA",
    "CMDC_EVENT_PARSE_DATA",
    "CMDC_EVENT_NOTIFY_RESPONSE",
    "CMDC_EVENT_RESPONSE_NOTIFIED",
    "CMDC_EVENT_CANCEL",
    "CMDC_EVENT_INITIATE_DESTROY",
    "CMDC_EVENT_DESTROY_COMPLETE"
};

int CMDC_SM_LOCK(void)
{
    int retStatus = CMDC_SM_STATUS_NOT_OK;
    CMDC_FN_ENTRY("CMDC_SM_LOCK");

    retStatus = (SYSTEMUTIL_THR_MutexLock(&switch_mutex) == SYSTEMUTIL_STATUS_OK)? CMDC_SM_STATUS_OK : CMDC_SM_STATUS_NOT_OK;
    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

int CMDC_SM_UNLOCK(void)
{
    int retStatus = CMDC_SM_STATUS_NOT_OK;
    CMDC_FN_ENTRY("CMDC_SM_UNLOCK");

    retStatus = (SYSTEMUTIL_THR_MutexUnlock(&switch_mutex) == SYSTEMUTIL_STATUS_OK)? CMDC_SM_STATUS_OK : CMDC_SM_STATUS_NOT_OK;
    CMDC_FN_EXIT(retStatus);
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
 * request_handle     - Client's request Handle registered with CMDC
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
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS attempt_to_state_Change(CMDC_API_Request_Handle request_handle,
                                       HTTP_API_Handle_t *httpSession_Handle,
                                       CMDC_EVENT event,
                                       CMDC_STATE *previous_state)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    HTTP_API_Handle_t *current_httpSession_handle;
    CMDC_STATE  new_state      = CMDC_STATE_INVALID;
    CMDC_STATE  current_state  = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("attempt_to_state_Change");

    httpSession_Handle = httpSession_Handle;    /* Avoiding MISRA */

    if(CMDC_SM_STATUS_OK == CMDC_SM_LOCK())
    {
        if( CMDC_API_STATUS_OK ==
            (status = Cmdc_Rcm_GetReqState(request_handle, &current_state)) )

        {
/* This handle we get it from the response side of the context */
/* And if this is given, it means response context is doing something for this HTTP Session */

            if( CMDC_API_STATUS_OK ==
                (status = Cmdc_Rcm_getReqhttpSessionHdl(request_handle, &current_httpSession_handle)) )

                {
/* Event Comming from Client API side */
                    if(httpSession_Handle == NULL)
                    {
                        if( (NULL != current_httpSession_handle)        &&
                            (CMDC_STATE_PROCESS_DATA == current_state)  &&
                            (f_CurrentRequestParsed == request_handle)  &&
                            (CMDC_EVENT_CANCEL == event) )
                        {
                            status = CMDC_API_STATUS_REQUEST_IN_PROGRESS;
                            f_CurrentRequestParsed = CMDC_API_INVALID_HANDLE;
/* We move the state to READY because after PARSING, any attemp to NOTIFY should FAIL */
                            Cmdc_Rcm_SetReqState(request_handle, CMDC_STATE_READY);

                            CMDC_LOG_INFO(("Cancel Called when PARSING : Returning  CMDC_API_STATUS_REQUEST_IN_PROGRESS"));
                        }
                        else
                        {
                            status = CMDC_API_STATUS_OK;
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
                            status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            status = CMDC_API_STATUS_FAILED;
                            CMDC_LOG_INFO(("Event from Resp Thread side is NOT OK, httpHandle not CONSISTENT "));
                        }
                    }
                }
                else
                {
                    status = CMDC_API_STATUS_FAILED;
                    CMDC_LOG_INFO(("Failed to getReqHttpSessionHdl : State Transition INVALID EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
                }
            }
            else
            {
                status = CMDC_API_STATUS_FAILED;
                CMDC_LOG_INFO(("Failed to Get Request State : State Transition INVALID EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
            }


        if(CMDC_API_STATUS_OK == status)
        {
            new_state = ((CMDC_STATE *)statetable[(uint32_t)current_state])[(uint32_t)event];

            *previous_state = current_state;

            if((CMDC_STATE_INVALID ==  new_state ) && (CMDC_EVENT_INITIATE_DESTROY != event) )
            {
                status = CMDC_API_STATUS_FAILED;
                CMDC_LOG_INFO((" attempt_to_state_change : State Transition is INVALID, EVENT_POSTED_TO %s to PREVIOUS_STATE %s    ",cmdc_event_names[event],cmdc_state_names[*previous_state]));
            }
            else
            {
                if(CMDC_API_STATUS_OK == Cmdc_Rcm_SetReqState(request_handle, new_state) )
                {
                    status = CMDC_API_STATUS_OK;
                    if( CMDC_STATE_PROCESS_DATA == new_state )
                    {
                        f_CurrentRequestParsed = request_handle;
                    }
                    else if(CMDC_STATE_REQUEST_IN_PROGRESS == new_state)
                    {
                        Cmdc_Rcm_setReqhttpSessionHdl(request_handle, NULL);
                    }
                    else if( CMDC_STATE_NOTIFY_CLIENT == new_state
                            && f_CurrentRequestParsed == request_handle )
                    {
                        f_CurrentRequestParsed = CMDC_API_INVALID_HANDLE;
                    }
                    else
                    {
                        ; /* For MISRA */
                    }
                }

            }
        }

        (void)CMDC_SM_UNLOCK();
    }


    CMDC_FN_EXIT(status);
    return status;
}



