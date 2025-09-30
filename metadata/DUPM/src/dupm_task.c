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
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : upm_task.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "memman.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_http.h"
#include "dupmc_cache.h"
#include "dupmc_ns.h"
#include "dupm_cmdc_agent.h"
#include "cmdc_api_pb.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define VALID_DUPM_EVENT(event)           ((event > DUPM_EV_INVALID) && (event < DUPM_EV_MAX))
#define DUPMC_HTTP_REQUEST_URL_MAX_LEN    (1024)

static STATUS DUPM_SendPropertyRequest(PL_DUPM_TASK_MSG *msg);

#ifdef ENABLE_DUPM_CMDC_AGENT
static STATUS DUPM_HandleSmartCardStatusInfo(PL_DUPM_TASK_MSG *msg);
#endif /* ENABLE_DUPM_CMDC_AGENT */

/*Static defines*/
SYSTEMUTIL_DLIST_List_t f_dupm_request_list;

/*externs*/
extern SYSTEMITC_API_QUEUE f_dupm_ev_queue;
extern SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t f_http_response_list;

static DUPM_EV_HANDLER f_dupm_event_handler[] =
{
    {DUPM_EV_PROPERTY_INFO_REQUEST,DUPM_SendPropertyRequest},
#ifdef ENABLE_DUPMC
    {DUPM_EV_NU_NEW_IP,DUPMC_NewIPAcquired},
    {DUPM_EV_NU_CARRIER_LOST,DUPMC_NetworkLost},
    {DUPM_EV_SET_UPM_SERVER_INFO,DUPMC_SetUPMServerAddress},
    {DUPM_EV_POLL_PROPERTY_INFO,DUPMC_PollPropertyInfo},
    {DUPM_EV_RETRY_PROPERTY_INFO,DUPMC_RetryPropertyInfo},
    {DUPM_EV_TRIGGER_PROPERTY_INFO_CACHE_REQUEST,DUPMC_TriggerPropertyInfoRequest},
    {DUPM_EV_HTTP_WRITE_CB,DUPMC_HTTPDataReceived},
    {DUPM_EV_HTTP_ASYNC_RESP_CB,DUPMC_HTTPAsyncCallback},
    {DUPM_EV_PROP_LISTENER_REG,DUPMC_NotifyPropInfoRegistered},
    {DUPM_EV_ON_DEMAND_SYNC_PROP_REQ,DUPMC_HandleOnDemandRequestForSyncProp},
    {DUPM_EV_SAC_UP, DUPMC_SACEstablished},
    {DUPM_EV_SAC_DOWN, DUPMC_SACDown},
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
    {DUPM_EV_HANDLE_UPDATE_NOTIFICATION,DUPMC_HandleUpdateNotification},
#endif
#endif
#ifdef ENABLE_DUPM_CMDC_AGENT
    {DUPM_EV_HANDLE_CMDC_RESPONSE,DUPMC_HandleCMDCResponse},
    {DUPM_EV_SET_SMART_CARD_INFO,DUPM_HandleSmartCardStatusInfo},
#endif /* ENABLE_DUPM_CMDC_AGENT */

    {DUPM_EV_INVALID,NULL}
};

/******************************************************************************
 *  Function Name :DUPM_PostEvent
 *****************************************************************************/
 /*!
 *  \brief        : Post events to DUPM queue.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS DUPM_PostEvent(PL_DUPM_TASK_MSG *msg)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_PostEvent","Posting msg for event:%d, payload: %#X",
                                                                 msg->event,msg->payload));

    status = SYSTEMITC_API_PostEvent(&f_dupm_ev_queue,(ULONG)msg->event,
                                     (void *)msg,sizeof(*msg));
    return status;
}

static void FreeRequestFromRequestList(DUPM_API_HANDLE request_handle)
{
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    /*Find the request node in the request pool to see if the request is still valid*/
    node = SYSTEMUTIL_DLIST_Find(f_dupm_request_list,(const void *)request_handle,DUPM_MatchResponseWithRequestNode);
    if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /*Remove the node from the request list*/
        SYSTEMUTIL_DLIST_Remove(f_dupm_request_list,node);

        /*Destroy the node*/
        SYSTEMUTIL_DLIST_NodeDestroy(node);
    }
}

