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
*  Task/Module Name  : MDRM
*  File Name         : mdrm_api.c
*  Author             : Ruchi Dutta
*  Originated        :
*
*  Description       : This file contains the implementation of the PRV public
*                            interfaces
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
#include "apiplay.h"

#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemitc_api.h"
#include "systemutil_json.h"
#include "memman_api.h"
#include "http_api_async.h"
#include "mdrm_api.h"
#include "prv_task.h"
#include "prv_init.h"
#include "prv_http.h"
#include "prv_json_encoder.h"


extern SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t g_prv_request_list;
SYSTEMUTIL_THR_Mutex_t g_prv_global_var_mutex   = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* static variables */
static uint32_t g_prv_init_count = 0;
static SYSTEMUTIL_THR_Mutex_t g_prv_init_mutex  = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* static function declaration */
static bool IsPRVInitialized(void);
static MDRM_API_REQUEST_HANDLE GenerateRequestHandle(void);
static PRV_STATUS ValidateInputParams(MDRM_API_REQUEST_PARAMETERS *request_params);
static PRV_STATUS InitialiseAndAddNode( MDRM_API_REQUEST_PARAMETERS *request_params, MDRM_API_USER_TAG user_tag,
                                             MDRM_API_RESPONSE_CALLBACK response_callback,
                                             MDRM_API_REQUEST_HANDLE *request_handle, SYSTEMUTIL_DLIST_ListNode_t *request_node );
static PRV_STATUS PrepareRequestParams(MDRM_API_REQUEST_PARAMETERS *request_params,PRV_REQUEST_NODE *req_resp_node);

/*******************************************************************************
 *  Function Name : MDRM_API_Init
 *  Description   : Initialises the PRV Interfaces. This should be called first
 *                       by any client before invoking any other interface.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : MDRM_API_STATUS_NOT_OK => Initialization failure
 *                      MDRM_API_STATUS_OK          => Initialization success
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_Init(void)
{
    MDRM_API_STATUS init_status = MDRM_API_STATUS_NOT_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    /* Lock initialization mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        PRV_DBG_INFO(("Mutex Locked Failed"));
    }
    else
    {
        /* Get initialization state */
        if(PRV_GetInitState() == PRV_INIT_STATE_UNINITIALIZED)
        {
            /* Initialize PRV */
            PRV_DBG_INFO(("Intializing PRM Client"));
            PRV_Init();
        }
        if(PRV_GetInitState() >= PRV_INIT_STATE_INITIALIZATION_DONE)
        {
            g_prv_init_count++;
            init_status = MDRM_API_STATUS_OK;
            PRV_DBG_INFO(("PRV Intialized::g_prv_init_count[%d]", g_prv_init_count));
        }
        else
        {
            PRV_DBG_INFO(("PRV not Intialized"));
        }
        /* Unlock  Initialization Mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            PRV_DBG_INFO(("Mutex Unlock Failed"));
        }
    }
    PRV_FN_EXIT(init_status);
    return ( init_status );
}

/*******************************************************************************
 *  Function Name : MDRM_API_Terminate
 *  Description   : Terminate the PRV Interfaces. This should be called
 *                       by any client once they decide not to call any of the PRV interface
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : MDRM_API_STATUS_NOT_OK  => Termination failure
 *                      MDRM_API_STATUS_OK          => Termination success
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_Terminate(void)
{
    MDRM_API_STATUS term_status = MDRM_API_STATUS_OK;
    PRV_STATUS status = PRV_STATUS_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    /* Lock initialization mutex */
    if( SYSTEMUTIL_THR_MutexLock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK )
    {
        PRV_DBG_INFO(("Mutex Locked Failed"));
        term_status = MDRM_API_STATUS_NOT_OK;
    }
    else
    {
        /* Get initialization state */
        if( PRV_GetInitState() >= PRV_INIT_STATE_INITIALIZATION_DONE )
        {
            g_prv_init_count--;
            PRV_DBG_INFO(("g_prv_init_count = [%d]", g_prv_init_count));
            if( 0U == g_prv_init_count )
            {
                /* Terminate PRV */
                status = PRV_Term(PRV_INIT_STATE_INITIALIZATION_DONE);
               if( status == PRV_STATUS_NOT_OK)
                {
                    term_status = MDRM_API_STATUS_NOT_OK;
                }
                PRV_DBG_INFO(("PRV Termination status = [%d]", term_status));
            }
        }
        else
        {
            PRV_DBG_INFO(("PRV is not initialized"));
            term_status = MDRM_API_STATUS_UNINTIALIZED;
        }
        /* Unlock  Initialization Mutex */
        if( SYSTEMUTIL_THR_MutexUnlock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK )
        {
            PRV_DBG_INFO(("Mutex Unlock Failed"));
            term_status = MDRM_API_STATUS_NOT_OK;
        }
    }
    PRV_FN_EXIT(term_status);
    return ( term_status );
}

