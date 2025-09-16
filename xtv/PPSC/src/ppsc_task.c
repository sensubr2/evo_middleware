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
*  Task/Module Name  : PPSC
*  File Name         : ppsc_task.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the implementation for the PPSC task.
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
#include "memman.h"
#include "diag_log.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_task.h"
#include "ppsc_int.h"
#include "ppsc_http.h"
#include "ppsc_encoder.h"
#include "ppsc_init.h"
#include "ppsc_store.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define PPSC_CFG_FILE_GENERIC_CONFIG_SECTION      "PPSC_GENERIC_CONFIG"     /* Generic config section of PPSC Config file  */
#define PPSC_CFG_GENERIC_CONFIG_SOURCE_TYPE       "SOURCE_TYPE"             /* Source type PPSC generic config. 
                                                                               Source type header is used in PPS for identifying 
                                                                               request device. Source type for STBs with SI from 
                                                                               Broadcast(DVB event reference based) should use 'evo'
                                                                               and Source type for STBs using SI from CMDC(content id 
                                                                               & instance id based) should use 'uhe'.*/
#define PPSC_CFG_GENERIC_CONFIG_SECURITY_MODE     "SECURITY_MODE"           /* Security mode PPSC generic config */
#define PPSC_DEFAULT_SOURCE_TYPE                  "CPE"                     /* Default value 'CPE' of Source type header */

#define VALID_PPSC_EVENT(event)           ((event > PPSC_EV_INVALID) && (event < PPSC_EV_MAX))

static PPSC_INT_STATUS PPSC_PerformRequest(void *payload);
static PPSC_INT_STATUS PPSC_DestroyRequest(void *payload);
static PPSC_INT_STATUS PPSC_SetConfigInfoParams(void *payload);
static PPSC_INT_STATUS PPSC_DestroyResponse(void *payload);
static PPSC_INT_STATUS PPSC_CancelRequest(void *payload);
static PPSC_INT_STATUS ReadConfigParams(void);
static PPSC_INT_STATUS ClearConfigParams(void);
static void PPSC_FreeRequestNodeMemory(PPS_CLIENT_REQUEST_NODE *request_node);
static void PPSC_FreeRequestFromRequestList(PPSC_API_REQUEST_HANDLE request_handle);

PPSC_CONFIG_FILE_INFO   g_ppsc_cfg_file_info = {{0}, HTTP_API_SECURITY_MODE_CLEAR_SCHEME};

/*Static defines*/
SYSTEMUTIL_DLIST_List_t g_ppsc_request_list;

/*externs*/
extern SYSTEMITC_API_QUEUE g_ppsc_ev_queue;
extern SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t g_ppsc_http_response_list;
extern HTTP_API_ASYNC_Handle_t *g_ppsc_http_async_queue_hdl;

static PPSC_EV_HANDLER f_ppsc_event_handler[] =
{
    {PPSC_EV_PERFORM_REQUEST,PPSC_PerformRequest},
    {PPSC_EV_DESTROY_REQUEST,PPSC_DestroyRequest},
    {PPSC_EV_HTTP_WRITE_CB,PPSC_HTTPDataReceived},
    {PPSC_EV_HTTP_ASYNC_RESP_CB,PPSC_HTTPAsyncCallback},
    {PPSC_EV_SET_CONFIG_PARAMS, PPSC_SetConfigInfoParams},
    {PPSC_EV_DESTROY_RESPONSE, PPSC_DestroyResponse},
    {PPSC_EV_CANCEL_REQUEST, PPSC_CancelRequest},
    {PPSC_EV_INVALID,NULL}
};

/*******************************************************************************
 *  Function Name : PPSC_PostEvent
 *  Description   : Posts an event to PPSC Task Queue
 *
 *  Parameters    : [in] msg => Message containg the event which needs to be posted
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK => Message posted successfully
 *                  SYSTEM_STATUS_NOT_OK => Message posting failed
 ******************************************************************************/
SYSTEM_STATUS PPSC_PostEvent(PL_PPSC_TASK_MSG *msg)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent(&g_ppsc_ev_queue,(msg->event),
                                     msg->payload,msg->payload_size);
#else
    status = SYSTEMITC_API_PostEvent(&g_ppsc_ev_queue,(uint32_t)(msg->event),
                                     msg->payload,msg->payload_size);
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_FreeRequestFromRequestList
 *  Description   : Frees the request node from the request list
 *
 *  Parameters    : [in] request_handle => Request handle to identify the request node
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_FreeRequestFromRequestList(PPSC_API_REQUEST_HANDLE request_handle)
{
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    /*Find the request node in the request pool to see if the request is still valid*/
    node = SYSTEMUTIL_DLIST_Find(g_ppsc_request_list,(const void *)request_handle,PPSC_MatchResponseWithRequestNode);
    if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /*Remove the node from the request list*/
        SYSTEMUTIL_DLIST_Remove(g_ppsc_request_list,node);

        /*Destroy the node*/
        SYSTEMUTIL_DLIST_NodeDestroy(node);
    }
}

