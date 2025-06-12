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
*  Task/Module Name  : PRMC(Policy and Resource Manager- Client)
*  File Name         : prmc_api.c
*  Author             : Amit Katyal
*  Originated        :
*
*  Description       : This file contains the implementation of the PRMC public
*                            interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemitc_api.h"
#include "systemutil_json.h"
#include "memman_api.h"
#include "http_api_async.h"
#include "prmc_api.h"
#include "prv_task.h"
#include "prv_init.h"
#include "prv_http.h"
#include "prv_json_encoder.h"


extern SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t g_prv_request_list;
SYSTEMUTIL_THR_Mutex_t g_prv_global_var_mutex   = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* static variables */
static uint32_t g_prv_init_count                = 0;
static SYSTEMUTIL_THR_Mutex_t g_prv_init_mutex  = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* static function declaration */
static bool IsPRVInitialized(void);
static PRMC_API_REQUEST_HANDLE GenerateRequestHandle(void);
static PRV_STATUS ValidateInputParams(PRMC_API_REQUEST_PARAMETERS *request_params);
static PRV_STATUS ValidateCreateSessionParams(PRMC_API_CREATE_SESSION_PARAMS *create_session_params);
static PRV_STATUS InitialiseAndAddNode( PRMC_API_REQUEST_PARAMETERS *request_params, PRMC_API_USER_TAG user_tag, 
                                             PRMC_API_RESPONSE_CALLBACK response_callback,
                                             PRMC_API_REQUEST_HANDLE *request_handle, SYSTEMUTIL_DLIST_ListNode_t *request_node );
/*******************************************************************************
 *  Function Name : PRMC_API_Init
 *  Description   : Initialises the PRV Interfaces. This should be called first
 *                       by any client before invoking any other interface.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PRMC_API_STATUS_NOT_OK => Initialization failure
 *                      PRMC_API_STATUS_OK          => Initialization success
 ******************************************************************************/
PRMC_API_STATUS PRMC_API_Init(void)
{
    PRMC_API_STATUS init_status = PRMC_API_STATUS_NOT_OK;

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
            init_status = PRMC_API_STATUS_OK;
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
 *  Function Name : PRMC_API_Terminate
 *  Description   : Terminate the PRV Interfaces. This should be called
 *                       by any client once they decide not to call any of the PRV interface
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PRMC_API_STATUS_NOT_OK  => Termination failure
 *                      PRMC_API_STATUS_OK          => Termination success
 ******************************************************************************/
PRMC_API_STATUS PRMC_API_Terminate(void)
{
    PRMC_API_STATUS term_status = PRMC_API_STATUS_OK;
    PRV_STATUS status = PRV_STATUS_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    /* Lock initialization mutex */
    if( SYSTEMUTIL_THR_MutexLock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK )
    {
        PRV_DBG_INFO(("Mutex Locked Failed"));
        term_status = PRMC_API_STATUS_NOT_OK;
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
                    term_status = PRMC_API_STATUS_NOT_OK;
                }
                PRV_DBG_INFO(("PRV Termination status = [%d]", term_status));
            }
        }
        else
        {
            PRV_DBG_INFO(("PRV is not initialized"));
            term_status = PRMC_API_STATUS_UNINTIALIZED;
        }
        /* Unlock  Initialization Mutex */
        if( SYSTEMUTIL_THR_MutexUnlock(&g_prv_init_mutex) != SYSTEMUTIL_STATUS_OK )
        {
            PRV_DBG_INFO(("Mutex Unlock Failed"));
            term_status = PRMC_API_STATUS_NOT_OK;
        }
    }
    PRV_FN_EXIT(term_status);
    return ( term_status );
}

/*******************************************************************************
 *  Function Name : PRMC_API_SetConfigInfo
 *  Description      : Set the server configuration
 *                       
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PRMC_API_STATUS_NOT_OK  => Configuration setting failed
 *                      PRMC_API_STATUS_OK          => Configuration setting success
 ******************************************************************************/
