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
*  File Name         : ppsc_int.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the implementations of functions for internal
*                      working of PPS client
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/* Standard includes */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "memman.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_json.h"
#include "systemutil_dlist.h"
#include "http_api_async.h"
#include "systemitc_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
/* API includes */
#include "ppsc_api.h"

/* Internal includes */
#include "ppsc_int.h"
#include "ppsc_task.h"
#include "ppsc_http.h"
#include "ppsc_init.h"
#include "ppsc_store.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*Externs*/
extern SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t g_ppsc_request_list;

/* Below codes are mapped to HTTP Code field of PPS Error Codes table in 3254 spec */
#define PPSC_ERROR_CODE_STRING                         "code"       /* Code item name of PPS Json Error response */
#define PPSC_HTTP_CODE_OK                              (200)        /* HTTP response code for successful operation */
#define PPSC_HTTP_CODE_CREATED                         (201)        /* HTTP response code for object creation */
#define PPSC_HTTP_CODE_ACCEPTED                        (202)        /* HTTP response code for request acceptance */
#define PPSC_HTTP_CODE_BAD_REQUEST                     (400)        /* HTTP response code for bad request */
#define PPSC_HTTP_CODE_FORBIDDEN                       (403)        /* HTTP response code for forbidden operation */
#define PPSC_HTTP_CODE_NOT_FOUND                       (404)        /* HTTP response code for object not found */
#define PPSC_HTTP_CODE_INVALID_ACCEPT_HEADER           (406)        /* HTTP response code for invalid accept header */
#define PPSC_HTTP_CODE_INTERNAL_SERVER_ERROR           (500)        /* HTTP response code for internal server error */
#define PPSC_HTTP_CODE_NOT_IMPLEMENTED                 (501)        /* HTTP response code for not implemented service */
#define PPSC_HTTP_CODE_SERVICE_UNAVAILABLE             (503)        /* HTTP response code for service unavailability */
#define PPSC_HTTP_CODE_TRANSACTION_TIMEOUT             (601)        /* HTTP response code for Transaction timeout warning */
#define PPSC_HTTP_CODE_MISSING_METADATA                (701)        /* HTTP response code for missing metadata warning */
 
/* Below codes are mapped to ERROR Code field of PPS Error Codes table in 3254 spec */
#define PPSC_ERROR_CODE_001                            (001)        /* PPS error code for 001 */
#define PPSC_ERROR_CODE_002                            (002)        /* PPS error code for 002 */
#define PPSC_ERROR_CODE_003                            (003)        /* PPS error code for 003 */
#define PPSC_ERROR_CODE_004                            (004)        /* PPS error code for 004 */
#define PPSC_ERROR_CODE_005                            (005)        /* PPS error code for 005 */
#define PPSC_ERROR_CODE_006                            (006)        /* PPS error code for 006 */

/* Below codes are mapped to SUB ERROR Code field of PPS Error Codes table in 3254 spec */
#define PPSC_SUB_ERROR_CODE_001                        (001)        /* PPS sub error code for 001 */
#define PPSC_SUB_ERROR_CODE_002                        (002)        /* PPS sub error code for 002 */
#define PPSC_SUB_ERROR_CODE_003                        (003)        /* PPS sub error code for 003 */
#define PPSC_SUB_ERROR_CODE_004                        (004)        /* PPS sub error code for 004 */
#define PPSC_SUB_ERROR_CODE_005                        (005)        /* PPS sub error code for 005 */

static int32_t RequestHandleMatch(const void *req_node,const void *req_hdl);
static void UpdateErrorStatusForForbiddenError(uint16_t                 error_code,
                                               uint16_t                 sub_error_code,
                                               PPSC_API_ERROR_STATUS    *error_status);
static PPSC_INT_STATUS ParseAndUpdateErrorResponseInfo(PPSC_API_RESPONSE    *response,
                                                       uint8_t              *body_buffer);

static PPSC_INT_STATUS DecodeAddBookingResponse(uint8_t *header_buffer,PPSC_API_RESPONSE *response);

static PPSC_INT_STATUS DecodeResponse(PPS_CLIENT_REQUEST_NODE *req_node,uint8_t **body_buffer,
                             uint32_t response_size,uint8_t *header_buffer,uint32_t responseCode,PPSC_API_RESPONSE *response);

static PPSC_API_STATUS ConvertResponseCode(PPSC_API_REQUEST_TYPE req_type, uint32_t http_code,
                                           HTTP_API_ASYNC_Event_t http_async_resp_evt, PPSC_INT_STATUS resp_dec_status); 

static void FreeClientResponseLocator(PPSC_API_CONTENT_IDENTIFIER *locator);

static void FreeClientErrorResponseInfo(PPSC_API_ERROR_INFO *error_info);

static void PPSC_FreeSysLocContentIDList(PPSC_API_CONTENT_IDENTIFIER_LIST *content_id_list);

#ifdef PPSC_ERROR_MOCK_ENABLED
SYSTEM_STATUS MOCK_HTTP_API_GetInfo(uint8_t             **body_buffer,
                                    uint32_t            *http_code_info);