/*******************************************************************************
 *  Function Name : MDRM_API_SetConfigInfo
 *  Description      : Set the server configuration
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : MDRM_API_STATUS_NOT_OK  => Configuration setting failed
 *                      MDRM_API_STATUS_OK          => Configuration setting success
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_SetConfigInfo(MDRM_API_CONFIG_INFO *src_config_info)
{
    MDRM_API_STATUS api_status = MDRM_API_STATUS_OK;
    PRV_STATUS status;

    PRV_FN_ENTRY(__FUNCTION__);
    if((src_config_info == NULL) || (0U == src_config_info->num_of_configs) )
    {
        return (MDRM_API_STATUS_INVALID_PARAMETER);
    }
    status = PRV_StoreServerConfiguration(src_config_info);
    if(status != PRV_STATUS_OK)
    {
        PRV_DBG_INFO(("ServerConfiguration Failed"));
        api_status = MDRM_API_STATUS_NOT_OK;
    }
    PRV_FN_EXIT(api_status);
    return(api_status);
}

/*******************************************************************************
 *  Function Name : MDRM_API_PerformRequest
 *  Description      : Perform request
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : MDRM_API_STATUS_NOT_OK  => Perform request failed
 *                      MDRM_API_STATUS_OK          => Perform request success
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_PerformRequest( MDRM_API_REQUEST_PARAMETERS *request_params,  MDRM_API_USER_TAG user_tag,
                                                 MDRM_API_RESPONSE_CALLBACK response_callback, MDRM_API_REQUEST_HANDLE *request_handle )
{
    PL_PRV_TASK_MSG msg             = {0};
    PRV_REQUEST_NODE *req_resp_node = NULL;
    MDRM_API_STATUS api_status       = MDRM_API_STATUS_UNINTIALIZED;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_STATUS prv_status          = PRV_STATUS_NOT_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    do
    {
        if(!IsPRVInitialized())
        {
            PRV_DBG_INFO(("PRM Client not initialized "));
            break;
        }
        if(!PRV_IsServerParamsConfigured())
        {
            PRV_DBG_INFO(("Server params not configured "));
            break;
        }
        api_status  = MDRM_API_STATUS_INVALID_PARAMETER;
        if((request_params == NULL) || (response_callback == NULL) ||
           (request_handle == NULL))
        {
            break;
        }
        if(ValidateInputParams(request_params) == PRV_STATUS_NOT_OK)
        {
            break;
        }
        api_status = MDRM_API_STATUS_NOT_OK;
        if(InitialiseAndAddNode(request_params, user_tag, response_callback,
                                request_handle, &node) != PRV_STATUS_OK )
        {
            break;
        }
        req_resp_node = SYSTEMUTIL_DLIST_NodeGet(node);
        if((request_params->content_source == MRDRM_API_DRM_CONTENT_SOURCE_THIRD_PARTY) &&
                      (request_params->request_type == MDRM_API_REQUEST_TYPE_LICENSE_REQUEST))
        {
            //call the helper util of thrid party for reuest preparation
            req_resp_node->content_source = MRDRM_API_DRM_CONTENT_SOURCE_THIRD_PARTY;
            api_status = PrepareThirdPartyLicenseRequest(request_params,req_resp_node);
            if(api_status != MDRM_API_STATUS_OK)
            {
                PRV_DBG_ERROR(("PrepareThirdPartyRequest returned error %d",api_status));
                break;
            }
        }
        else
        {
            //synamedia and generic requests
            prv_status = PrepareRequestParams(request_params,req_resp_node);
            if(prv_status != PRV_STATUS_OK)
            {
                PRV_DBG_ERROR(("PrepareRequestParams returned error %d",prv_status));
                break;
            }
        }
        prv_status    = PRV_HandleStateTransition(req_resp_node, PRV_REQUEST_STATE_IN_PROGRESS);
        if(prv_status == PRV_STATUS_OK)
        {
            msg.event        = (uint32_t)PRV_PerformRequest;
            msg.payload      = (void*)(&node);
            msg.payload_size = sizeof(node);
            prv_status      = PRV_PostEvent(&msg);
            if( prv_status == PRV_STATUS_OK )
            {
                api_status  = MDRM_API_STATUS_OK;
            }
            else
            {
                PRV_DBG_INFO(("PRV_PostEvent:: Failed "));
            }
        }
        else
        {
            PRV_DBG_INFO(("PRV_HandleStateTransition:: Failed "));
        }
    } while(FALSE);
    if(api_status != MDRM_API_STATUS_OK)
    {
        *request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
           prv_status = PRV_ResetRequestNode(node);
           node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
    }
    PRV_DBG_INFO(("request handle[0x%x] ", *request_handle));
    PRV_FN_EXIT(api_status);
    return (api_status);
}

/*Get URI,Method,headers for request*/
static PRV_STATUS PrepareRequestParams(MDRM_API_REQUEST_PARAMETERS *request_params,PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    char *json_root_object = NULL;
    PRV_FN_ENTRY(__FUNCTION__);
    do
    {
        prv_status = PRV_Encode_JsonObject(request_params, &json_root_object);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("JSON ENCODING:: Failed "));
            break;
        }
        req_resp_node->json_request_body = json_root_object;
        prv_status = PRV_CreateRequestURI(request_params, &req_resp_node->request_uri[0]);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("URI Creation:: Failed "));
            break;
        }
        prv_status = PRV_GetHttpRequestMethod(req_resp_node);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("PRV_GetHttpRequestMethod:: Failed "));
            break;
        }
        prv_status = PRV_GetHttpRequestHeaders(req_resp_node);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("PRV_GetHttpRequestHeaders:: Failed "));
            break;
        }

        //get the Ca info related stuff also if required for 3rd party specific
     }while(0);

     if(prv_status != PRV_STATUS_OK)
     {
         if(json_root_object != NULL)
         {
                PRV_FREE(json_root_object);
                json_root_object = NULL;
         }
     }

    PRV_FN_EXIT(prv_status);
    return (prv_status);
}


