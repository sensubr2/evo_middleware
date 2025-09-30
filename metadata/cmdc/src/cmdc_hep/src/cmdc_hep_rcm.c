/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
 
#include <string.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>
#include <systemutil_dlist.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_req_perf.h"
#include "cmdc_hep_internal.h"
#include "parser_api.h"
#include "cmdc_hep_urlgeneratorconfig.h"
#include "cmdc_hep_communication.h"

#define CMDC_HEP_RCM_MAX_REQUESTS                   (100U)

static SYSTEMUTIL_DLIST_List_t f_rcm_requestList = NULL;
static SYSTEMUTIL_THR_Mutex_t  f_Cmdc_Hep_RcmMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


static int32_t CMDC_HEP_RequestListCompareRequestHdl(const void *node, const void * value);
static int32_t CMDC_HEP_Rcm_RequestListCompareHttpSessionHdl(const void *node,
                                                             const void * value);

void CMDC_HEP_Rcm_DeleteRequestInfo(const CMDC_HEP_Request_Data_Instance *pCmdc_HepReqDataInstance);

/*!
 * @brief
 *  Initialize CMDC_HEP Request Configurator Manager Module
 *  This should be called when CMDC_HEP client is initialized.
 *
 *
 * @retval  CMDC_HEP_API_STATUS_OK      CMDC_HEP_RCM_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_RCM_Init() failed
 */

SYSTEM_STATUS CMDC_HEP_RCM_Init(void)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Init");

    if (CMDC_HEP_ListCreate(&f_rcm_requestList, CMDC_HEP_RCM_MAX_REQUESTS) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Request list creation failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("request list created initialized successfully"));
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 *  Terminate CMDC_HEP RCM module
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_RCM_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_RCM_Terminate() failed
 */