/*******************************************************************************
 *  Function Name : PPSC_FreeRequestNodeMemory
 *  Description   : Frees the memory allocated in the request node
 *
 *  Parameters    : [in] request_node => Request node
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_FreeRequestNodeMemory(PPS_CLIENT_REQUEST_NODE *request_node)
{
    /*Free the request node*/
    switch(request_node->req_params.request_type)
    {
        case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
            if (NULL != request_node->req_params.request.booking_request)
            {
                 PPSC_FreeBookingRequest(request_node->req_params.request.booking_request);
            }
            break;

        case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
            if (NULL != request_node->req_params.request.update_request)
            {
                PPSC_FreeUpdateRequestData(request_node->req_params.request.update_request);
            }
            break;

        case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            if (NULL != request_node->req_params.request.delete_request)
            {
                 PPSC_FreeDeleteRequestData(request_node->req_params.request.delete_request);
            }
            break;

        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            if (NULL != request_node->req_params.request.query_planner_request)
            {
                PPSC_FreeQueryPlannerRequestData(request_node->req_params.request.query_planner_request);
            }
            break;

        case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
            if (NULL != request_node->req_params.request.personal_catalog_item_request)
            {
                PPSC_FreePersonalCatalogItemRequestData(request_node->req_params.request.personal_catalog_item_request);
            }
            break;

        case PPSC_API_REQUEST_TYPE_GET_PVRS:
        if (NULL != request_node->req_params.request.get_pvr_request)
        {
            PPSC_FreeGetPVRRequestData(request_node->req_params.request.get_pvr_request);
        }
        break;

        default:
            break;
    }

    if(NULL != request_node->request_body)
    {
        PPSC_FREE(request_node->request_body);
        request_node->request_body = NULL;
    }

    PPSC_FREE(request_node);
}