/*******************************************************************************
 *  Function Name : MDRM_API_DestroyRequest
 *  Description      : Destroy request
 *  Parameters    : None
 *  Changes       :
 *  Returns       : MDRM_API_STATUS_NOT_OK  => Destroy request failed
 *                      MDRM_API_STATUS_OK          => Destroy request success
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_DestroyRequest(MDRM_API_REQUEST_HANDLE request_handle)
{
    MDRM_API_STATUS api_status       = MDRM_API_STATUS_INVALID_PARAMETER;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PL_PRV_TASK_MSG msg;
    PRV_STATUS prv_status;

    PRV_FN_ENTRY(__FUNCTION__);
    do
    {
        if(!IsPRVInitialized())
        {
            PRV_DBG_INFO(("PRM Client not initialized "));
            break;
        }
        if(request_handle == MDRM_API_INVALID_REQUEST_HANDLE)
        {
            PRV_DBG_INFO(("Invalid Request Handle "));
            break;
        }
        prv_status = PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE_CLIENT_REQ_HANDLE,
                                             (const void*)request_handle, &node);
        if(prv_status == PRV_STATUS_OK)
        {
            api_status  = MDRM_API_STATUS_NOT_OK;
            prv_status = PRV_HandleStateTransition(SYSTEMUTIL_DLIST_NodeGet(node), PRV_REQUEST_STATE_DESTROYED);
            if(prv_status == PRV_STATUS_OK)
            {
                msg.event        = (uint32_t)PRV_DestroyRequest;
                msg.payload      = (void*)(&node);
                msg.payload_size = sizeof(node);
                prv_status      = PRV_PostEvent(&msg);
                if(prv_status == PRV_STATUS_OK)
                {
                    api_status = MDRM_API_STATUS_OK;
                }
                else
                {
                    PRV_DBG_INFO(("PRV_PostEvent:: Failed "));
                }
            }
            else
            {
                PRV_DBG_INFO(("PRV_HandleStateTransition:: Failed "));
            }
        }
        else
        {
            PRV_DBG_INFO(("Invalid request handle[0x%x] ", request_handle));
        }
    }while(FALSE);
    PRV_FN_EXIT(api_status);
    return (api_status);
}

/*******************************************************************************
 *  Function Name : MDRM_API_TP_ParsePlayResponse
 *  Description      : Parses the Thirdpart Play response blob for headers/ DRM blob using thrid party util
 *  Returns       : MDRM_API_STATUS_NOT_OK  => Parsing is success
 *                  MDRM_API_STATUS_OK     > Parsing fails
 ******************************************************************************/