static STATUS DUPM_SendPropertyRequest(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = NOT_OK;
    DUPM_API_PROPERTY_INFO *property_info = NULL;
    DUPM_API_HANDLE request_handle;
    uint32_t prop_idx = 0;
    DUPM_CLIENT_REQUEST_NODE *request_node;
    DUPM_REQUEST_SERVER_TYPE req_server_type = DUPM_REQUEST_SERVER_TYPE_UNDEF;
    UBYTE prop_req_mode;

    DUPM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"DUPM_SendPropertyRequest","Entry. Payload address: %#X",msg->payload));

    request_node = msg->payload;
    prop_req_mode = request_node->prop_req_mode;
    property_info = request_node->property_request;
    request_handle = request_node->request_handle;

    /*Go through all the properties in the list and request to the required server for the
      information*/
    for(;prop_idx < request_node->num_of_prop_requested;prop_idx++,property_info++)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendPropertyRequest","Requested property: %d prop_req_mode [%x]",property_info->type,prop_req_mode));
        switch(property_info->type)
        {
#ifdef ENABLE_DUPMC
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
                req_server_type = DUPM_REQUEST_SERVER_TYPE_DUPM;
                break;
#endif
#ifdef ENABLE_DUPM_CMDC_AGENT
            case DUPM_API_PROPERTY_USER_RATING:
            case DUPM_API_PROPERTY_USER_RATING_POST:
                req_server_type = DUPM_REQUEST_SERVER_TYPE_CMDC;
                break;
#endif
            default:
                break;
        }

        /*Send the request for every property if the URL is formed properly*/
        switch(req_server_type)
        {
#ifdef ENABLE_DUPMC
            case DUPM_REQUEST_SERVER_TYPE_DUPM:
                /*If the property request is not 'only SYNC mode' the property informations will be filled from cache.
                  Making the status as OK as the request is not sent to the server thus simulating the status as success*/
                status = OK;
                if((prop_req_mode == DUPM_SYNC_MODE_REQUEST) || (prop_req_mode & DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST))
                {
                    status = DUPMC_SendHTTPRequest(property_info->type,request_handle);
                }
                break;
#endif
#ifdef ENABLE_DUPM_CMDC_AGENT
            case DUPM_REQUEST_SERVER_TYPE_CMDC:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendPropertyRequest","Sending request to CMDC, Request handle: %#X",
                                                                                       request_handle));
                status = DUPM_SendRequestToCMDC(property_info,request_handle);
                break;
#endif
            default:
                break;
        }

#ifdef ENABLE_DUPMC
        if(status != OK)
        {
            HandleDUPMResponse(property_info->type,request_handle,NULL,0,0);
            status = OK;
        }
#endif
    }

    if(status != OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendPropertyRequest","Freeing the request node memory as the request has failed"));
        /*Remove request from the request list*/
        FreeRequestFromRequestList(request_node->request_handle);
        /*Free the request node*/
        FreeRequestNodeMemory(request_node);
    }
    return status;
}