/*******************************************************************************
 *  Function Name : PPSC_CancelRequest
 *  Description   : Cancel ongoing PPSC request and removes response node.
 *
 *  Parameters    : [in] payload => Payload containing the request handle to identify
 *                                  the request node
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request cancelled successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request not cancelled
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_CancelRequest(void *payload)
{
    PPSC_INT_STATUS              status = PPSC_INT_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE      request_handle = (PPSC_API_REQUEST_HANDLE)payload;
    PPS_CLIENT_REQUEST_NODE      *request_node = NULL;
    PPSC_REQUEST_STATE           req_state;
    SYSTEM_STATUS                http_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t  list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    PPSC_FN_ENTRY("PPSC_CancelRequest");

    PPSC_DBG_INFO(("Request handle: %lu",request_handle));

    list_node = IsValidRequestHandle(request_handle);

    if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(list_node);

        if (NULL != request_node)
        {
            req_state = PPSC_GetRequestState(request_node);

            if (req_state == PPSC_REQUEST_STATE_AWAITING_RESP)
            {
                if (NULL != request_node->http_session_handle)
                {
                    http_status = HTTP_API_ASYNC_CancelDownload(g_ppsc_http_async_queue_hdl,
                                                                request_node->http_session_handle);

                    if (HTTP_API_E_OK != http_status)
                    {
                        PPSC_DBG_ERROR(("HTTP_API_ASYNC_CancelDownload failed status 0x%x", http_status));
                    }
                    else
                    {
                        /*
                            Free of the response node and removal a request node from the request list
                            is done once HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED event is called.
                        */
                        PPSC_RequestMutexLock();
                        status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_AWAITING_CANCEL);
                        PPSC_RequestMutexUnlock();
                    }
                }
                request_node->client_user_tag = PPSC_INVALID_USER_TAG;
            }
            else if (PPSC_REQUEST_STATE_AWAITING_CANCEL != req_state)
            {
                PPSC_RequestMutexLock();
                status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_CANCELLED);
                PPSC_RequestMutexUnlock();
            }
            else
            {
                status = PPSC_INT_STATUS_OK;
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Request node is not valid"));
        }
    }
    else
    {
        PPSC_DBG_ERROR(("Invalid Request handle"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DestroyRequest
 *  Description   : Removes a request node from the request list and frees all
 *                  the allocated memory from the request node
 *
 *  Parameters    : [in] payload => Payload containing the request handle to identify
 *                                  the request node
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request node destroyed successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request node not destroyed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_DestroyRequest(void *payload)
{
    PPSC_INT_STATUS              status = PPSC_INT_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE      request_handle = (PPSC_API_REQUEST_HANDLE)payload;
    PPS_CLIENT_REQUEST_NODE      *request_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t  list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPSC_REQUEST_STATE           req_state = PPSC_REQUEST_STATE_IDLE;

    PPSC_FN_ENTRY("PPSC_DestroyRequest");

    PPSC_DBG_INFO(("Request handle: %lu",request_handle));

    list_node = IsValidRequestHandle(request_handle);

    if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(list_node);

        if (NULL != request_node)
        {
            status = PPSC_CancelRequest(payload);

            if ((PPSC_INT_STATUS_OK != status) && (NULL != request_node->http_session_handle))
            {
                HTTP_API_SessionDestroy(request_node->http_session_handle);
                request_node->http_session_handle = NULL;
            }

            PPSC_RequestMutexLock();
            status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_AWAITING_DESTROY);
            PPSC_RequestMutexUnlock();
            /*
                In case of PPSC_REQUEST_STATE_AWAITING_DESTROY state,
                free of the response node and removal a request node from the request list
                is done once HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED event is called.
            */
            if (PPSC_INT_STATUS_OK != status)
            {
                PPSC_FreeHTTPResponse(request_node->request_handle);
                status = PPSC_RemoveRequestAndFreeRequestNode(request_node);
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Request node is not valid"));
        }
    }
    else
    {
        PPSC_DBG_ERROR(("Invalid Request handle"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_RemoveRequestAndFreeRequestNode
 *  Description   : Removes a request node from the request list and
 *                  frees all the allocated memory from the request node.
 *
 *  Parameters    : [in] request_node => the request node
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request node destroyed successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request node not destroyed
 ******************************************************************************/
PPSC_INT_STATUS PPSC_RemoveRequestAndFreeRequestNode(PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_INT_STATUS              status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_RemoveRequestAndFreeRequestNode");

    PPSC_RequestMutexLock();
    status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_IDLE);
    PPSC_RequestMutexUnlock();
    PPSC_FreeRequestFromRequestList(request_node->request_handle);
    PPSC_FreeRequestNodeMemory(request_node);

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DestroyResponse
 *  Description   : frees the allocated memory associated with json response
 *
 *  Parameters    : [in] payload => Payload containing the json response pointer
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Response node destroyed successfully
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_DestroyResponse(void *payload)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;

    PPSC_FREE(payload);

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_PerformRequest
 *  Description   : Performs the request passed in payload
 *
 *  Parameters    : [in] payload => Payload containing the request handle to identify
 *                                  the request node and to process the request
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request processed successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request not processed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_PerformRequest(void *payload)
{
    PPSC_INT_STATUS              status = PPSC_INT_STATUS_NOT_OK;
    PPSC_PERFORM_REQ_PAYLOAD     *req_payload = (PPSC_PERFORM_REQ_PAYLOAD *)payload;
    PPSC_REQUEST_STATE           req_state = PPSC_REQUEST_STATE_IN_PROGRESS;
    PPSC_API_RESPONSE            response;
    PPS_CLIENT_REQUEST_NODE      *request_node = NULL;
    PPSC_API_ERROR_INFO          error_info;
    SYSTEMUTIL_DLIST_ListNode_t  list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    PPSC_FN_ENTRY("PPSC_PerformRequest");

    PPSC_DBG_INFO(("Request handle: %lu",req_payload->request_handle));

    list_node = IsValidRequestHandle(req_payload->request_handle);

    if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(list_node);

        if (NULL != request_node)
        {
            PPSC_RequestMutexLock();
            status = PPSC_SetRequestState(request_node,req_state);
            PPSC_RequestMutexUnlock();

            if (PPSC_INT_STATUS_OK == status)
            {
                /* initialize state to FAILED */
                req_state = PPSC_REQUEST_STATE_FAILED;

                request_node->client_user_tag = req_payload->user_tag;
                request_node->client_res_cb = req_payload->listener;

                if (request_node->request_body)
                {
                    PPSC_FREE(request_node->request_body);
                    PPSC_DBG_INFO(("Freeing the provious request body."
                                   "This is happening as the same request handle is being used for multiple request"));
                }

                /* Reading Request parameters under mutex protection(sync). */
                PPSC_RequestMutexLock();
                status = PPSC_FrameHTTPRequestBody(&request_node->req_params,&(request_node->request_body));
                PPSC_RequestMutexUnlock();

                if (status == PPSC_INT_STATUS_OK)
                {
                    status = PPSC_SendHTTPRequest(request_node);

                    if (status != PPSC_INT_STATUS_OK)
                    {
                        PPSC_DBG_INFO(("Failed in sending request"));
                    }
                    else
                    {
                        req_state = PPSC_REQUEST_STATE_AWAITING_RESP;
                        PPSC_DBG_INFO(("Setting request state to AWAITING_RESP, status: %d",status));
                    }
                }
                else
                {
                    PPSC_DBG_INFO(("HTTP Body Framing failed"));
                }

                PPSC_RequestMutexLock();
                status = PPSC_SetRequestState(request_node,req_state);
                PPSC_RequestMutexUnlock();
            }

            /* Incase of failure, notify client */
            if (status != PPSC_INT_STATUS_OK)
            {
                /*Call the response listener to notify that the request has failed*/
                error_info.error_status = PPSC_API_ERROR_STATUS_INTERNAL_ERROR;
                response.request_handle = request_node->request_handle;
                response.request_type = request_node->req_params.request_type;
                response.status = PPSC_API_STATUS_REQUEST_FAILED;
                response.user_data = req_payload->user_tag;
                response.response_info.error_info = &error_info;

                req_payload->listener(&response);
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Request node is not valid"));
        }
    }
    else
    {
        PPSC_DBG_ERROR(("Invalid Request handle"));
    }

    PPSC_FREE(payload);

    return status;
}

/*******************************************************************************
 *  Function Name : IsPayloadValid
 *  Description   : Checks the validity of the payload based on the event posted
 *
 *  Parameters    : [in] msg => Message containing the posted event and the payload
 *  Changes       :
 *  Returns       : true => Posted message is valid
 *                  false => Posted message is invalid
 ******************************************************************************/
static bool IsPayloadValid(PL_PPSC_TASK_MSG *msg)
{
    bool IsValid = false;

    switch(msg->event)
    {
        case PPSC_EV_DESTROY_REQUEST:
        case PPSC_EV_PERFORM_REQUEST:
        case PPSC_EV_HTTP_WRITE_CB:
        case PPSC_EV_HTTP_ASYNC_RESP_CB:
        case PPSC_EV_SET_CONFIG_PARAMS:
        case PPSC_EV_DESTROY_RESPONSE:
        case PPSC_EV_CANCEL_REQUEST:
            if(msg->payload != NULL)
            {
                IsValid = true;
            }
            break;
        default:
            break;
    }
    return IsValid;
}


/*******************************************************************************
 *  Function Name : PPSC_Task
 *  Description   : Main function for the PPSC Task. It process the events posted
 *                  to the PPSC queue by handling them with the corresponding event
 *                  handlers
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void *PPSC_Task(void *p_payload)
{
    SYSTEM_STATUS     status = SYSTEM_STATUS_NOT_OK;
    PL_PPSC_TASK_MSG  msg = {PPSC_EV_INVALID,NULL,0};
    PPSC_EV_HANDLER   *handler = f_ppsc_event_handler;
    PPSC_INIT_LEVEL   init_level = PPSC_INIT_LEVEL_REQUEST_LIST;
    uint8_t           handler_idx = 0;

    PPSC_FN_ENTRY("PPSC_Task");

    status = ReadConfigParams();

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        PPSC_DBG_ERROR(("Failed to read config file - status 0x%x", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = PPSC_InitialiseHTTP()))
    {
        PPSC_DBG_ERROR(("Failed to Initialise HTTP - status 0x%x", status));
    }
    else
    {
        PPSC_RequestMutexLock();
        init_level = PPSC_INIT_LEVEL_DONE;
        PPSC_SetInitLevel(init_level);
        PPSC_RequestMutexUnlock();
    }

    /*Run the thread pending on the PPSC queue*/
    for(;;)
    {
        PPSC_DBG_INFO(("Pending on PPSC Queue"));
        /*Pend on the ppsc queue*/
        status = SYSTEMITC_API_PendEvent(&g_ppsc_ev_queue,SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            PPSC_DBG_INFO(("Received a msg on PPSC Queue"));
            /*Initialize the msg structure before reading messages*/
            msg.payload_size = sizeof(void *);
            handler_idx = 0;
            /*Some event received in PPSC queue. So read it*/
#ifdef ENABLE_LP64_SUPPORT
            status = SYSTEMITC_API_ReadEvent(&g_ppsc_ev_queue,&(msg.event),&(msg.payload),&(msg.payload_size));
#else
            status = SYSTEMITC_API_ReadEvent(&g_ppsc_ev_queue,(uint32_t *)&(msg.event),&(msg.payload),&(msg.payload_size));
#endif
        }

        if(SYSTEM_STATUS_IS_OK(status) && VALID_PPSC_EVENT(msg.event))
        {
            PPSC_DBG_INFO(("Received msg for event: %d",msg.event));
            while((handler[handler_idx].event != msg.event)&&(handler[handler_idx].event != PPSC_EV_INVALID)){handler_idx++;}
            if((handler[handler_idx].event != PPSC_EV_INVALID)&&(IsPayloadValid(&msg)))
            {
                PPSC_DBG_INFO(("Found Handler. Calling handler..."));
                handler[handler_idx].event_handler(msg.payload);
            }
            else
            {
                PPSC_DBG_INFO(("No handler found. Ignoring ..."));
            }
        }
    }

    ClearConfigParams();
}

/*******************************************************************************
 *  Function Name : PPSC_SetConfigInfoParams
 *  Description   : Set Config info params with PPSC store.
 *
 *  Parameters    : [in]payload => payload containg callback and its parameters
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Set given successfully
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_SetConfigInfoParams(void *payload)
{
    PPSC_INT_STATUS          l_status = PPSC_INT_STATUS_OK;
    uint32_t                 l_index = 0U;
    PPSC_API_CONFIG_INFO     *l_config_info = (PPSC_API_CONFIG_INFO *)payload;

    PPSC_FN_ENTRY("PPSC_SetConfigInfoParams");

    if (NULL != l_config_info)
    {
        for (l_index = 0U;l_index < l_config_info->no_of_params;l_index++)
        {
            l_status = PPSC_StoreConfigInfo(&(l_config_info->config_info_params[l_index]));

            if (PPSC_INT_STATUS_OK != l_status)
            {
                PPSC_DBG_ERROR(("Failed to store config info param %lu", l_config_info->config_info_params[l_index].param_type));
                break;
            }
        }

        (void)PPSC_DestroyConfigInfoParams(l_config_info->config_info_params,
                                           l_config_info->no_of_params);
        PPSC_FREE(l_config_info);
    }

    return l_status;
}

/*******************************************************************************
 *  Function Name : ReadConfigParams
 *  Description   : Read Config info params from PPSC config file.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => config read successfully
 *                  PPSC_INT_STATUS_NOT_OK => failed to read config
 ******************************************************************************/
static PPSC_INT_STATUS ReadConfigParams(void)
{
    SYSTEM_STATUS        status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS        cfg_file_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE  cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t             src_type_len = PPSC_MAX_SOURCE_TYPE_LEN;

    PPSC_FN_ENTRY("ReadConfigParams");

    cfg_file_status = SYSTEMCONFIG_OpenFile(PPSC_CONFIG_FILE,&cfg_handle);

    if (SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        status = PPSC_INT_STATUS_OK;
        cfg_file_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                                PPSC_CFG_FILE_GENERIC_CONFIG_SECTION,
                                                PPSC_CFG_GENERIC_CONFIG_SOURCE_TYPE,
                                                (uint32_t *)&src_type_len,
                                                (char *)&(g_ppsc_cfg_file_info.source_type[0]));

        if (SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            PPSC_DBG_INFO(("source type: %s",g_ppsc_cfg_file_info.source_type));
        }
        else
        {
            strcpy((char *)&(g_ppsc_cfg_file_info.source_type[0]), PPSC_DEFAULT_SOURCE_TYPE);
            PPSC_DBG_ERROR(("Failed to get source type [%s]", PPSC_CFG_GENERIC_CONFIG_SOURCE_TYPE));
        }

        cfg_file_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                       PPSC_CFG_FILE_GENERIC_CONFIG_SECTION,
                                                       PPSC_CFG_GENERIC_CONFIG_SECURITY_MODE,
                                                       (uint32_t *)&(g_ppsc_cfg_file_info.security_mode));

        if (SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            PPSC_DBG_INFO(("security_mode: %lu",g_ppsc_cfg_file_info.security_mode));
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to get security_mode [%s]", PPSC_CFG_GENERIC_CONFIG_SECURITY_MODE));
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        PPSC_DBG_FATAL(("Config file open failed 0x%x", cfg_file_status));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ClearConfigParams
 *  Description   : Clear Config info params which were read from PPSC config file.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => cleared config successfully
 ******************************************************************************/
static PPSC_INT_STATUS ClearConfigParams(void)
{
    SYSTEM_STATUS   status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("ClearConfigParams");

    memset(g_ppsc_cfg_file_info.source_type, 0x00, PPSC_MAX_SOURCE_TYPE_LEN);
    g_ppsc_cfg_file_info.security_mode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;

    return status;
}