MDRM_API_STATUS MDRM_API_TP_ParsePlayResponse(char* tp_cp_blob, uint32_t tp_cp_blob_len, PLAYER_PARAMETER_TP_PLAY_RESPONSE* play_response)
{
    PRV_FN_ENTRY(__FUNCTION__);
    return ParseThirdPartyPlayResponse(tp_cp_blob,tp_cp_blob_len,play_response);
}

/*Validate the input parameters   */
static PRV_STATUS ValidateInputParams(MDRM_API_REQUEST_PARAMETERS *request_params)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    if(!(request_params->request_type > MDRM_API_REQUEST_TYPE_START) &&
        (request_params->request_type < MDRM_API_REQUEST_TYPE_END) )
    {
        prv_status = PRV_STATUS_NOT_OK;
    }
    else
    {
        switch(request_params->request_type)
        {
             case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
             case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:
             case MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE:
             case MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD:
                prv_status = PRV_STATUS_OK;
             break;
             default:
                prv_status = PRV_STATUS_NOT_OK;
             break;
        }
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/*Generate unique request hande */
static MDRM_API_REQUEST_HANDLE GenerateRequestHandle(void)
{
    static MDRM_API_REQUEST_HANDLE request_handle = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_global_var_mutex)
    ++request_handle;
    if(request_handle == MDRM_API_INVALID_REQUEST_HANDLE)
    {
        ++request_handle;
    }
    PRV_UNLOCK_MUTEX(&g_prv_global_var_mutex)
    PRV_FN_EXIT(request_handle);
    return(request_handle);
}