#endif

SYSTEMUTIL_THR_Mutex_t ppsc_req_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/*******************************************************************************
 *  Function Name : PPSC_RequestMutexLock
 *  Description   : This function is used to lock PPSC request mutex.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_RequestMutexLock(void)
{
    SYSTEMUTIL_THR_MutexLock(&ppsc_req_mutex);
}


/*******************************************************************************
 *  Function Name : PPSC_RequestMutexUnlock
 *  Description   : This function is used to unlock already locked PPSC request mutex.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_RequestMutexUnlock(void)
{
    SYSTEMUTIL_THR_MutexUnlock(&ppsc_req_mutex);
}

/*******************************************************************************
 *  Function Name : PPSC_MatchResponseWithRequestNode
 *  Description   : Matches the response node with the request handle passed. This
 *                  is called from "SYSTEMUTIL_DLIST_Find" to find the matching node
 *
 *  Parameters    : [in] node => Response node
 *                  [in] handle => Request handle
 *  Changes       :
 *  Returns       : 0 => Matching node found else 1
 ******************************************************************************/
int32_t PPSC_MatchResponseWithRequestNode(const void *node,const void *handle)
{
    int32_t returnVal = 1;
    PPSC_API_REQUEST_HANDLE request_handle = 0;
    PPS_CLIENT_REQUEST_NODE *request_node = NULL;

    request_node = (PPS_CLIENT_REQUEST_NODE *)node;
    request_handle = (PPSC_API_REQUEST_HANDLE)handle;
    if (request_node->request_handle == request_handle)
    {
        returnVal = 0;
    }

    return returnVal;
}

/*******************************************************************************
 *  Function Name : PPSC_GetUniqueHandle
 *  Description   : Generates the unique handle for returning as handle
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Request handle
 ******************************************************************************/
uint32_t PPSC_GetUniqueHandle(void)
{
    static uint32_t unique_handle = 0;
    uint32_t ret_handle = 0;

    PPSC_RequestMutexLock();

    do
    {
        ++unique_handle;
        /* Handle shouldn't be Invalid value. */
        if (PPSC_API_INVALID_REQUEST_HANDLE == unique_handle)
        {
            ++unique_handle;
        }
    /* Handle shouldn't be Zero. */
    } while (!unique_handle);
    ret_handle = unique_handle;

    PPSC_RequestMutexUnlock();

    return ret_handle;
}

/*******************************************************************************
 *  Function Name : PPSC_SetRequestState
 *  Description   : Sets the request state for a particular request node. This function
 *                  first checks if the requested state can be set to the request node
 *                  based on the current state of the request.
 *
 *  Parameters    : [in] request_node => Request node
 *                  [in] req_state => Request state
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => If the state of the request node is changed
 *                  PPSC_INT_STATUS_NOT_OK => If the state change is not possible
 ******************************************************************************/