static BOOLEAN IsPayloadValid(PL_DUPM_TASK_MSG *msg)
{
    BOOLEAN IsValid = FALSE;
    switch(msg->event)
    {
        case DUPM_EV_NU_NEW_IP:
        case DUPM_EV_NU_CARRIER_LOST:
        case DUPM_EV_POLL_PROPERTY_INFO:
        case DUPM_EV_RETRY_PROPERTY_INFO:
        case DUPM_EV_TRIGGER_PROPERTY_INFO_CACHE_REQUEST:
        case DUPM_EV_SAC_UP:
        case DUPM_EV_SAC_DOWN:
            if(msg->payload == NULL)
            {
                IsValid = TRUE;
            }
            break;
        case DUPM_EV_PROPERTY_INFO_REQUEST:
        case DUPM_EV_SET_PROPERTY_LISTENER:
        case DUPM_EV_SET_UPM_SERVER_INFO:
        case DUPM_EV_HANDLE_CMDC_RESPONSE:
        case DUPM_EV_HTTP_WRITE_CB:
        case DUPM_EV_HTTP_ASYNC_RESP_CB:
        case DUPM_EV_PROP_LISTENER_REG:
        case DUPM_EV_SET_SMART_CARD_INFO:
        case DUPM_EV_ON_DEMAND_SYNC_PROP_REQ:
        case DUPM_EV_HANDLE_UPDATE_NOTIFICATION:
            if(msg->payload != NULL)
            {
                IsValid = TRUE;
            }
            break;
        default:
            break;
    }
    return IsValid;
}

void *DUPM_Task(void *p_payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PL_DUPM_TASK_MSG msg = {DUPM_EV_INVALID,NULL};
#ifdef ENABLE_LP64_SUPPORT	
    size_t read_msg_size;
    uintptr_t event = DUPM_EV_INVALID;
#else
    uint32_t read_msg_size;
    DUPM_TASK_EVENT event = DUPM_EV_INVALID;
#endif
    DUPM_EV_HANDLER *handler = f_dupm_event_handler;
    UBYTE handler_idx = 0;

#ifdef ENABLE_DUPMC
    /*Initialize the DUPM client*/
    status = DUPMC_Init();
    if(status != SYSTEM_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","DUPMC Init failed"));
        return NULL;
    }
#endif

#ifdef ENABLE_DUPM_CMDC_AGENT
    /*Initialise CMDC*/
    status = DUPM_InitCMDC();
    if(!SYSTEM_STATUS_IS_OK(status))
    {
#ifdef ENABLE_DUPMC
        DUPMC_Term();
#endif
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","CMDC Init failed"));
        return NULL;
    }
#endif

    /*Run the thread pending on the DUPM queue*/
    for(;;)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","Pending on UPM Queue"));
        /*Pend on the dupm queue*/
        status = SYSTEMITC_API_PendEvent(&f_dupm_ev_queue,SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","Received a msg on UPM Queue"));
            /*Initialize the msg structure before reading messages*/
            read_msg_size = sizeof(msg);
            msg.event = DUPM_EV_INVALID;
            msg.payload = NULL;
            handler_idx = 0;
            /*Some event received in DUPM queue. So read it*/
#ifdef ENABLE_LP64_SUPPORT			
            status = SYSTEMITC_API_ReadEvent(&f_dupm_ev_queue,&event,&msg,&read_msg_size);
#else
            status = SYSTEMITC_API_ReadEvent(&f_dupm_ev_queue,(uint32_t *)&event,&msg,&read_msg_size);
#endif
        }

        if(SYSTEM_STATUS_IS_OK(status) && VALID_DUPM_EVENT(event))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","Received msg for event:%d",event));
            while((handler[handler_idx].event != event)&&(handler[handler_idx].event != DUPM_EV_INVALID)){handler_idx++;}
            if((handler[handler_idx].event != DUPM_EV_INVALID)&&(IsPayloadValid(&msg)))
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","Found Handler. Calling handler..."));
                handler[handler_idx].event_handler(&msg);
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Task","No handler found. Ignoring ..."));
            }
        }
    }
}

#ifdef ENABLE_DUPM_CMDC_AGENT
static STATUS DUPM_HandleSmartCardStatusInfo(PL_DUPM_TASK_MSG *msg)
{
    PL_DUPM_SC_INFO *pl_dupm_sc_info;
    STATUS status = NOT_OK;

    pl_dupm_sc_info = (PL_DUPM_SC_INFO*)(msg->payload);

    status = DUPM_HandleSmartCardInfo(&(pl_dupm_sc_info->dupm_card_info));

    DUPMC_FREE(pl_dupm_sc_info);

    return status;
}
#endif /* ENABLE_DUPM_CMDC_AGENT */