SYSTEM_STATUS CMDC_HEP_RCM_Terminate(void)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t     lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Request_Data_Instance* pCmdc_HepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Terminate");

    lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestList);
    while(lNode != NULL)
    {
        if((pCmdc_HepReqDataInstance = (CMDC_HEP_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            lStatus = CMDC_HEP_API_STATUS_FAILED;
        }
        else
        {
            if(CMDC_HEP_HandleDestroy(pCmdc_HepReqDataInstance->request_handle) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("CMDC_HEP_HandleDestroy failed"));
            }

            CMDC_HEP_Rcm_DeleteRequestInfo(pCmdc_HepReqDataInstance);

            CMDC_HEP_FREE(pCmdc_HepReqDataInstance);

            if(SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }

            if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
        }

        lNode = SYSTEMUTIL_DLIST_Next(f_rcm_requestList, lNode);
    }

    (void)CMDC_HEP_ListDestroy(f_rcm_requestList);
    f_rcm_requestList = NULL;

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC_HEP
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC_HEP request further
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Creating the request handle is failed.
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE - if Creating the request handle fails due to memory unavailable*/

SYSTEM_STATUS CMDC_HEP_RCM_Create_Request_Handle(
                                                CMDC_HEP_API_ClientHandle_t client_handle, 
                                                CMDC_HEP_API_RequestHandle_t *request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance  *requestDataInstance;
    SYSTEMUTIL_DLIST_ListNode_t     lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Create_Request_Handle");
    if( NULL == (requestDataInstance = (CMDC_HEP_Request_Data_Instance *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_Request_Data_Instance))))
    {
        CMDC_HEP_LOG_ERROR(("memory allocation failed for requestDataInstance"));
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        CMDC_HEP_RCM_InitializeRequestInfo(requestDataInstance);

        if (CMDC_HEP_HandleCreate(requestDataInstance, &(requestDataInstance->request_handle)) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_FREE(requestDataInstance);
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleCreate failed"));
        }
        else if (SYSTEMUTIL_DLIST_NodeCreate(&lNode, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), requestDataInstance) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            CMDC_HEP_HandleDestroy(requestDataInstance->request_handle);
            CMDC_HEP_FREE(requestDataInstance);
        }
        else if (SYSTEMUTIL_DLIST_Append(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
            CMDC_HEP_HandleDestroy(requestDataInstance->request_handle);
            CMDC_HEP_FREE(requestDataInstance);
            if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
        }
        else
        {
            requestDataInstance->clientHdl = client_handle;
            *request_handle = requestDataInstance->request_handle;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * initialize the info on to the request handle.
 *
 * @param[in]
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 *
 * @retval void
 */
/* This is intenal function so no NULL check is done */
void CMDC_HEP_RCM_InitializeRequestInfo(CMDC_HEP_Request_Data_Instance *request_data_instance)
{
    request_data_instance->req_config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF;
    request_data_instance->req_config_params.callback = NULL;
    request_data_instance->req_config_params.user_tag = 0U;
    request_data_instance->rootNode = NULL;
    request_data_instance->request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    request_data_instance->httpSessionHdl = NULL;
    request_data_instance->filter_param_handle = CMDC_HEP_PARAMBAG_INVALID_HANDLE;
    request_data_instance->sort_param_handle = CMDC_HEP_PARAMBAG_INVALID_HANDLE;
    request_data_instance->clientHdl = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    return;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Update the info on to the request handle.
 * Takes the VALID values ONLY, ignores other invalid values / handles
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the filter parameters bag hanlde is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_HEP_RCM_UpdateRequestInfo(
                                            CMDC_HEP_API_RequestHandle_t            request_handle,
                                            const CMDC_HEP_Request_Data_Instance*   request_data_instance)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance* pCmdc_HepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_UpdateRequestInfo");

    if((lStatus = CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pCmdc_HepReqDataInstance)) == CMDC_HEP_API_STATUS_OK)
    {
        if(request_data_instance->httpSessionHdl != NULL)
        {
            pCmdc_HepReqDataInstance->httpSessionHdl = request_data_instance->httpSessionHdl;
        }

        if(request_data_instance->rootNode != NULL)
        {
            pCmdc_HepReqDataInstance->rootNode = request_data_instance->rootNode;
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


SYSTEM_STATUS CMDC_HEP_RCM_GetRequestInfo(
                                        CMDC_HEP_API_RequestHandle_t        request_handle,
                                        CMDC_HEP_Request_Data_Instance**    request_data_info)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_GetRequestInfo");

    if(SYSTEMUTIL_THR_MutexLock(&f_Cmdc_Hep_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to lock mutex"));
    }

    if((lStatus = CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, request_data_info)) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Node not found"));
    }

    if(SYSTEMUTIL_THR_MutexUnlock(&f_Cmdc_Hep_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to unlock mutex"));
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Deletes the clones instance of the request data
 * Decrements the usage count for the sort and filter parambag handle, pset string handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 * @param[out]
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the sort parameters bag hanlde is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request handle is invalid. */

void CMDC_HEP_Rcm_DeleteRequestInfo(const CMDC_HEP_Request_Data_Instance *pCmdc_HepReqDataInstance)
{
    CMDC_HEP_FN_ENTRY("CMDC_HEP_Rcm_DeleteRequestInfo");

    if (pCmdc_HepReqDataInstance->rootNode != NULL)
    {
        FreeObject(pCmdc_HepReqDataInstance->rootNode);
    }

    if(pCmdc_HepReqDataInstance->filter_param_handle != CMDC_HEP_PARAMBAG_INVALID_HANDLE)
    {
        if(CMDC_HEP_ParamBag_ParameterBagDestroy(pCmdc_HepReqDataInstance->filter_param_handle) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_WARN(("CMDC_HEP_ParamBag_ParameterBagDestroy for filter_param_handle failed"));
        }
    }

    if(pCmdc_HepReqDataInstance->sort_param_handle != CMDC_HEP_PARAMBAG_INVALID_HANDLE)
    {
        if(CMDC_HEP_ParamBag_ParameterBagDestroy(pCmdc_HepReqDataInstance->sort_param_handle) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_WARN(("CMDC_HEP_ParamBag_ParameterBagDestroy for sort_param_handle failed"));
        }
    }

    CMDC_HEP_FN_EXIT(0);
}

/*!
 * @brief
 * Posts an event to response task.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_RCM_Request_Destroy(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Request_Destroy");

    if(CMDC_HEP_Request_Perfomer_Request_Cancel(request_handle) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_WARN(("CMDC_HEP_Request_Perfomer_Request_Cancel failed"));
    }

    lStatus = CMDC_HEP_PostEventToRespThread(
                                    CMDC_HEP_ITC_DESTROY_REQUEST_EVENT,
                                    (void *)&request_handle,
                                    sizeof(CMDC_HEP_API_RequestHandle_t));

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief 
 * 1) Destroys a created/performed request.
 * 2) Releases all resources associted with the request_handle internally in HEP.
 * 3) If the request is performed, this function implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are independant / seperable entities.
 *   So, anyone can be CMDC_HEP_FREE - by not bothering about the other one.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */
SYSTEM_STATUS CMDC_HEP_RCM_Handle_Request_Destroy(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Request_Data_Instance* pCmdc_HepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Handle_Request_Destroy");

    if (SYSTEMUTIL_THR_MutexLock(&f_Cmdc_Hep_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to lock mutex"));
    }

    if((lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList, (const void *)&request_handle, CMDC_HEP_RequestListCompareRequestHdl))
                                      == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else if((pCmdc_HepReqDataInstance = (CMDC_HEP_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
    }
    else
    {
        if(SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }

        if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }

        CMDC_HEP_Rcm_DeleteRequestInfo(pCmdc_HepReqDataInstance);

        CMDC_HEP_FREE(pCmdc_HepReqDataInstance);

        if(CMDC_HEP_HandleDestroy(request_handle) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_WARN(("CMDC_HEP_HandleDestroy failed"));
        }
        lStatus = CMDC_HEP_API_STATUS_OK;
    }


    if(SYSTEMUTIL_THR_MutexUnlock(&f_Cmdc_Hep_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to unlock mutex"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_RCM_Request_Configure(CMDC_HEP_API_RequestHandle_t request_handle,
                                             CMDC_HEP_API_Config_Parameter_Name_t configPropName,
                                             const void *configPropValue)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance* pcmdc_hepReqDataInstance = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Request_Configure");

    if((lStatus =CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pcmdc_hepReqDataInstance)) == CMDC_HEP_API_STATUS_OK)
    {
        memcpy(&(pcmdc_hepReqDataInstance->req_config_params), configPropValue, sizeof(CMDC_HEP_API_RequestConfigParams_t));
        CMDC_HEP_LOG_INFO(("Request configured successfully"));
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Node not found"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief Destroys request handle related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose request list need to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_RCM_ClientRequestList_Destroy(CMDC_HEP_API_ClientHandle_t clientHdl)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Request_Data_Instance  *pCmdc_HepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_ClientRequestList_Destroy");

    lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestList);

    while(lNode != NULL)
    {
        if((pCmdc_HepReqDataInstance = (CMDC_HEP_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if(clientHdl == pCmdc_HepReqDataInstance->clientHdl)
            {

                if (SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
                }

                if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }

                if(CMDC_HEP_HandleDestroy(pCmdc_HepReqDataInstance->request_handle) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("CMDC_HEP_HandleDestroy failed"));
                }

                CMDC_HEP_Rcm_DeleteRequestInfo(pCmdc_HepReqDataInstance);

                CMDC_HEP_FREE(pCmdc_HepReqDataInstance);
            }
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_rcm_requestList, lNode);
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t CMDC_HEP_RequestListCompareRequestHdl(const void *node, const void *value)
{
    int32_t                         returnVal           = 1;
    CMDC_HEP_API_RequestHandle_t*   requestHandle      = NULL;
    CMDC_HEP_Request_Data_Instance* lReqDataInstance   = NULL;

    lReqDataInstance = (CMDC_HEP_Request_Data_Instance *)node;
    requestHandle = (CMDC_HEP_API_RequestHandle_t *)value;
    if (lReqDataInstance->request_handle == *requestHandle)
    {
        returnVal = 0;
    }

    return returnVal;
}

SYSTEM_STATUS CMDC_HEP_Rcm_GetRequestDataInstance(
                                                CMDC_HEP_API_RequestHandle_t        request_handle, 
                                                CMDC_HEP_Request_Data_Instance**    lReqDataInstance)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Rcm_GetRequestDataInstance");

    if((lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList, (const void *)&request_handle, CMDC_HEP_RequestListCompareRequestHdl))
                              == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else if ((*lReqDataInstance = (CMDC_HEP_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                              CMDC_HEP_Request_Data_Instance **lReqDataInstance)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle");

    httpSessionHdl = httpSessionHdl; /*FOR MISRA WARNING*/
    *lReqDataInstance = NULL;

    lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList,
                                  (const void *)httpSessionHdl,
                                  CMDC_HEP_Rcm_RequestListCompareHttpSessionHdl);

    if(lNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        *lReqDataInstance = (CMDC_HEP_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode);
        if( *lReqDataInstance == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t CMDC_HEP_Rcm_RequestListCompareHttpSessionHdl(const void *node,
                                                             const void * value)
{
    int32_t returnVal = 1;
    CMDC_HEP_Request_Data_Instance *lReqDataInstance = NULL;
    HTTP_API_Handle_t *lHttpSessionHdl = NULL;

    CMDC_HEP_FN_ENTRY("Cmdc_PB_RequestListCompareHttpSessionHdl");

    lReqDataInstance = ((CMDC_HEP_Request_Data_Instance *)node);
    lHttpSessionHdl = (HTTP_API_Handle_t *) value;

    if(lReqDataInstance->httpSessionHdl == lHttpSessionHdl)
    {
        CMDC_HEP_LOG_INFO(("Matching http session: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lReqDataInstance->httpSessionHdl, lHttpSessionHdl));
        returnVal = 0;
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HttpSessionHdls not matching: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lReqDataInstance->httpSessionHdl, lHttpSessionHdl));
    }

    CMDC_HEP_FN_EXIT(returnVal);
    return returnVal;
}


SYSTEM_STATUS CMDC_HEP_RCM_isDeviceInfoNeeded(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance* pcmdc_hepReqDataInstance = NULL;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_isDeviceInfoNeeded");

    if((lStatus =CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pcmdc_hepReqDataInstance)) == CMDC_HEP_API_STATUS_OK)
    {
        switch(pcmdc_hepReqDataInstance->req_config_params.req_id)
        {
            case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION:
            case CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT:
            case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS:
            {
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
            break;

            default:
            {
                CMDC_HEP_LOG_INFO(("Device Info not needed for req_id %u",pcmdc_hepReqDataInstance->req_config_params.req_id));
            }
            break;
        }
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Node not found"));
    }
    
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static Cmdc_Hep_Param_Datatype_t Cmdc_Hep_Rcm_GetParamDataType(
                                                                uint32_t                        uiParamId, 
                                                                CMDC_HEP_ParamBag_Param_Type_t  type)
{
    CMDC_HEP_Filter_Param_Type_t urigParamType = CMDC_HEP_FILTER_PARAM_TYPE_UNDEF;
    Cmdc_Hep_Param_Datatype_t    rcmDataType = CMDC_HEP_PARAM_DATATYPE_UNDEFINED;

    if(type == CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM)
    {
        urigParamType = cmdc_hep_Urlg_GetFilterParamType(uiParamId);
    }
    else
    {
        urigParamType = cmdc_hep_Urlg_GetSortParamType(uiParamId);
    }

    switch(urigParamType)
    {
#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_BOOL:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_BOOL;
            break;
#endif

#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_ENUM:
        case CMDC_HEP_FILTER_PARAM_TYPE_BITFIELD:
#endif
        case CMDC_HEP_FILTER_PARAM_TYPE_INT:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_INT;
            break;

#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_INT64:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_INT64;
            break;

        case CMDC_HEP_FILTER_PARAM_TYPE_SYSLOC:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_SYSTEMLOCATOR;
            break;
#endif
        case CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING;
            break;
#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_SYSLANG:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_SYSTEMLANG;
            break;
#endif

        case CMDC_HEP_FILTER_PARAM_TYPE_SYSTIME:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME;
            break;

        default:
            rcmDataType = CMDC_HEP_PARAM_DATATYPE_UNDEFINED;
            break;
    }
    return rcmDataType;
}

/*!
 * @brief
 * Configure the filter parameters for the request handle.
 * 1) Creates the Parambag - if not created for this request.
 * 2) Associated to the request data instance
 * 3) Sets the filter params on to the Parambag. Overwrites - if already set for the same param
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with CMDC
 * filter_info      - Filter parameters 
 *                    if the request_handle already holds the Filter_type & value 
 *                    and the same filter type is given again in the next API call,
 *                    it'll be overwritten with the given latest value.
 *
 * @param[out]      - None
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the filter params is failed due to invalid for request_handle, filter_params, filter_value, num_filters. */

SYSTEM_STATUS CMDC_HEP_RCM_Set_FilterParams(CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Filter_Info_t*     filter_info)
{
    SYSTEM_STATUS                    lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance   *pcmdc_hepReqDataInstance = NULL;
    CMDC_HEP_ParamBag_Parameter_t     hepParamBagParameter;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Set_FilterParams");

    /* Retrieve the Request Data instance for the request handle */
    if((lStatus = CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pcmdc_hepReqDataInstance)) == CMDC_HEP_API_STATUS_OK)
    {
        /* create parambag if the filter is set for very first time */
        if(pcmdc_hepReqDataInstance->filter_param_handle == CMDC_HEP_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_HEP_ParamBag_Create(&(pcmdc_hepReqDataInstance->filter_param_handle)) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_ParamBag_Create failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
/*If param bag creation is passed*/
        if(CMDC_HEP_API_STATUS_FAILED != lStatus)
        {
            hepParamBagParameter.id              = (CMDC_HEP_PARAMBAG_PARAM_ID)filter_info->filter_param_id;
            hepParamBagParameter.type            = CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM;
            hepParamBagParameter.data_type       = Cmdc_Hep_Rcm_GetParamDataType((uint32_t)filter_info->filter_param_id,
                                                                          hepParamBagParameter.type);
            hepParamBagParameter.data.filterInfo = filter_info;

            /* Set the filter parameter values */
            if(Cmdc_Hep_ParamBag_SetParameter((CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)(pcmdc_hepReqDataInstance->filter_param_handle), &hepParamBagParameter) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_ParamBag_SetParameter failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Filter configured successfully"));
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Node not found for request handle %u",request_handle));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * Clear the filter parameters (few or All) for the request handle.
 * 1) Retrieves the parambag handle for Filter param and clear the requested params in the parambag
 * 2) Ignores the request and returns OK - if no parambag is created yet for Filter params
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * filter_params -  filter params of the type 'CMDC_HEP_API_Filter_Params_t'
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Clearing atleast one of the filter parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing all the filter params failed  or due to invalid values for request_handle, filter_params, num_filters. */

SYSTEM_STATUS CMDC_HEP_Clear_Filter(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Filter_Params_t filter_param)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance  *pcmdc_hepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Clear_Filter");

    /* Retrieve the request data instance for the request_handle provided */
    if(CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pcmdc_hepReqDataInstance) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Node not found"));
    }
    else if(CMDC_HEP_ParamBag_ClearParameters(
                                                pcmdc_hepReqDataInstance->filter_param_handle, 
                                                (CMDC_HEP_PARAMBAG_PARAM_ID *)&filter_param, 
                                                1U) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ParamBag_ClearParameters failed"));
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * Configure the sort parameters for the request handle.
 * 1) Creates the Parambag - if not created for this request
 * 2) Sets the sort params on to the Parambag. Overwrites - if already set for the same param
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with HEP
 * sort_info - List of sort params of the type 'CMDC_HEP_API_Sort_Info_t' & corresponding sort values.
 *            - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *
 *
 * @param[out]
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the sort parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_params, sort_value, num_sort_criteria. */

SYSTEM_STATUS CMDC_HEP_RCM_Set_SortParams(
                                            CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Sort_Info_t*       sort_info)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance* pCmdc_HepReqDataInstance;
    CMDC_HEP_ParamBag_Parameter_t   paramBagParameter;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_SetSortParams");
    
    /* Retrieve the Request Data instance for the request handle */
    if((lStatus = CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pCmdc_HepReqDataInstance)) == CMDC_HEP_API_STATUS_OK)
    {
        /* create parambag if the filter is set for very first time */
        if(pCmdc_HepReqDataInstance->sort_param_handle == CMDC_HEP_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_HEP_ParamBag_Create(&(pCmdc_HepReqDataInstance->sort_param_handle)) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_ParamBag_Create failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
/*If param bag creation is passed*/
        if(CMDC_HEP_API_STATUS_FAILED != lStatus)
        {
         /* Fill in the Sort parameters */
            paramBagParameter.id        = (CMDC_HEP_PARAMBAG_PARAM_ID)((uint32_t)(sort_info->sort_criteria));
            paramBagParameter.type      = CMDC_HEP_PARAMBAG_PARAM_TYPE_SORT_PARAM;
            paramBagParameter.data_type = Cmdc_Hep_Rcm_GetParamDataType((uint32_t)(sort_info->sort_criteria),
                                                                          paramBagParameter.type);
            paramBagParameter.data.sortInfo   = sort_info;

            if(Cmdc_Hep_ParamBag_SetParameter((CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)(pCmdc_HepReqDataInstance->sort_param_handle), &paramBagParameter) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_ParamBag_SetParameter failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Sort parameters configured successfully"));
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Node not found for request handle %u",request_handle));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * Clear the sort parameters for the request handle.
 * 1) Retrieves the parambag handle for sort param and clear the requested params in the parambag
 * 2) Ignores the request and returns OK - if no parambag is created yet for sort params
 *
 * @param[in]
 * request_handle - Client's request Handle registered with HEP
 * sort_params    - Sort param of the type 'CMDC_HEP_API_Sort_Type_t'
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if Clearing atleast one of the sort parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing Clearing all the sort params is failed due to invalid values for request_handle, sort_params, num_sort_criteria. */
SYSTEM_STATUS CMDC_HEP_RCM_Clear_Sort(
                                    CMDC_HEP_API_RequestHandle_t request_handle,
                                    CMDC_HEP_API_Sort_Type_t     sort_param)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance  *pCmdc_HepReqDataInstance;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Clear_Sort");

    /* Retrieve the request data instance for the request_handle provided */
    if(CMDC_HEP_Rcm_GetRequestDataInstance(request_handle, &pCmdc_HepReqDataInstance) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Node not found"));
    }
    else if(CMDC_HEP_ParamBag_ClearParameters(
                                                pCmdc_HepReqDataInstance->sort_param_handle, 
                                                (CMDC_HEP_PARAMBAG_PARAM_ID *)&sort_param, 
                                                1U) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ParamBag_ClearParameters failed"));
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}