PRMC_API_STATUS PRMC_API_SetConfigInfo(PRMC_API_CONFIG_INFO *src_config_info)
{
    PRMC_API_STATUS api_status = PRMC_API_STATUS_OK;
    PRV_STATUS status;
    
    PRV_FN_ENTRY(__FUNCTION__);
    if((src_config_info == NULL) || (0U == src_config_info->num_of_configs) )
    {
        return (PRMC_API_STATUS_INVALID_PARAMETER);
    }
    status = PRV_StoreServerConfiguration(src_config_info);
    if(status != PRV_STATUS_OK)
    {
        PRV_DBG_INFO(("ServerConfiguration Failed"));
        api_status = PRMC_API_STATUS_NOT_OK;
    }
    PRV_FN_EXIT(api_status);
    return(api_status);
}

/*******************************************************************************
 *  Function Name : PRMC_API_PerformRequest
 *  Description      : Perform request
 *                       
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PRMC_API_STATUS_NOT_OK  => Perform request failed
 *                      PRMC_API_STATUS_OK          => Perform request success
 ******************************************************************************/
PRMC_API_STATUS PRMC_API_PerformRequest( PRMC_API_REQUEST_PARAMETERS *request_params,  PRMC_API_USER_TAG user_tag,
                                                 PRMC_API_RESPONSE_CALLBACK response_callback, PRMC_API_REQUEST_HANDLE *request_handle )
{
    PL_PRV_TASK_MSG msg             = {0};
    PRV_REQUEST_NODE *req_resp_node = NULL;
    PRMC_API_STATUS api_status       = PRMC_API_STATUS_UNINTIALIZED;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_STATUS prv_status          = PRV_STATUS_NOT_OK;
    char *json_root_object           = NULL;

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
        api_status  = PRMC_API_STATUS_INVALID_PARAMETER;
        if((request_params == NULL) || (response_callback == NULL) ||
           (request_handle == NULL))
        {
            break;
        }
        if(ValidateInputParams(request_params) == PRV_STATUS_NOT_OK)
        {
            break;
        }
        api_status = PRMC_API_STATUS_NOT_OK;
        if(InitialiseAndAddNode(request_params, user_tag, response_callback,
                                request_handle, &node) != PRV_STATUS_OK )
        {
            break;
        }
        prv_status   = PRV_Encode_JsonObject(request_params, &json_root_object);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("JSON ENCODING:: Failed "));
            break;
        }
        req_resp_node = SYSTEMUTIL_DLIST_NodeGet(node);
        req_resp_node->json_request_body = json_root_object;
        prv_status = PRV_CreateRequestURI(request_params, &req_resp_node->request_uri[0]);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("URI Creation:: Failed "));
            break;
        }
        prv_status    = PRV_HandleStateTransition(req_resp_node, PRV_REQUEST_STATE_IN_PROGRESS);
        if(prv_status == PRV_STATUS_OK)
        {
#ifdef ENABLE_LP64_SUPPORT
            msg.event        = (uintptr_t)PRV_PerformRequest;
#else
            msg.event        = (uint32_t)PRV_PerformRequest;
#endif
            msg.payload      = (void*)(&node);
            msg.payload_size = sizeof(node);
            prv_status      = PRV_PostEvent(&msg);
            if( prv_status == PRV_STATUS_OK )
            {
                api_status  = PRMC_API_STATUS_OK;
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
    if(api_status != PRMC_API_STATUS_OK)
    {
        *request_handle = PRMC_API_INVALID_REQUEST_HANDLE;
        if(json_root_object != NULL)
        {
            PRV_FREE(json_root_object);
            json_root_object = NULL;
        }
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

/*******************************************************************************
 *  Function Name : PRMC_API_DestroyRequest
 *  Description      : Destroy request
 *                       
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PRMC_API_STATUS_NOT_OK  => Destroy request failed
 *                      PRMC_API_STATUS_OK          => Destroy request success
 ******************************************************************************/
PRMC_API_STATUS PRMC_API_DestroyRequest(PRMC_API_REQUEST_HANDLE request_handle)
{
    PRMC_API_STATUS api_status       = PRMC_API_STATUS_INVALID_PARAMETER;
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
        if(request_handle == PRMC_API_INVALID_REQUEST_HANDLE)
        {
            PRV_DBG_INFO(("Invalid Request Handle "));
            break;
        }
        prv_status = PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE_CLIENT_REQ_HANDLE,
                                             (const void*)request_handle, &node);
        if(prv_status == PRV_STATUS_OK)
        {
            api_status  = PRMC_API_STATUS_NOT_OK;
            prv_status = PRV_HandleStateTransition(SYSTEMUTIL_DLIST_NodeGet(node), PRV_REQUEST_STATE_DESTROYED);
            if(prv_status == PRV_STATUS_OK)
            {
#ifdef ENABLE_LP64_SUPPORT
                msg.event        = (uintptr_t)PRV_DestroyRequest;
#else
                msg.event        = (uint32_t)PRV_DestroyRequest;
#endif
                msg.payload      = (void*)(&node);
                msg.payload_size = sizeof(node);
                prv_status      = PRV_PostEvent(&msg);
                if(prv_status == PRV_STATUS_OK)
                {
                    api_status = PRMC_API_STATUS_OK;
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


/*Validate Create Session Parameters */
static PRV_STATUS ValidateCreateSessionParams(PRMC_API_CREATE_SESSION_PARAMS *create_session_params)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    PRMC_API_REQ_RESP_PARAM *param = NULL;
    uint32_t count = 0;
    
    PRV_FN_ENTRY(__FUNCTION__);
    if(create_session_params->number_of_params == 0U)
    {
        prv_status = PRV_STATUS_NOT_OK;
    }
    else
    {
        param = create_session_params->params;
        for (; count < create_session_params->number_of_params; count++, param++)
        {
            if((param == NULL) || (!(param->param_type > PRMC_API_PARAM_TYPE_START) &&
               (param->param_type < PRMC_API_PARAM_TYPE_END)))
            {
                prv_status = PRV_STATUS_NOT_OK;
                break;
            }
        }
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status);
}

/*Validate the input parameters   */
static PRV_STATUS ValidateInputParams(PRMC_API_REQUEST_PARAMETERS *request_params)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    
    PRV_FN_ENTRY(__FUNCTION__);
    if(!(request_params->request_type > PRMC_API_REQUEST_TYPE_START) &&
        (request_params->request_type < PRMC_API_REQUEST_TYPE_END) )
    {
        prv_status = PRV_STATUS_NOT_OK;
    }
    else
    {
        switch(request_params->request_type)
        {
             case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
                prv_status = ValidateCreateSessionParams(request_params->request.create_session_params);
             break;
             case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
             case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
             case PRMC_API_REQUEST_TYPE_GET_SESSION:
             case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
                /* not supported currently */
                prv_status = PRV_STATUS_NOT_OK;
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
static PRMC_API_REQUEST_HANDLE GenerateRequestHandle(void)
{
    static PRMC_API_REQUEST_HANDLE request_handle = 0;
    
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_global_var_mutex)
    ++request_handle;
    if(request_handle == PRMC_API_INVALID_REQUEST_HANDLE)
    {
        ++request_handle;
    }
    PRV_UNLOCK_MUTEX(&g_prv_global_var_mutex)
    PRV_FN_EXIT(request_handle);
    return(request_handle);
}

/*Create request node and add it into the request list  */
static PRV_STATUS InitialiseAndAddNode( PRMC_API_REQUEST_PARAMETERS *request_params, PRMC_API_USER_TAG user_tag, 
                                             PRMC_API_RESPONSE_CALLBACK response_callback,
                                             PRMC_API_REQUEST_HANDLE *request_handle, SYSTEMUTIL_DLIST_ListNode_t *request_node )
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
#endif
