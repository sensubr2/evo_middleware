/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV(Private)
*  File Name                : prv_task.c
*  Author                     : Amit Katyal
*  Originated        :
*
*  Description       : This file contains the implementation of the PRV task
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_json.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "http_api_async.h"
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#else
#include "mdrm_api.h"
#endif
#include "prv_task.h"
#include "prv_init.h"
#include "prv_http.h"

typedef void (*PRV_EventHandler)(void *handler_param);
/*extern variable */
extern bool is_terminate_task;
extern SYSTEMUTIL_THR_Cond_t g_prv_condition_wait;

SYSTEMITC_API_QUEUE g_prv_ev_queue;

/*static methods */
static PRV_STATUS   PRV_TerminateCommunication(void);
static PRV_STATUS   PRV_InitCommunication(void);

/*Perform http request */
void PRV_PerformRequest(void *payload)
{
    PRV_STATUS prv_status                   =  PRV_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t request_node  = (SYSTEMUTIL_DLIST_ListNode_t)(payload);
    PRV_REQUEST_NODE          *req_resp_node =  SYSTEMUTIL_DLIST_NodeGet(request_node);

    PRV_FN_ENTRY(__FUNCTION__);
    if((req_resp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (PRV_GetRequestState(req_resp_node) == PRV_REQUEST_STATE_IN_PROGRESS))
    {
        PRV_DBG_INFO(("request_node = [0x%x] node_data[0x%x] request_state [%d]\n", request_node, req_resp_node, PRV_GetRequestState(req_resp_node)));
        prv_status = PRV_PerformHttpRequest(req_resp_node);
        if(prv_status != PRV_STATUS_OK)
        {
            /* notify client about error status */
            PRV_DBG_INFO(("Perform Http Request Failed\n"));
            prv_status = PRV_DecodeResponseAndNotifyToClient(req_resp_node, NULL, NULL, 0);
            if(prv_status != PRV_STATUS_OK)
            {
                PRV_DBG_INFO(("PRV_DecodeResponseAndNotifyToClient Failed, current_state[%d]", PRV_GetRequestState(req_resp_node)));
            }
        }
        else
        {
            prv_status = PRV_HandleStateTransition(req_resp_node, PRV_REQUEST_STATE_AWAITING_RESPONSE);
            if(prv_status != PRV_STATUS_OK)
            {
                PRV_DBG_INFO(("PRV_HandleStateTransition::Failed current_state[%d] new_state[%d]", PRV_GetRequestState(req_resp_node),
                                PRV_REQUEST_STATE_AWAITING_RESPONSE));
            }
        }
    }
    PRV_FN_EXIT(prv_status);
}

/*Destroy request */
void PRV_DestroyRequest(void *payload)
{
    PRV_STATUS prv_status                   = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t request_node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_REQUEST_NODE *req_resp_node_data     = NULL;
    
    PRV_FN_ENTRY(__FUNCTION__);
    request_node =  (SYSTEMUTIL_DLIST_ListNode_t)payload;
    if(request_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        req_resp_node_data = SYSTEMUTIL_DLIST_NodeGet(request_node);
        if(PRV_GetRequestState(req_resp_node_data) == PRV_REQUEST_STATE_DESTROYED)
        {
            /* Free the memory allocated for JSON request body */
            if(req_resp_node_data->json_request_body != NULL)
            {
                PRV_FREE(req_resp_node_data->json_request_body);
                req_resp_node_data->json_request_body = NULL;
            }
            /* Reset http response body chunk list */
            prv_status = PRV_ResetHttpResponseList(req_resp_node_data->response_body_chunkList);
            req_resp_node_data->response_body_chunkList = NULL;
            /* Reset http response header chunk list */
            prv_status |= PRV_ResetHttpResponseList(req_resp_node_data->response_header_chunkList);
            req_resp_node_data->response_header_chunkList = NULL;
            /* Remove the request node from the request list */
            prv_status |= PRV_ResetRequestNode(request_node);
        }
        else
        {
            PRV_DBG_INFO(("Invalid State [%d]", PRV_GetRequestState(req_resp_node_data)));
        }
    }
    PRV_FN_EXIT(prv_status);
}

void PRV_Task(void)
{
    PRV_EventHandler event_handler    = NULL;
    SYSTEM_STATUS     status           = SYSTEM_STATUS_NOT_OK;
    PL_PRV_TASK_MSG  msg              = {0};
    bool is_comm_initialized           = false;
    
    PRV_FN_ENTRY(__FUNCTION__);
    (void)PRV_ReadConfigParams();
    /* Initialize Communication */
    if(PRV_InitCommunication() == PRV_STATUS_OK)
    {
        is_comm_initialized = true;
    }
    else
    {
        PRV_DBG_ERROR(("Failed to Initialise Communication "));
    }
    is_terminate_task = false;
    while(is_terminate_task != true)
    {
        PRV_DBG_INFO(("Pending on PRV Queue"));
        /*Pend on the prv queue*/
        status = SYSTEMITC_API_PendEvent(&g_prv_ev_queue, SYSTEMITC_API_PEND_FOREVER);
        if( (SYSTEM_STATUS_IS_OK(status)) && (is_comm_initialized) )
        {
            PRV_DBG_INFO(("Received a msg on PRV Queue"));
            /*Initialize the msg structure before reading messages*/
            msg.payload_size = sizeof(void *);
            /*Some event received in PRV queue. So read it*/
            status  = SYSTEMITC_API_ReadEvent(&g_prv_ev_queue, &(msg.event), &(msg.payload), &(msg.payload_size));
            event_handler = (PRV_EventHandler)msg.event;
            if( (SYSTEM_STATUS_IS_OK(status)) && (event_handler != NULL) )
            {
                PRV_DBG_INFO(("payload [0x%x]", msg.payload));
                (*event_handler)(msg.payload);
            }
            else
            {
                PRV_DBG_INFO(("Invalid Event Handler Specified"));
            }
        }
        else
        {
            PRV_DBG_INFO(("SYSTEMITC_API_PendEvent::Failed"));
        }
    }
    
    if(is_comm_initialized)
    {
        /* Terminate Communication */
        (void)PRV_TerminateCommunication();
    }
    (void)SYSTEMUTIL_THR_CondSignal(&g_prv_condition_wait);
}

/* Free http resources */
static PRV_STATUS PRV_TerminateCommunication(void)
{
    SYSTEM_STATUS sys_status  = SYSTEM_STATUS_OK;
    PRV_STATUS   prv_status;
    
    PRV_FN_ENTRY(__FUNCTION__);
    prv_status  = PRV_TerminateHTTP();
    sys_status   = SYSTEMUTIL_JSON_Term();
    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        prv_status = PRV_STATUS_NOT_OK;
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/* Initialise http resources */
static PRV_STATUS PRV_InitCommunication(void)
{
    PRV_STATUS prv_status  = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    
    PRV_FN_ENTRY(__FUNCTION__);
    /* Initialize JSON library */
    sys_status = SYSTEMUTIL_JSON_Init();
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /* Initialize Http library */
        prv_status = PRV_InitialiseHTTP();
        if(prv_status != PRV_STATUS_OK)
        {
            SYSTEMUTIL_JSON_Term();
        }
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status);
}