PPSC_INT_STATUS PPSC_SetRequestState(PPS_CLIENT_REQUEST_NODE *request_node,PPSC_REQUEST_STATE req_state)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_SetRequestState");

    PPSC_DBG_INFO(("Requested state: %d, Current state: %d",req_state,request_node->req_state));

    switch (req_state)
    {
        case PPSC_REQUEST_STATE_RESP_RECVD:
            if (request_node->req_state == PPSC_REQUEST_STATE_AWAITING_RESP)
            {
                request_node->req_state = req_state;
                status = PPSC_INT_STATUS_OK;
            }
            break;

        case PPSC_REQUEST_STATE_IN_PROGRESS:
            if (PPSC_REQUEST_STATE_AWAITING_RESP != request_node->req_state)
            {
                request_node->req_state = req_state;
                status = PPSC_INT_STATUS_OK;
            }
            break;

            case PPSC_REQUEST_STATE_AWAITING_DESTROY:
            if (PPSC_REQUEST_STATE_AWAITING_CANCEL == request_node->req_state)
            {
                request_node->req_state = req_state;
                status = PPSC_INT_STATUS_OK;
            }
            break;

            case PPSC_REQUEST_STATE_AWAITING_CANCEL:
            if (PPSC_REQUEST_STATE_AWAITING_RESP == request_node->req_state)
            {
                request_node->req_state = req_state;
                status = PPSC_INT_STATUS_OK;
            }
            break;

        default:
            /*For unhandled cases set should always pass*/
            request_node->req_state = req_state;
            status = PPSC_INT_STATUS_OK;
            break;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_GetRequestState
 *  Description   : Fetches the request state for a particular request node.
 *
 *  Parameters    : [in] request_node => Request node
 *  Changes       :
 *  Returns       : Current request state of the node
 ******************************************************************************/
PPSC_REQUEST_STATE PPSC_GetRequestState(PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_REQUEST_STATE req_state;

    PPSC_RequestMutexLock();
    req_state = request_node->req_state;
    PPSC_RequestMutexUnlock();

    return req_state;
}

/*******************************************************************************
 *  Function Name : PPSC_AddRequest
 *  Description   : Adds the request made by client to the request list and returns
 *                  an unique request handle
 *
 *  Parameters    : [in] req_type => Request type
 *                  [out]request_handle => Unique reuqest handle
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request is added to the request list and
 *                                        an unique request handle is passed
 *                  PPSC_INT_STATUS_NOT_OK => Request is not added
 ******************************************************************************/
PPSC_INT_STATUS PPSC_AddRequest(PPSC_API_REQUEST_TYPE req_type,PPSC_API_REQUEST_HANDLE *request_handle)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPS_CLIENT_REQUEST_NODE *client_request_node = NULL;
    bool is_list_full = false;

    PPSC_FN_ENTRY("PPSC_AddRequest");

    /* Create a node and add it to the list */
    sys_status = SYSTEMUTIL_DLIST_IsFull(g_ppsc_request_list,&is_list_full);
    if (SYSTEM_STATUS_IS_OK(sys_status) && (is_list_full == false))
    {
        PPSC_DBG_INFO(("Adding request to request list"));
        client_request_node = (PPS_CLIENT_REQUEST_NODE *)PPSC_MALLOC(sizeof(PPS_CLIENT_REQUEST_NODE));
    }
    else
    {
        PPSC_DBG_INFO(("Request list full"));
    }

    if (client_request_node != NULL)
    {
        memset(client_request_node,0x0,sizeof(*client_request_node));
        /*Add this node to the request list*/
        sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lNode,g_ppsc_sysutil_context,client_request_node);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            sys_status = SYSTEMUTIL_DLIST_Append(g_ppsc_request_list,lNode);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                *request_handle = PPSC_GetUniqueHandle();
                PPSC_DBG_INFO(("Unique request handle: %d",*request_handle));
                client_request_node->request_handle = *request_handle;
                client_request_node->req_params.request_type = req_type;

                /*Make the request state to IDLE*/
                PPSC_RequestMutexLock();
                PPSC_SetRequestState(client_request_node,PPSC_REQUEST_STATE_IDLE);
                PPSC_RequestMutexUnlock();
                status = PPSC_INT_STATUS_OK;
            }
            else
            {
                SYSTEMUTIL_DLIST_NodeDestroy(lNode);
            }
        }

        if (status != PPSC_INT_STATUS_OK)
        {
            PPSC_FREE(client_request_node);
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ConvertHttpErrorCodeToPPSCErrorStatus
 *  Description   : This function updates PPSC error status information using
 *                  HTTP Error code string.
 *
 *  Parameters    : [in] code_str => HTTP error code string
 *                  [out]error_status => Reference to PPSC error status
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Error status is udpated
 *                  PPSC_INT_STATUS_NOT_OK =>Error status is not udpated
 ******************************************************************************/
PPSC_INT_STATUS PPSC_ConvertHttpErrorCodeToPPSCErrorStatus(
                                                uint8_t                  *code_str,
                                                PPSC_API_ERROR_STATUS    *error_status)
{
    PPSC_INT_STATUS         status = PPSC_INT_STATUS_OK;
    uint16_t                http_code = 0;
    uint16_t                error_code = 0;
    uint16_t                sub_error_code = 0;

    PPSC_FN_ENTRY("PPSC_ConvertHttpErrorCodeToPPSCErrorStatus");

    sscanf((char *)code_str, "PPS.%hu.%hu.%hu",
                                    &http_code,
                                    &error_code,
                                    &sub_error_code);

    PPSC_DBG_INFO(("http code [%u] error code [%u] sub error code [%u]", http_code,
                                                                            error_code,
                                                                            sub_error_code));

    switch (http_code)
    {
        case PPSC_HTTP_CODE_INTERNAL_SERVER_ERROR:
            *error_status = PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR;
            break;

        case PPSC_HTTP_CODE_NOT_IMPLEMENTED:
            *error_status = PPSC_API_ERROR_STATUS_SERVER_NOT_IMPLEMENTED;
            break;

        case PPSC_HTTP_CODE_SERVICE_UNAVAILABLE:
            *error_status = PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE;
            break;

        case PPSC_HTTP_CODE_BAD_REQUEST:
            *error_status = PPSC_API_ERROR_STATUS_BAD_REQUEST;
            break;

        case PPSC_HTTP_CODE_FORBIDDEN:
            UpdateErrorStatusForForbiddenError(error_code, sub_error_code, error_status);
            break;

        case PPSC_HTTP_CODE_NOT_FOUND:
            *error_status = PPSC_API_ERROR_STATUS_RESOURCE_DOES_NOT_EXIST;
            break;

        case PPSC_HTTP_CODE_INVALID_ACCEPT_HEADER:
            *error_status = PPSC_API_ERROR_STATUS_INVALID_ACCEPT_HEADER;
            break;

        case PPSC_HTTP_CODE_TRANSACTION_TIMEOUT:
            *error_status = PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT;
            break;

        case PPSC_HTTP_CODE_MISSING_METADATA:
            *error_status = PPSC_API_ERROR_STATUS_MISSING_METADATA;
            break;

        default:
            break;
    }
    PPSC_DBG_INFO(("error_status %lu", *error_status));

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : UpdateErrorStatusForForbiddenError
 *  Description   : This function updates PPSC error status for forbidden http
 *                  error PPSC_HTTP_CODE_FORBIDDEN (403) depending on PPS error
 *                  code and sub error code.
 *
 *  Parameters    : [in] error_code => Error code of PPS
 *                  [in] error_code => Sub error code of PPS
 *                  [out]error_status => Reference to error status
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void UpdateErrorStatusForForbiddenError(uint16_t                 error_code,
                                               uint16_t                 sub_error_code,
                                               PPSC_API_ERROR_STATUS    *error_status)
{
    PPSC_FN_ENTRY("UpdateErrorStatusForForbiddenError");

    PPSC_DBG_INFO(("error code [%u] sub error code [%u]", error_code,
                                                          sub_error_code));

    switch (error_code)
    {
        case PPSC_ERROR_CODE_001:
            switch(sub_error_code)
            {
                case PPSC_SUB_ERROR_CODE_001:
                    *error_status = PPSC_API_ERROR_STATUS_BOOKING_NOT_AUTHORIZED;
                    break;

                case PPSC_SUB_ERROR_CODE_002:
                    *error_status = PPSC_API_ERROR_STATUS_RECORDING_NOT_AUTHORIZED;
                    break;

                case PPSC_SUB_ERROR_CODE_003:
                    *error_status = PPSC_API_ERROR_STATUS_CHANNEL_NOT_AUTHORIZED;
                    break;

                case PPSC_SUB_ERROR_CODE_004:
                    *error_status = PPSC_API_ERROR_STATUS_DISK_SPACE_CONFLICT_DETECTED;
                    break;

                case PPSC_SUB_ERROR_CODE_005:
                    *error_status = PPSC_API_ERROR_STATUS_TUNER_CONFLICT_DETECTED;
                    break;

                default:
                    *error_status = PPSC_API_ERROR_STATUS_NOT_AUTHORIZED;
                    break;
            }
            break;

        case PPSC_ERROR_CODE_002:
            if (PPSC_SUB_ERROR_CODE_001 == sub_error_code)
            {
                *error_status = PPSC_API_ERROR_STATUS_PVR_CONFLICTS;
            }
            break;

        case PPSC_ERROR_CODE_003:
            *error_status = PPSC_API_ERROR_STATUS_PRIVACY_CHECK_FAILED;
            break;

        case PPSC_ERROR_CODE_005:
            *error_status = PPSC_API_ERROR_STATUS_RESOURCE_ALREADY_EXISTS;
            break;

        case PPSC_ERROR_CODE_006:
            *error_status = PPSC_API_ERROR_STATUS_CDS_OBJECT_ID_DOES_NOT_EXIST;
            break;

        case PPSC_ERROR_CODE_004:
        default:
            *error_status = PPSC_API_ERROR_STATUS_FORBIDDEN;
            break;
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : ParseAndUpdateErrorResponseInfo
 *  Description   : This function updates PPSC error response information using
 *                  HTTP JSON error response.
 *
 *  Parameters    : [in/out]response => Response info structure reference
 *                  [in]body_buffer => Response body buffer
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Error Response is udpated
 *                  PPSC_INT_STATUS_NOT_OK =>Error Response is not udpated
 ******************************************************************************/
static PPSC_INT_STATUS ParseAndUpdateErrorResponseInfo(PPSC_API_RESPONSE    *response,
                                                       uint8_t              *body_buffer)
{
    PPSC_INT_STATUS         status = PPSC_INT_STATUS_NOT_OK;
    PPSC_API_ERROR_STATUS   error_status = PPSC_API_ERROR_STATUS_UNDEF;
    SYSTEMUTIL_JSON_Item    error_obj = NULL;
    SYSTEMUTIL_JSON_Item    code_item = NULL;
    uint8_t                 *code_str = NULL;

    PPSC_FN_ENTRY("ParseAndUpdateErrorResponseInfo");

    if (NULL != response)
    {
        response->response_info.error_info = PPSC_MALLOC(sizeof(PPSC_API_ERROR_INFO));

        if (NULL != response->response_info.error_info)
        {
            /* Parsing the PPS Error JSON response */
            error_obj = SYSTEMUTIL_JSON_Parse((const char *)body_buffer, g_ppsc_sysutil_context);

            if (NULL != error_obj)
            {
                code_item = SYSTEMUTIL_JSON_Object_GetItem(error_obj, PPSC_ERROR_CODE_STRING);

                if (NULL != code_item)
                {
                    code_str = (uint8_t *)SYSTEMUTIL_JSON_Item_GetString(code_item);

                    if (NULL != code_str)
                    {
                        status = PPSC_ConvertHttpErrorCodeToPPSCErrorStatus(code_str, &error_status);
                    }
                }
                SYSTEMUTIL_JSON_Item_Delete(error_obj);
            }
            response->response_info.error_info->error_status = error_status;
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to allocate memory"));
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : DecodeAddBookingResponse
 *  Description   : Decodes the response for the booking request
 *
 *  Parameters    : [in] header_buffer => Buffer containing the response headers
 *                  [out]response => Structure to be filled with the response data
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Response decoded succesfully
 *                  PPSC_INT_STATUS_NOT_OK => Response decoding failed
 ******************************************************************************/
static PPSC_INT_STATUS DecodeAddBookingResponse(uint8_t *header_buffer,PPSC_API_RESPONSE *response)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    uint16_t header_length;
    uint8_t *next_header;
    uint8_t *content_uri = NULL;
    PPSC_CONFIG_STORE_DATA store_data = {0};
    
    PPSC_FN_ENTRY("DecodeAddBookingResponse");

    while (strlen((char *)header_buffer))
    {
        next_header = (uint8_t *)strstr((char *)header_buffer,RESPONSE_HEADER_DELIMITER);
        if ((strstr((char *)header_buffer,LOCATION_HEADER_NAME) == (char *)header_buffer)&&(next_header))
        {
            PPSC_DBG_INFO(("Location header found"));
            header_length = next_header - header_buffer - 1;
            /*End the header string*/
            header_buffer[header_length] = 0;

            store_data.config_data_type = PPSC_PPS_SERVER_ADDR_ADDI_PARAM;
            PPSC_GetPPSStoreData(&store_data);
            content_uri = (uint8_t *)strstr((char *)header_buffer, (char *)(store_data.config_data.pps_server_addr_addi_param));

            /* 'content_uri' will have complete relative URI */
            if (NULL != content_uri)
            {
                /*Fill the response structure*/
                sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                       SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                       &(response->response_info.locator->identifier.locator));

                if (SYSTEM_STATUS_IS_OK(sys_status))
                {
                    sys_status = SYSTEMLOCATOR_SetStringProperty(response->response_info.locator->identifier.locator,
                                                                 SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                     content_uri);

                    if (SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        response->response_info.locator->identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI;
                        PPSC_DBG_INFO(("Response decoded"));
                        status = PPSC_INT_STATUS_OK;
                    }
                }
            }
            break;
        }

        if (next_header)
        {
            /*Go past the delimiter*/
            header_buffer = next_header + strlen(RESPONSE_HEADER_DELIMITER);
        }
        else
        {
            break;
        }
    }
    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : DecodeResponse
 *  Description   : Decodes the response for a particular request
 *
 *  Parameters    : [in] header_buffer => Buffer containing the response headers
 *                  [out]response => Structure to be filled with the response data
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Response decoded succesfully
 *                  PPSC_INT_STATUS_NOT_OK => Response decoding failed
 ******************************************************************************/
static PPSC_INT_STATUS DecodeResponse(PPS_CLIENT_REQUEST_NODE *req_node,uint8_t **body_buffer,
                             uint32_t response_size,uint8_t *header_buffer,uint32_t responseCode,PPSC_API_RESPONSE *response)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    PPSC_API_REQUEST_TYPE req_type = req_node->req_params.request_type;

    PPSC_FN_ENTRY("DecodeResponse");

    switch (req_type)
    {
        case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
        case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
        case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            if (PPSC_HTTP_CODE_CREATED == responseCode)
            {
                status  = PPSC_INT_STATUS_OK;
                if ((PPSC_API_REQUEST_TYPE_ADD_BOOKING == req_type) &&
                    (header_buffer != NULL))
                {
                   (void)DecodeAddBookingResponse(header_buffer,response);
                }
            }
            else if ((responseCode == PPSC_HTTP_CODE_OK) || (responseCode == PPSC_HTTP_CODE_ACCEPTED))
            {
                status = PPSC_INT_STATUS_OK;
            }
            else
            {
                status = ParseAndUpdateErrorResponseInfo(response, *body_buffer);
            }
            break;

        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
        case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
        case PPSC_API_REQUEST_TYPE_GET_PVRS:
            if((PPSC_HTTP_CODE_OK == responseCode) && (*body_buffer != NULL))
            {
                response->response_info.json_resp = PPSC_MALLOC(sizeof(PPSC_API_JSON_RESPONSE));
                if (NULL != response->response_info.json_resp)
                {
                    response->response_info.json_resp->json_body = *body_buffer;
                    response->response_info.json_resp->json_length = response_size;
                    status = PPSC_INT_STATUS_OK;
                    *body_buffer = NULL;
                }
                else
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                status = ParseAndUpdateErrorResponseInfo(response, *body_buffer);
            }

        default:
            break;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ConvertResponseCode
 *  Description   : Converts the response status code to the PPSC API status code
 *
 *  Parameters    : [in] req_type => PPSC Request type
 *                  [in] http_code => HTTP status code for the particular response
 *                  [in] http_async_resp_evt => Response status from HTTP wrapper
 *                  [in] resp_dec_status => Response decoding status
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Response received is proper
 *                  PPSC_INT_STATUS_NOT_OK => Response received is not proper
 ******************************************************************************/
static PPSC_API_STATUS ConvertResponseCode(PPSC_API_REQUEST_TYPE req_type, uint32_t http_code,
                                           HTTP_API_ASYNC_Event_t http_async_resp_evt,
                                           PPSC_INT_STATUS resp_dec_status)
{
    PPSC_API_STATUS status = PPSC_API_STATUS_NOT_OK;

    PPSC_FN_ENTRY("ConvertResponseCode");

    switch (http_async_resp_evt)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
        {
            switch (http_code)
            {
                case PPSC_HTTP_CODE_CREATED:
                case PPSC_HTTP_CODE_OK:
                    if (resp_dec_status == PPSC_INT_STATUS_OK)
                    {
                        status = PPSC_API_STATUS_OK;
                    }
                break;

                case PPSC_HTTP_CODE_ACCEPTED:
                    /* Implement in future iterations */
                    /* On HTTP 202 Accepted response, PPS transaction ID
                       has to be parsed from http response */
                    status = PPSC_API_STATUS_NOT_OK;
                    break;
                default:
                break;
            }
        }
        break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
        case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
            status = PPSC_API_STATUS_OK;
            break;

        default:
            break;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : FreeClientResponseLocator
 *  Description   : Frees the memory allocated for the response locator
 *
 *  Parameters    : [in] locator => Response locator
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
static void FreeClientResponseLocator(PPSC_API_CONTENT_IDENTIFIER *locator)
{
    switch (locator->identifier_type)
    {
        case PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI:
            SYSTEMLOCATOR_Delete(locator->identifier.locator);
            break;
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : FreeErrorInfo
 *  Description   : Frees the memory allocated for the error info response 
 *
 *  Parameters    : [in] locator => Response locator
 *  Changes       :
 *  Returns       : 
 ******************************************************************************/
static void FreeClientErrorResponseInfo(PPSC_API_ERROR_INFO *error_info)
{
    if (NULL != error_info)
    {
        PPSC_FREE(error_info);
    }
}

/*******************************************************************************
 *  Function Name : PPSC_HandleResponse
 *  Description   : Handles the response received for a particular request and notifies
 *                  the response to client by calling the client registered callback
 *
 *  Parameters    : [in] async_resp => Structure containing metadata of the response
 *                                     status
 *                  [in] resp_body => Buffer containing response body
 *                  [in] resp_header => Buffer containing response headers
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Response received is proper
 *                  PPSC_INT_STATUS_NOT_OK => Response received is not proper
 ******************************************************************************/
PPSC_INT_STATUS PPSC_HandleResponse(PPSC_HTTP_ASYNC_RESPONSE *async_resp,PPS_CLIENT_REQUEST_NODE *request_node,
                                    uint8_t **resp_body,uint32_t response_size,uint8_t *resp_header)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;
    PPSC_API_RESPONSE response;
    PPSC_API_CONTENT_IDENTIFIER locator = {PPSC_API_CONTENT_IDENTIFIER_TYPE_START,{SYSTEMLOCATOR_TYPE_INVALID}};
    uint32_t http_code = 0U;

    PPSC_FN_ENTRY("PPSC_HandleResponse");

#ifdef PPSC_ERROR_MOCK_ENABLED
    MOCK_HTTP_API_GetInfo(resp_body,&http_code);
#else
    HTTP_API_GetInfo(async_resp->http_session_hdl,HTTP_API_INFO_RESPONSE_CODE,&http_code);
#endif

    PPSC_DBG_INFO(("http event: %u http_code %u",async_resp->event, http_code));

    response.response_info.locator = &locator;

    if (async_resp->event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
    {
        status = DecodeResponse(request_node,resp_body,response_size,resp_header,http_code,&response);
    }
    else if (HTTP_API_ASYNC_EVENT_ERROR == async_resp->event)
    {
        response.response_info.error_info = PPSC_MALLOC(sizeof(PPSC_API_ERROR_INFO));
        if (NULL != response.response_info.error_info)
        {
            response.response_info.error_info->error_status = PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR;
        }
    }

    /*Decide the response status.*/
    response.status = ConvertResponseCode(request_node->req_params.request_type,
                                          http_code,async_resp->event, status);

    PPSC_RequestMutexLock();

    status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_PROCESSED);

    if (status == PPSC_INT_STATUS_OK)
    {
        response.request_handle = request_node->request_handle;
        response.request_type = request_node->req_params.request_type;
        response.user_data = request_node->client_user_tag;
        /*Call the client response callback, only if the request is not yet destroyed*/
        (void)request_node->client_res_cb(&response);
    }

    PPSC_RequestMutexUnlock();

    PPSC_DBG_INFO(("Response Status to client: %u",response.status));

    /*Free the client response memory allocations*/
    if (PPSC_API_STATUS_OK != response.status)
    {
        FreeClientErrorResponseInfo(response.response_info.error_info);
    }
    else
    {
        if ((PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS == response.request_type)
            || (PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM == response.request_type)
            || (PPSC_API_REQUEST_TYPE_GET_PVRS == response.request_type))
        {
            if (NULL != response.response_info.json_resp)
            {
                PPSC_FREE(response.response_info.json_resp);
            }
        }
        else
        {
            FreeClientResponseLocator(&locator);
        }
    }
    
    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_FreeSysLocContentIDList
 *  Description   : Frees the sys loc content id list of PPSC request.
 *
 *  Parameters    : [in] content_id_list => Reference to content id list
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_FreeSysLocContentIDList(PPSC_API_CONTENT_IDENTIFIER_LIST *content_id_list)
{
    uint32_t cid_idx = 0;

    PPSC_FN_ENTRY("PPSC_FreeSysLocContentIDList");

    if (NULL != content_id_list)
    {
        for (;cid_idx < content_id_list->num_identifiers;cid_idx++)
        {
            if ((SYSTEMLOCATOR_NULL_HANDLE != content_id_list->identifier_list[cid_idx].identifier.locator) &&
                (SYSTEMLOCATOR_ILLEGAL_HANDLE != content_id_list->identifier_list[cid_idx].identifier.locator))
            {
                (void)SYSTEMLOCATOR_Delete(content_id_list->identifier_list[cid_idx].identifier.locator);
                content_id_list->identifier_list[cid_idx].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
            }
        }
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeBookingRequest
 *  Description   : Frees the resources allocated for storing booking request
 *
 *  Parameters    : [in] booking_request => Booking request params
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeBookingRequest(PPSC_API_BOOKING_REQUEST *booking_request)
{
    uint32_t param_idx = 0;

    PPSC_FN_ENTRY("PPSC_FreeBookingRequest");

    for (param_idx = 0;param_idx < booking_request->no_of_params;param_idx++)
    {
        switch (booking_request->booking_params[param_idx].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
            {
                PPSC_FreeSysLocContentIDList(booking_request->booking_params[param_idx].param.content_id_list);
            }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_TITLE:
            if (booking_request->booking_params[param_idx].param.title)
            {
                SYSTEMSTRING_Destroy(booking_request->booking_params[param_idx].param.title);
                booking_request->booking_params[param_idx].param.title = SYSTEMSTRING_NULL_HANDLE;
            }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
            if (booking_request->booking_params[param_idx].param.pvr_source)
            {
                SYSTEMSTRING_Destroy(booking_request->booking_params[param_idx].param.pvr_source);
                booking_request->booking_params[param_idx].param.pvr_source = SYSTEMSTRING_NULL_HANDLE;
            }
            break;
            
            case PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID:
            if (booking_request->booking_params[param_idx].param.user_id)
            {
                SYSTEMSTRING_Destroy(booking_request->booking_params[param_idx].param.user_id);
                booking_request->booking_params[param_idx].param.user_id = SYSTEMSTRING_NULL_HANDLE;
            }                
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_EVENTCHANNEL:
            if (booking_request->booking_params[param_idx].param.event_channel)
            {
                SYSTEMSTRING_Destroy(booking_request->booking_params[param_idx].param.event_channel);
                booking_request->booking_params[param_idx].param.event_channel = SYSTEMSTRING_NULL_HANDLE;
            }                
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL:
            if (booking_request->booking_params[param_idx].param.channel)
            {
                SYSTEMSTRING_Destroy(booking_request->booking_params[param_idx].param.channel);
                booking_request->booking_params[param_idx].param.channel = SYSTEMSTRING_NULL_HANDLE;
            }                
            break;
            
            default:
            break;
        }
    }
    PPSC_FREE(booking_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeUpdateRequestData
 *  Description   : Frees the resources allocated for storing update request
 *
 *  Parameters    : [in] booking_request => PPSC Update request information
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeUpdateRequestData(PPSC_API_UPDATE_REQUEST *update_request)
{
    uint32_t param_idx = 0;

    PPSC_FN_ENTRY("PPSC_FreeUpdateRequestData");

    if (PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY == update_request->update_type)
    {
        for (;param_idx < update_request->update.update_prop->num_params;param_idx++)
        {
            switch (update_request->update.update_prop->update_param[param_idx].param_type)
            {
                case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    PPSC_FreeSysLocContentIDList(update_request->update.update_prop->update_param[param_idx].param.content_id_list);
                break;

                default:
                break;
            }
        }
    }

    PPSC_FREE(update_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeDeleteRequestData
 *  Description   : Frees the resources allocated for storing Delete request
 *
 *  Parameters    : [in] booking_request => PPSC Delete request information
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeDeleteRequestData(PPSC_API_DELETE_REQUEST *delete_request)
{
    uint32_t param_idx = 0;

    PPSC_FN_ENTRY("PPSC_FreeDeleteRequestData");

    for (;param_idx < delete_request->num_params;param_idx++)
    {
        switch (delete_request->delete_params[param_idx].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                PPSC_FreeSysLocContentIDList(delete_request->delete_params[param_idx].param.content_id_list);
            break;

            default:
            break;
        }
    }

    PPSC_FREE(delete_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeRequestParams
 *  Description   : Frees the request params information.
 *
 *  Parameters    : [in] req_params => params info
 *                  [in] num_params => Number of params.
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeRequestParams(PPSC_API_REQUEST_PARAM *req_params,
                            uint32_t                num_params)
{
    uint32_t indx = 0;

    PPSC_FN_ENTRY("PPSC_FreeRequestParams");

    for (indx = 0; indx < num_params;indx++)
    {
        switch (req_params[indx].param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_S_SERIES_ID:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.series_id)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.series_id);
                    req_params[indx].param.series_id = SYSTEMSTRING_NULL_HANDLE;
                }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.query_item_page_url)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.query_item_page_url);
                    req_params[indx].param.query_item_page_url = SYSTEMSTRING_NULL_HANDLE;
                }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                PPSC_FreeSysLocContentIDList(req_params[indx].param.content_id_list);
                PPSC_FREE(req_params[indx].param.content_id_list);
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.notification_handle)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.notification_handle);
                    req_params[indx].param.notification_handle = SYSTEMSTRING_NULL_HANDLE;
                }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.pset_string)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.pset_string);
                    req_params[indx].param.pset_string = SYSTEMSTRING_NULL_HANDLE;
                }
            break;
            case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.pset_channel_string)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.pset_channel_string);
                    req_params[indx].param.pset_channel_string = SYSTEMSTRING_NULL_HANDLE;
                }
            break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                if (SYSTEMSTRING_NULL_HANDLE != req_params[indx].param.pvr_source)
                {
                    (void)SYSTEMSTRING_Destroy(req_params[indx].param.pvr_source);
                    req_params[indx].param.pvr_source = SYSTEMSTRING_NULL_HANDLE;
                }
            break;

            default:
            break;
        }
        req_params[indx].param_type = PPSC_API_REQUEST_PARAM_TYPE_START;
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeQueryPlannerRequestData
 *  Description   : Frees the resources allocated for storing Query Planner request
 *
 *  Parameters    : [in] query_planner_request => PPSC Query Planner request info
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeQueryPlannerRequestData(PPSC_INT_QUERY_PLANNER_REQUEST *query_planner_request)
{
    PPSC_FN_ENTRY("PPSC_FreeQueryPlannerRequestData");

    PPSC_FreeRequestParams(query_planner_request->query_params,
                                            query_planner_request->num_query_params);

    PPSC_FREE(query_planner_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreePersonalCatalogItemRequestData
 *  Description   : Frees the resources allocated for storing personal catalog item request
 *
 *  Parameters    : [in] personal_planner_item_request => personal catalog item request info
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreePersonalCatalogItemRequestData(PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *personal_planner_item_request)
{
    PPSC_FN_ENTRY("PPSC_FreePersonalCatalogItemRequestData");

    PPSC_FreeRequestParams(personal_planner_item_request->catalog_item_params,
                           personal_planner_item_request->num_item_params);

    PPSC_FREE(personal_planner_item_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_FreeGetPVRRequestData
 *  Description   : Frees the resources allocated for get PVR request
 *
 *  Parameters    : [in] get_pvr_request => get PVR request info
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeGetPVRRequestData(PPSC_API_GET_PVR_REQUEST *get_pvr_request)
{
    PPSC_FN_ENTRY("PPSC_FreeGetPVRRequestData");

    PPSC_FreeRequestParams(get_pvr_request->get_pvr_params,
                           get_pvr_request->num_get_pvr_params);

    PPSC_FREE(get_pvr_request);

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : RequestHandleMatch
 *  Description   : Matches the request handle with the respective request node. This is used by
 *                  "SYSTEMUTIL_DLIST_Find" to find the matching request node.
 *
 *  Parameters    : [in] req_node => Request node
 *                  [in] req_hdl => The request handle to match.
 *  Changes       :
 *  Returns       : 0 => Handle matched
 *                  1 => Handle didn't match
 ******************************************************************************/
static int32_t RequestHandleMatch(const void *req_node,const void *req_hdl)
{
    int32_t match;

    match = (((PPS_CLIENT_REQUEST_NODE *)req_node)->request_handle == *(PPSC_API_REQUEST_HANDLE *)req_hdl)?0:1;

    return match;
}

/*******************************************************************************
 *  Function Name : IsValidRequestHandle
 *  Description   : Checks the validity of the request handle.
 *
 *  Parameters    : [in] request_handle => Request handle
 *  Changes       :
 *  Returns       : NULL => If the request handle is invalid
 *                  A valid request node => Valid request node for the request handle
 ******************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t IsValidRequestHandle(PPSC_API_REQUEST_HANDLE request_handle)
{
    SYSTEMUTIL_DLIST_ListNode_t request_node;

    request_node = SYSTEMUTIL_DLIST_Find(g_ppsc_request_list,&request_handle,RequestHandleMatch);

    return request_node;
}