/*Create request node and add it into the request list  */
static PRV_STATUS InitialiseAndAddNode( MDRM_API_REQUEST_PARAMETERS *request_params, MDRM_API_USER_TAG user_tag,
                                             MDRM_API_RESPONSE_CALLBACK response_callback,
                                             MDRM_API_REQUEST_HANDLE *request_handle, SYSTEMUTIL_DLIST_ListNode_t *request_node )
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    PRV_REQUEST_NODE *req_resp_node = NULL;
    SYSTEM_STATUS  system_status;
    bool is_full = false;

    PRV_FN_ENTRY(__FUNCTION__);
    system_status = SYSTEMUTIL_DLIST_IsFull(g_prv_request_list, &is_full);
    if((SYSTEM_STATUS_IS_OK(system_status) && (is_full == false)))
    {
        req_resp_node = (PRV_REQUEST_NODE*)PRV_MALLOC(sizeof(PRV_REQUEST_NODE));
        if(req_resp_node != NULL)
        {
            system_status = SYSTEMUTIL_DLIST_NodeCreate(request_node, g_prv_sysutil_context, req_resp_node);
            PRV_DBG_INFO(("request_node = [0x%x] node_data[0x%x]", *request_node, req_resp_node));
            if(SYSTEM_STATUS_IS_OK(system_status))
            {
                system_status = SYSTEMUTIL_DLIST_Append(g_prv_request_list, *request_node);
                if(SYSTEM_STATUS_IS_OK(system_status))
                {
                    memset(req_resp_node, 0, sizeof(PRV_REQUEST_NODE));
                   *request_handle                   = GenerateRequestHandle();
                    req_resp_node->request_type      = request_params->request_type;
                    req_resp_node->request_handle    = *request_handle;
                    req_resp_node->user_tag          = user_tag;
                    req_resp_node->response_callback = response_callback;
                    prv_status                      = PRV_HandleStateTransition(req_resp_node, PRV_REQUEST_STATE_IDLE);
                }
            }
        }
    }

    if(prv_status != PRV_STATUS_OK)
    {
        if(req_resp_node != NULL)
        {
            PRV_FREE(req_resp_node);
            req_resp_node = NULL;
        }
        if(*request_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_DLIST_NodeDestroy(*request_node);
            *request_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

/*Check whether client is being initialized */
static bool IsPRVInitialized(void)
{
    bool is_initalized = true;

    PRV_FN_ENTRY(__FUNCTION__);

    PRV_LOCK_MUTEX(&g_prv_init_mutex)
    if(PRV_GetInitState() >= PRV_INIT_STATE_INITIALIZATION_DONE)
    {
        PRV_DBG_INFO(("PRM Client initialized "));
    }
    else
    {
        PRV_DBG_INFO(("PRM Client not initialized "));
        is_initalized = false;
    }
    PRV_UNLOCK_MUTEX(&g_prv_init_mutex)
    PRV_FN_EXIT(is_initalized);
    return( is_initalized );
}

MDRM_API_HTTP_STATUS MDRM_API_MapMDRMResponseCodeToHTTPCode(MDRM_API_STATUS http_code)
{
    PRV_FN_ENTRY("MDRM_API_MapMDRMResponseCodeToHTTPCode")

    MDRM_API_HTTP_STATUS mdrm_http_status = MDRM_HTTP_CODE_UNKNOWN_ERROR;

    switch(http_code)
    {
        case MDRM_API_STATUS_OK:
            mdrm_http_status = MDRM_HTTP_STATUS_OK;
        break;

        case MDRM_API_STATUS_BAD_REQUEST:
            mdrm_http_status = MDRM_HTTP_STATUS_BAD_REQUEST;
        break;

        case MDRM_API_STATUS_UNAUTHORIZED:
            mdrm_http_status = MDRM_HTTP_STATUS_UNAUTHORIZED;
        break;

        case MDRM_API_STATUS_FORBIDDEN:
            mdrm_http_status = MDRM_HTTP_STATUS_FORBIDDEN;
        break;

        case MDRM_API_STATUS_NOT_FOUND:
            mdrm_http_status = MDRM_HTTP_STATUS_NOT_FOUND;
        break;

        case MDRM_API_STATUS_METHOD_NOT_ALLOWED:
            mdrm_http_status = MDRM_HTTP_STATUS_METHOD_NOT_ALLOWED;
        break;

        case MDRM_API_STATUS_NOT_ACCEPTABLE:
            mdrm_http_status = MDRM_HTTP_STATUS_NOT_ACCEPTABLE;
        break;

        case MDRM_API_STATUS_SERVER_TIMEOUT:
            mdrm_http_status = MDRM_HTTP_STATUS_SERVER_TIMEOUT;
        break;

        case MDRM_API_STATUS_UNSUPPORTED_MEDIA_TYPE:
            mdrm_http_status = MDRM_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE;
        break;

        case MDRM_API_STATUS_SERVER_BUSY:
            mdrm_http_status = MDRM_HTTP_STATUS_INTERAL_SERVER_ERROR;
        break;

        case MDRM_API_STATUS_INTERNAL_SERVER_ERROR:
            mdrm_http_status = MDRM_HTTP_CODE_SERVER_BUSY;
        break;

        case MDRM_API_STATUS_REQUEST_TIMEOUT:
             mdrm_http_status = MDRM_HTTP_STATUS_TIMEOUT;
        break;

        default:
            PRV_DBG_ERROR(("MapMDRMResponseCodeToHTTPCode :: %d",mdrm_http_status));
        break;
    }

    PRV_DBG_INFO(("MDRM_API_MapMDRMResponseCodeToHTTPCode :: %d",mdrm_http_status));
    PRV_FN_EXIT(mdrm_http_status);
    return(mdrm_http_status);
}

