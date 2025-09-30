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
#include <stdlib.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>
#include <systemutil_dlist.h>
#include <systemitc_api.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_statemachine.h"
#include "cmdc_rcm.h"
#include "cmdc_req_perf.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_communication.h"
#include "cmdc_idman_pcm.h"
#include "parser_api.h"

/**
 * extern variables
 */
extern SYSTEMUTIL_CTX_Context cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;
extern SYSTEMUTIL_THR_Mutex_t cmdcRequestConfgMutex;
extern SYSTEMITC_API_QUEUE g_Cmdc_DelayedRequestQueue;
extern bool thread_delayed_request_shutdown;
extern SYSTEMUTIL_THR_Cond_t cmdcConditionDelayedRequest;
extern SYSTEMUTIL_THR_Mutex_t g_cmdcGlobalVariableMutex;


/**
 * #define macros
 */
#define CMDC_RCM_MAX_REQUESTS 100U


/**
 * static variable declarations
 */
static SYSTEMALARM_ALARM_HANDLE f_timerDelayedRequest;
static SYSTEMUTIL_DLIST_List_t f_rcm_requestList = NULL;
static SYSTEMUTIL_DLIST_List_t f_rcm_requestListDelay = NULL;
static SYSTEMUTIL_THR_Mutex_t g_Cmdc_RcmMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/**
 * static function declarations
 */
static int32_t Cmdc_RequestListCompareRequestHdl(const void *node, const void * value);
static Cmdc_Param_Datatype_t Cmdc_Rcm_GetParamDataType(uint32_t uiParamId, CMDC_ParamBag_Param_Type_t type);
static SYSTEM_STATUS Cmdc_Rcm_DeleteRequestInfo(CMDC_Request_Data_Instance *pCmdcReqDataInstance);
static SYSTEM_STATUS Cmdc_Rcm_CopyConfigParams(const CMDC_API_Request_Config_Params_t *req_config_params,
                                               CMDC_Request_Data_Instance       *pDestRequestDataInstance);
static SYSTEM_STATUS CMDC_RCM_Request_Configure(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void *configPropValue);
static SYSTEM_STATUS CMDC_RCM_SetFilterParams(CMDC_API_Request_Handle request_handle,
                                       uint32_t num_filters,
                                       CMDC_API_Filter_Info_t *filter_info);
static SYSTEM_STATUS CMDC_RCM_SetSortParams(CMDC_API_Request_Handle request_handle,
                                         uint32_t num_sort_criteria,
                                     CMDC_API_Sort_Info_t *sort_info);
static SYSTEM_STATUS CMDC_RCM_ClearFilter(CMDC_API_Request_Handle request_handle,
                                   uint32_t num_filters,
                                   CMDC_API_Filter_Params_t *filter_params);
static SYSTEM_STATUS CMDC_RCM_ClearSort(CMDC_API_Request_Handle request_handle,
                                 uint32_t num_sort_criteria,
                                 CMDC_API_PB_Sort_Type_t *sort_params);

static SYSTEM_STATUS CMDC_RCM_setPropertySetId(const uint8_t *propSetStr, CMDC_Request_Data_Instance *cmdcReqDataInstance);


/*!
 * @brief
 *  Initialize CMDC Request Configurator Manager Module
 *  This should be called when CMDC client is initialized.
 *
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Init() failed
 */

SYSTEM_STATUS CMDC_RCM_Init(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("CMDC_RCM_Init");

    if (Cmdc_ListCreate(&f_rcm_requestList, CMDC_RCM_MAX_REQUESTS) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else if (Cmdc_ListCreate(&f_rcm_requestListDelay, CMDC_RCM_MAX_REQUESTS) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_ParamBag_Initialze())
    {
        CMDC_LOG_ERROR(("CMDC_ParamBag_Initialze failed"));
    }
    else
    {
        CMDC_LOG_INFO(("request list created and CMDC_ParamBag initialized successfully"));
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 *  Terminate CMDC RCM module
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Terminate() failed
 */

SYSTEM_STATUS CMDC_RCM_Terminate(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    CMDC_API_Request_Handle request_handle;

    CMDC_FN_ENTRY("CMDC_RCM_Terminate");

    lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestList);
    while(lNode != NULL)
    {
        if((pCmdcReqDataInstance = (CMDC_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            request_handle = pCmdcReqDataInstance->request_handle;
            if(Cmdc_Rcm_DeleteRequestInfo(pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("Cmdc_Rcm_DeleteRequestInfo failed"));
            }

            CMDC_FREE(pCmdcReqDataInstance);
            pCmdcReqDataInstance = NULL;

            if(SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }

            if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

            if(Cmdc_HandleDestroy(request_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("Cmdc_HandleDestroy failed"));
            }
        }

        lNode = SYSTEMUTIL_DLIST_Next(f_rcm_requestList, lNode);
    }

    (void)Cmdc_ListDestroy(f_rcm_requestList);

    lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestListDelay);
    while(lNode != NULL)
    {
        if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }
        lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestListDelay);
    }
    (void)Cmdc_ListDestroy(f_rcm_requestListDelay); /* TODO : remove nodes first */

    if(CMDC_API_STATUS_OK != CMDC_ParamBag_Destroy())
    {
        CMDC_LOG_ERROR(("CMDC_ParamBag_Destroy failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    f_rcm_requestList = NULL;
    f_rcm_requestListDelay = NULL;

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC request further
 *
 * @retval CMDC_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS CMDC_RCM_Create_Request_Handle(CMDC_API_Client_Handle client_handle,
                                             CMDC_API_Request_Handle *request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance      *requestDataInstance;
    SYSTEMUTIL_DLIST_ListNode_t     lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_STATE                      previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_RCM_Create_Request_Handle");

    do
    {
        requestDataInstance = (CMDC_Request_Data_Instance *)CMDC_MALLOC(sizeof(CMDC_Request_Data_Instance));
        if(requestDataInstance == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed for requestDataInstance"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        CMDC_RCM_InitializeRequestInfo(requestDataInstance);
        requestDataInstance->clientHdl = client_handle;

        if(Cmdc_HandleCreate(requestDataInstance, &(requestDataInstance->request_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
            CMDC_FREE(requestDataInstance);
            requestDataInstance = NULL;
            break;
        }

        if(SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, requestDataInstance) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            Cmdc_HandleDestroy(requestDataInstance->request_handle);
            CMDC_FREE(requestDataInstance);
            requestDataInstance = NULL;
            break;
        }

        if(SYSTEMUTIL_DLIST_Append(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
            Cmdc_HandleDestroy(requestDataInstance->request_handle);
            CMDC_FREE(requestDataInstance);
            requestDataInstance = NULL;
            if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
            break;
        }

        if(CMDC_API_STATUS_OK == attempt_to_state_Change(requestDataInstance->request_handle,
                                                         NULL,
                                                         CMDC_EVENT_CREATE,
                                                         &previous_state))
        {
#if CMDC_REQ_RESP_DBG
            if(client_handle != 0U)/*excluding CMDC self queries*/
            {
                CMDC_LOG_MIL(("MEMDBG:CRTREQ: %0x %s", requestDataInstance->request_handle, Cmdc_GetClientName(client_handle)));
            }
#endif

            *request_handle = requestDataInstance->request_handle;
            lStatus = CMDC_API_STATUS_OK;
        }

     }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * Called from CMDC_API_Request_Configure().
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * configPropName - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 * @param[out]
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

static SYSTEM_STATUS CMDC_RCM_Request_Configure(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void *configPropValue)
{
    SYSTEM_STATUS                    lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance       *cmdcReqDataInstance;
    CMDC_API_Request_Config_Params_t *requestConfigParam;
    CMDC_API_Request_Config_Randomize_Params_t *requestRandomConfigParam;
    uint8_t                          *lpropertySetStr = NULL;

    CMDC_FN_ENTRY("CMDC_RCM_Request_Configure");

    do
    {

        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &cmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Node not found"));
            break;
        }

        if (CMDC_API_REQUEST_CONFIG_PARAMS == configPropName)
        {
            requestConfigParam = (CMDC_API_Request_Config_Params_t *)configPropValue;

            if(cmdcReqDataInstance->req_config_params.prop_set_id != NULL)
            {
                CMDC_FREE(cmdcReqDataInstance->req_config_params.prop_set_id);
                cmdcReqDataInstance->req_config_params.prop_set_id = NULL;
            }

            memcpy(&(cmdcReqDataInstance->req_config_params), configPropValue, sizeof(CMDC_API_Request_Config_Params_t));

            if(requestConfigParam->prop_set_id != NULL)
            {
                if (CMDC_API_STATUS_OK != CMDC_RCM_setPropertySetId((const uint8_t *)requestConfigParam->prop_set_id, cmdcReqDataInstance))
                {
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
            }
            else
            {
                if(CMDC_PCM_FindPsetStr(cmdcReqDataInstance->req_config_params.prop_collection_handle, &lpropertySetStr, cmdcReqDataInstance->req_config_params.reqId) == CMDC_API_STATUS_OK)
                {
                    if (CMDC_API_STATUS_OK != CMDC_RCM_setPropertySetId((const uint8_t *)lpropertySetStr, cmdcReqDataInstance))
                    {
                        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                        break;
                    }
                }
            }
        }
        else if (CMDC_API_REQUEST_RANDOMIZE_CONFIG_PARAMS == configPropName)
        {
            requestRandomConfigParam = (CMDC_API_Request_Config_Randomize_Params_t*)configPropValue;
            cmdcReqDataInstance->req_random_config_params.useRandom = requestRandomConfigParam->useRandom;
            cmdcReqDataInstance->req_random_config_params.randomValue = requestRandomConfigParam->randomValue;
        }
        else
        {
            CMDC_LOG_ERROR(("configPropName %s not valid", configPropName));
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS CMDC_RCM_setPropertySetId(const uint8_t *propSetStr, CMDC_Request_Data_Instance *cmdcReqDataInstance)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_RCM_setPropertySetId");

    cmdcReqDataInstance->req_config_params.prop_set_id = (uint8_t *)CMDC_MALLOC((uint32_t)(strlen((char *)propSetStr) + 1U));
    if(cmdcReqDataInstance->req_config_params.prop_set_id == NULL)
    {
        CMDC_LOG_ERROR(("memory allocation failed for property set id"));
        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        strcpy((char *)cmdcReqDataInstance->req_config_params.prop_set_id,
               (const char *)propSetStr);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_RCM_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void * configPropValue)
{
    SYSTEM_STATUS                    lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance       *cmdcReqDataInstance;
    CMDC_API_Request_Config_Params_t *requestConfigParam;
    CMDC_API_Request_Config_Randomize_Params_t *requestConfigRandomParam;

    CMDC_FN_ENTRY("CMDC_RCM_Retrieve_Request_Params");

    if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &cmdcReqDataInstance) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Node not found"));
    }
    else if(CMDC_API_REQUEST_CONFIG_PARAMS == configPropName)
    {
        requestConfigParam = (CMDC_API_Request_Config_Params_t *)configPropValue;
        memcpy(requestConfigParam, &(cmdcReqDataInstance->req_config_params), sizeof(CMDC_API_Request_Config_Params_t));

        if((cmdcReqDataInstance->req_config_params.prop_set_id != NULL) &&
           (requestConfigParam->prop_set_id != NULL))
        {
            strcpy((char *)requestConfigParam->prop_set_id, (const char *)cmdcReqDataInstance->req_config_params.prop_set_id);
        }
        lStatus = CMDC_API_STATUS_OK;
    }
    else if(CMDC_API_REQUEST_RANDOMIZE_CONFIG_PARAMS == configPropName)
    {
        requestConfigRandomParam = (CMDC_API_Request_Config_Randomize_Params_t *)configPropValue;
        memcpy(requestConfigRandomParam, &(cmdcReqDataInstance->req_random_config_params), sizeof(CMDC_API_Request_Config_Randomize_Params_t));
        lStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        /*Misra*/
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * Configure the filter parameters for the request handle.
 * 1) Creates the Parambag - if not created for this request.
 * 2) Associated to the request data instance
 * 3) Sets the filter params on to the Parambag. Overwrites - if already set for the same param
 *
 * Called from CMDC_API_SetFilterParams
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_filters - Number of filters passed in 'filter_info'
 * filter_info - List of filter params of the type 'CMDC_API_Filter_Params_t' & corresponding filter values
 *            - if the request_handle already holds the Filter_type & value and the same filter type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the filter params is failed due to invalid / NULL values for request_handle, filter_params, filter_value, num_filters. */

static SYSTEM_STATUS CMDC_RCM_SetFilterParams(CMDC_API_Request_Handle request_handle,
                                       uint32_t num_filters,
                                       CMDC_API_Filter_Info_t *filter_info)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    CMDC_ParamBag_Parameter_t   paramBagParameter;
    uint32_t                    uiIndex;
    uint32_t                    num_filters_failed = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_SetFilterParams");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Node not found"));
            break;
        }

        if(pCmdcReqDataInstance->filter_param_handle == CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_Create(&pCmdcReqDataInstance->filter_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_Create failed"));
                break;
            }
        }

        for(uiIndex = 0U; uiIndex < num_filters; uiIndex++)
        {
            paramBagParameter.id              = (CMDC_PARAMBAG_PARAM_ID)filter_info[uiIndex].filter_param_id;
            paramBagParameter.type            = CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM;
            paramBagParameter.data_type       = Cmdc_Rcm_GetParamDataType((uint32_t)filter_info[uiIndex].filter_param_id,
                                                                          paramBagParameter.type);
            paramBagParameter.data.filterInfo = &filter_info[uiIndex];

            if(CMDC_ParamBag_SetParameter(pCmdcReqDataInstance->filter_param_handle, &paramBagParameter, 1U) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_SetParameter failed"));
                num_filters_failed++;
                /*assuming if setParameter for one param failed still for other params it might succeed*/
            }
#ifdef CMDC_FILTER_INFO/*Enable this define to know the filters set*/
            else
            {
                CMDC_LOG_INFO(("filter %d is set", filter_info[uiIndex].filter_param_id));
            }

#endif
        }
        if(num_filters_failed == num_filters)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_SetParameter, ALL filters failed"));
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * Configure the sort parameters for the request handle.
 * 1) Creates the Parambag - if not created for this request
 * 2) Associated to the request data instance by calling CMDC_RDM_UpdateRequestInfo()
 * 3) Sets the sort params on to the Parambag. Overwrites - if already set for the same param
 *
 * Called from CMDC_API_SetSortParams
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_sort_criteria - Number of sort parms passed in 'sort_params'
 * sort_info - List of sort params of the type 'CMDC_API_Sort_Parameters_t' & corresponding sort values.
 *            - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_params, sort_value, num_sort_criteria. */

static SYSTEM_STATUS CMDC_RCM_SetSortParams(CMDC_API_Request_Handle request_handle,
                                         uint32_t num_sort_criteria,
                                     CMDC_API_Sort_Info_t *sort_info)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    CMDC_ParamBag_Parameter_t   paramBagParameter;
    uint32_t                    uiIndex;

    CMDC_FN_ENTRY("CMDC_RCM_SetSortParams");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Node not found"));
            break;
        }

        if(pCmdcReqDataInstance->sort_param_handle == CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_Create(&pCmdcReqDataInstance->sort_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_Create failed"));
                break;
            }
        }

        for(uiIndex = 0U; uiIndex < num_sort_criteria; uiIndex++)
        {
            paramBagParameter.id              = (CMDC_PARAMBAG_PARAM_ID)((uint32_t)(sort_info[uiIndex].sort_criteria));
            paramBagParameter.type            = CMDC_PARAMBAG_PARAM_TYPE_SORT_PARAM;
            paramBagParameter.data_type       = Cmdc_Rcm_GetParamDataType((uint32_t)(sort_info[uiIndex].sort_criteria),
                                                                          paramBagParameter.type);
            paramBagParameter.data.sortInfo   = &sort_info[uiIndex];

            if(CMDC_ParamBag_SetParameter(pCmdcReqDataInstance->sort_param_handle, &paramBagParameter, 1U) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_SetParameter failed"));
                /*assuming if setParameter for one param failed still for other params it might succeed*/
            }
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_RCM_GetCommOptionHostHeaderValue(uint32_t numCommOptions,
                                                    const CMDC_API_Comm_Options_t *commOptions,
                                                    SYSTEMSTRING_Handle *value)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t indx = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_GetCommOptionHostHeaderValue");

    if((0U != numCommOptions) && (NULL != commOptions))
    {
        /* find the entry to host header option */
        for(indx = 0U; indx < numCommOptions; indx++)
        {
            if(CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER == commOptions[indx].option)
            {
                if((NULL != commOptions[indx].option_value) && (0U != commOptions[indx].num_values))
                {
                    *value = commOptions[indx].option_value[0].string_value;
                    retStatus = CMDC_API_STATUS_OK;
                    CMDC_LOG_INFO(("Host entity header value system-string hndl = 0x%X", *value));
                }
                break;
            }
        }
    }
    else
    {
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS CMDC_RCM_ClearCommunicationParams(uint32_t numCommOptions,
                                                       CMDC_API_Comm_Options_t *commOptions)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t indx = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_ClearCommunicationParams");

    if((0U != numCommOptions) && (NULL != commOptions))
    {
        for(indx = 0U; indx < numCommOptions; indx++)
        {
            if((0U != commOptions[indx].num_values) && (NULL != commOptions[indx].option_value))
            {
                /* free-ing the option values */
                switch(commOptions[indx].option)
                {
                    case CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER:
                    {
                        /** Since we would have copied only one value during CMDC_RCM_CopyCommunicationParam
                         * we are freeing/destroying only first system-string value.
                         */
                        (void)SYSTEMSTRING_Destroy(commOptions[indx].option_value[0].string_value);
                        commOptions[indx].option_value[0].string_value = SYSTEMSTRING_NULL_HANDLE;
                    }
                    break;

                    default:
                    {
                        CMDC_LOG_ERROR(("Invalid/Un-handled communication option"));
                    }
                    break;
                }

                CMDC_FREE(commOptions[indx].option_value);
                commOptions[indx].option_value = NULL;
                commOptions[indx].num_values = 0U;
            }
        }

        retStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS CMDC_RCM_CopyCommunicationParam(CMDC_API_Comm_Options_t *to,
                                                     const CMDC_API_Comm_Options_t *from)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS status;
    uint32_t allocSize = 0U;
    CMDC_API_Comm_Option_value_t *tempPtr = NULL;

    CMDC_FN_ENTRY("CMDC_RCM_CopyCommunicationParam");

    if((0U != from->num_values) && (NULL != from->option_value))
    {
        allocSize = ((from->num_values) * sizeof(CMDC_API_Comm_Option_value_t));
        tempPtr = (CMDC_API_Comm_Option_value_t *)CMDC_MALLOC(allocSize);

        if(NULL != tempPtr)
        {
            memset((void *)tempPtr, 0x0, allocSize);

            /* copy the option values */
            switch(from->option)
            {
                case CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER:
                {
                    /* copying only first value as this option expects single input */
                    status = SYSTEMSTRING_Clone(from->option_value[0].string_value,
                                                &(tempPtr[0].string_value));

                    if(SYSTEMSTRING_STATUS_OK != status)
                    {
                        CMDC_LOG_ERROR(("SYSTEMSTRING_Clone failed with status = 0x%X", status));
                        retStatus = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        retStatus = CMDC_API_STATUS_OK;
                    }
                }
                break;

                default:
                {
                    retStatus = CMDC_API_STATUS_FAILED;
                    CMDC_LOG_ERROR(("Invalid/Unhandled communication option set"));
                }
                break;
            }

            /* initiate clean-up in failure case */
            if(CMDC_API_STATUS_OK != retStatus)
            {
                CMDC_FREE(tempPtr);
                tempPtr = NULL;
            }
            else
            {
                to->option = from->option;
                to->num_values = from->num_values;
                to->option_value = tempPtr;
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC Memory allocation request failed"));
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS CMDC_RCM_SetCommunicationParams(CMDC_API_Request_Handle request_handle,
                                              uint32_t num_options,
                                              const CMDC_API_Comm_Options_t *options)
{
    CMDC_Request_Data_Instance *pCmdcReqDataInstance = NULL;
    CMDC_API_Comm_Options_t *tempPtr = NULL;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t indx = 0U;
    uint32_t allocSize = 0U;
    uint32_t numCopied = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_SetCommunicationParams");

    /* get the reference to request node */
    retStatus = Cmdc_Rcm_GetRequestDataInstance(request_handle,
                                                &pCmdcReqDataInstance);

    if(CMDC_API_STATUS_OK == retStatus)
    {
        /* allocate the memory for holding the options */
        allocSize = (num_options * sizeof(CMDC_API_Comm_Options_t));
        tempPtr = (CMDC_API_Comm_Options_t *)CMDC_MALLOC(allocSize);

        if(NULL != tempPtr)
        {
            memset((void *)tempPtr, 0x0, allocSize);

            /* copy the options passed */
            for(indx = 0U; indx < num_options; indx++)
            {
                retStatus = CMDC_RCM_CopyCommunicationParam(&(tempPtr[indx]),
                                                            &(options[indx]));

                if(CMDC_API_STATUS_OK != retStatus)
                {
                    CMDC_LOG_ERROR(("CMDC_RCM_CopyCommunicationParam returned status = 0x%X", retStatus));
                    break;
                }
                numCopied++;    /* copied succesfully */
            }

            /* initiate clean-up incase of failure */
            if(numCopied == num_options)
            {
                pCmdcReqDataInstance->numCommOptions = num_options;
                pCmdcReqDataInstance->commOptions = tempPtr;
            }
            else
            {
                CMDC_RCM_ClearCommunicationParams(numCopied, tempPtr);
                CMDC_FREE(tempPtr);
                tempPtr = NULL;
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC Memory allocation request failed"));
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("request node not found"));
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/*!
 * @brief
 * Clear the filter parameters (few or All) for the request handle.
 * 1) Retrieves the parambag handle for Filter param and clear the requested params in the parambag
 * 2) Ignores the request and returns OK - if no parambag is created yet for Filter params
 *
 * Called from CMDC_API_ClearFilter
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_filters - Number of filters passed in 'filter_params'
 *          - Deletes all filters set until now for this request if num_filters = 0
 * filter_params - List of filter params of the type 'CMDC_API_Filter_Params_t'
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Clearing atleast one of the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing all the filter params failed  or due to invalid / NULL values for request_handle, filter_params, num_filters. */

static SYSTEM_STATUS CMDC_RCM_ClearFilter(CMDC_API_Request_Handle request_handle,
                                           uint32_t num_filters,
                                           CMDC_API_Filter_Params_t *filter_params)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;

    CMDC_FN_ENTRY("CMDC_RCM_ClearFilter");

    if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Node not found"));
    }
    else
    {
        if(num_filters == 0U)
        {
            if(CMDC_API_STATUS_OK != (lStatus = CMDC_ParamBag_DeleteAllNodes(pCmdcReqDataInstance->filter_param_handle)))
            {
                CMDC_LOG_ERROR(("Node not found"));
            }
        }
        else
        {
            if((lStatus = CMDC_ParamBag_ClearParameters(pCmdcReqDataInstance->filter_param_handle, (CMDC_PARAMBAG_PARAM_ID *)filter_params, num_filters)) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_ClearParameters failed"));
            }
        }
    }

    if(CMDC_API_STATUS_OK != lStatus)
    {
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * Clear the sort parameters (few or All) for the request handle.
 * 1) Retrieves the parambag handle for sort param and clear the requested params in the parambag
 * 2) Ignores the request and returns OK - if no parambag is created yet for sort params
 *
 * Called from CMDC_API_ClearSort
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_sort_criteria - Number of sort parms passed in 'sort_params'
 *               - Deletes all Sort set until now for this request if num_sort = 0
 * sort_params - List of sort params of the type 'CMDC_API_Sort_Parameters_t'
 *
 *
 * @retval CMDC_API_STATUS_OK - if Clearing atleast one of the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing Clearing all the sort params is failed due to invalid / NULL values for request_handle, sort_params, num_sort_criteria. */

static SYSTEM_STATUS CMDC_RCM_ClearSort(CMDC_API_Request_Handle request_handle,
                                         uint32_t num_sort_criteria,
                                         CMDC_API_PB_Sort_Type_t *sort_params)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;

    CMDC_FN_ENTRY("CMDC_RCM_ClearSort");

    if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Node not found"));
    }
    else
    {
        if(num_sort_criteria == 0U)
        {
            if(CMDC_API_STATUS_OK != (lStatus = CMDC_ParamBag_DeleteAllNodes(pCmdcReqDataInstance->sort_param_handle)))
            {
                CMDC_LOG_ERROR(("Node not found"));
            }
        }
        else
        {
            if((lStatus = (CMDC_ParamBag_ClearParameters(pCmdcReqDataInstance->sort_param_handle, (CMDC_PARAMBAG_PARAM_ID *)sort_params, num_sort_criteria))) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_ClearParameters failed"));
            }
        }
    }

    if(CMDC_API_STATUS_OK != lStatus)
    {
        lStatus = CMDC_API_STATUS_FAILED;
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * initialize the info on to the request handle.
 *
 * @param[in]
 * request_data_instance - Data associated to the request.
 *
 */
void CMDC_RCM_InitializeRequestInfo(CMDC_Request_Data_Instance *request_data_instance)
{
    CMDC_FN_ENTRY("CMDC_RCM_InitializeRequestInfo");

    request_data_instance->req_config_params.reqId = CMDC_API_RETRIEVAL_TYPE_UNDEF;
    request_data_instance->req_config_params.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
    request_data_instance->req_config_params.callback = NULL;
    request_data_instance->req_config_params.prop_set_id = NULL;
    request_data_instance->req_config_params.user_tag = 0U;
    request_data_instance->req_random_config_params.useRandom = false;
    request_data_instance->req_random_config_params.randomValue = 0U;
    request_data_instance->request_handle = 0U;
    request_data_instance->filter_param_handle = CMDC_PARAMBAG_INVALID_HANDLE;
    request_data_instance->sort_param_handle = CMDC_PARAMBAG_INVALID_HANDLE;
    request_data_instance->httpSessionHdl = NULL;
    request_data_instance->ExtndErrorInfo = NULL;
    request_data_instance->numCommOptions = 0U;
    request_data_instance->commOptions = NULL;
    request_data_instance->state.stateVariable = CMDC_STATE_READY;
    request_data_instance->cookie = CMDC_COOKIE_TYPE_UNDEF;
    request_data_instance->rootNode = NULL;
    CMDC_FN_EXIT(0);
    return;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Update the info on to the request handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Updating the request handle info is successful.
 * @retval CMDC_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_RCM_UpdateRequestInfo(CMDC_API_Request_Handle request_handle,
                                         const CMDC_Request_Data_Instance *request_data_instance)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    uint32_t                    lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_UpdateRequestInfo");

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) == SYSTEMUTIL_STATUS_OK)
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Node not found"));
        }
        else
        {
            if(NULL != request_data_instance->req_config_params.prop_set_id)
            {
                lStrLen = (uint32_t)(strlen((const char *)(request_data_instance->req_config_params.prop_set_id)) + 1U);
                if(NULL == pCmdcReqDataInstance->req_config_params.prop_set_id)
                {
                    pCmdcReqDataInstance->req_config_params.prop_set_id = (uint8_t *)CMDC_MALLOC(lStrLen);
                }
                else
                {
                    pCmdcReqDataInstance->req_config_params.prop_set_id = (uint8_t *)CMDC_REALLOC(pCmdcReqDataInstance->req_config_params.prop_set_id, lStrLen);
                }

                if(NULL != pCmdcReqDataInstance->req_config_params.prop_set_id)
                {
                    memset(pCmdcReqDataInstance->req_config_params.prop_set_id, 0, (size_t)lStrLen);
                    strcpy((char *)pCmdcReqDataInstance->req_config_params.prop_set_id, (const char *)request_data_instance->req_config_params.prop_set_id);
                }
                else
                {
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }

                if(request_data_instance->rootNode != NULL)
                {
                    pCmdcReqDataInstance->rootNode = request_data_instance->rootNode;
                }
            }

            /*CQ : ULive01271762*/
            /*If request_data_instance->httpSessionHdl = NULL , then request_handle will not be updated*/
            /*Hence removed the NULL check*/

            pCmdcReqDataInstance->httpSessionHdl = request_data_instance->httpSessionHdl;
            if(lStatus != CMDC_API_STATUS_MEMORY_UNAVAILABLE)
            {
                lStatus = CMDC_API_STATUS_OK;
            }

        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


SYSTEM_STATUS CMDC_RCM_GetRequestInfo(CMDC_API_Request_Handle request_handle,
                                      CMDC_Request_Data_Instance **request_data_info)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_RCM_GetRequestInfo");

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
/* Run time initialization leads to multiple inits of this Mutex as this API can be called Multiple times */
/* So initialing them statically once using SYSTEMUTIL_THR_MUTEX_INITIALIZER at the time of declaration */
/* Note : This cannot be supported on HDI */
#if 0
        /* evolution: check whether mutex is initialized or not */
    if(g_Cmdc_RcmMutex.os_event == 0)
    {
        CMDC_LOG_INFO(("Mutex was not initialized"));
        SYSTEMUTIL_THR_MutexInit(&g_Cmdc_RcmMutex, NULL, NULL);
    }
#endif
#endif

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }

    if((lStatus = Cmdc_Rcm_GetRequestDataInstance(request_handle, request_data_info)) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Node not found"));
    }

    if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to unlock mutex"));
    }

    return lStatus;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Deletes the clones instance of the request data
 * Decrements the usage count for the sort and filter parambag handle, pset string handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 * @param[out]
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters bag hanlde is successful.
 * @retval CMDC_API_STATUS_FAILED - if request handle is invalid. */

static SYSTEM_STATUS Cmdc_Rcm_DeleteRequestInfo(CMDC_Request_Data_Instance *pCmdcReqDataInstance)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_Rcm_DeleteRequestInfo");

    do
    {

        if(pCmdcReqDataInstance->req_config_params.prop_set_id != NULL)
        {
            CMDC_FREE(pCmdcReqDataInstance->req_config_params.prop_set_id);
            pCmdcReqDataInstance->req_config_params.prop_set_id = NULL;
        }

        if(pCmdcReqDataInstance->filter_param_handle != CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_ParameterBagDestroy(pCmdcReqDataInstance->filter_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_ParamBag_ParameterBagDestroy for filter_param_handle failed"));
            }
        }

        if(pCmdcReqDataInstance->sort_param_handle != CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_ParameterBagDestroy(pCmdcReqDataInstance->sort_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_ParamBag_ParameterBagDestroy for sort_param_handle failed"));
            }
        }

        /* Free the communication options if any */
        if(NULL != pCmdcReqDataInstance->commOptions)
        {
            (void)CMDC_RCM_ClearCommunicationParams(pCmdcReqDataInstance->numCommOptions,
                                                    pCmdcReqDataInstance->commOptions);

            CMDC_FREE(pCmdcReqDataInstance->commOptions);
            pCmdcReqDataInstance->commOptions = NULL;
            pCmdcReqDataInstance->numCommOptions = 0U;
        }

         /*Free the commOptionsHeaderList if any*/
         if(NULL != pCmdcReqDataInstance->commOptionsHeaderList )
         {
            HTTP_API_SlistFreeAll(pCmdcReqDataInstance->commOptionsHeaderList);
            pCmdcReqDataInstance->commOptionsHeaderList = NULL;
         }

        /* Free the extendedErrorInfo if any */
        if(NULL != pCmdcReqDataInstance->ExtndErrorInfo)
        {
            (void)CMDC_RCM_Free_ExtndErrorInfo(pCmdcReqDataInstance->ExtndErrorInfo);
            pCmdcReqDataInstance->ExtndErrorInfo = NULL;
        }

        if(pCmdcReqDataInstance->rootNode != NULL)
        {
            FreeObject(pCmdcReqDataInstance->rootNode);
        }

        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are independant / seperable entities.
 *   So, anyone can be CMDC_FREEd - by not bothering about the other one.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_RCM_Request_Destroy(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    CMDC_API_Client_Handle      lClientHandle;

    CMDC_FN_ENTRY("CMDC_RCM_Request_Destroy");

    do
    {
        if(CMDC_Request_Perfomer_Request_Cancel(request_handle) != CMDC_API_STATUS_OK)
        {
            /*making it info because, during normal operation this fails all the time*/
            CMDC_LOG_INFO(("CMDC_Request_Perfomer_Request_Cancel failed"));
        }

        if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to lock mutex"));
        }

        if((lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList,
                                          (const void *)&request_handle,
                                          Cmdc_RequestListCompareRequestHdl))
                                          == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            break;
        }

/*TO DO Add event for state transition, DESTROY_COMPLETE*/
        if((pCmdcReqDataInstance = (CMDC_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            break;
        }

        lClientHandle = pCmdcReqDataInstance->clientHdl;

        if(Cmdc_Rcm_DeleteRequestInfo(pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("Cmdc_Rcm_DeleteRequestInfo failed"));
        }

        CMDC_FREE(pCmdcReqDataInstance);
        pCmdcReqDataInstance = NULL;

        if(SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }

        if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }

        if(Cmdc_HandleDestroy(request_handle) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("Cmdc_HandleDestroy failed"));
        }


#if CMDC_REQ_RESP_DBG
        if(lClientHandle != 0U)/*excluding CMDC self requests*/
        {
            CMDC_LOG_MIL(("MEMDBG:DELREQ: %0x %s", request_handle, Cmdc_GetClientName(lClientHandle)));
        }
#endif
        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to unlock mutex"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief Destroys request handle related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose request list need to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_RCM_ClientRequestList_Destroy(CMDC_API_Client_Handle clientHdl)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Request_Data_Instance  *pCmdcReqDataInstance;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_FN_ENTRY("CMDC_RCM_ClientRequestList_Destroy");

    lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestList);

    while(lNode != NULL)
    {
        if((pCmdcReqDataInstance = (CMDC_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if(clientHdl == pCmdcReqDataInstance->clientHdl)
            {
                if(CMDC_API_STATUS_OK == attempt_to_state_Change(pCmdcReqDataInstance->request_handle,
                                                                 NULL,
                                                                 CMDC_EVENT_INITIATE_DESTROY,
                                                                 &previous_state))
                {
                    request_handle = pCmdcReqDataInstance->request_handle;
                    if(Cmdc_Rcm_DeleteRequestInfo(pCmdcReqDataInstance) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_WARN(("Cmdc_Rcm_DeleteRequestInfo failed"));
                    }

                    CMDC_FREE(pCmdcReqDataInstance);
                    pCmdcReqDataInstance = NULL;

                    if(SYSTEMUTIL_DLIST_Remove(f_rcm_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
                    }

                    if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }

                    if(Cmdc_HandleDestroy(request_handle) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_WARN(("Cmdc_HandleDestroy failed"));
                    }
                }
                else
                {
                    CMDC_LOG_INFO(("Request has been canceled/destroyed"));
                }
            }
        }

        lNode = SYSTEMUTIL_DLIST_Next(f_rcm_requestList, lNode);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the request handle
 *
 * 1) Creates new request handle
 * 2) Copies all the filter, sort and configuration info from from the source request to destination request handle
 *
 * @param[in]
 * request_handle - Request which is already created and configured
 * @param[out]
 * cloned_request_handle - pointer to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Clone_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Clone_Request() failed
 */
SYSTEM_STATUS CMDC_RCM_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance      *pSrcRequestDataInstance;
    CMDC_Request_Data_Instance      *pDestRequestDataInstance;
    CMDC_API_Request_Handle         new_request_handle;
    CMDC_STATE                      prevState = CMDC_STATE_READY;

    CMDC_FN_ENTRY("CMDC_RCM_Clone_Request");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pSrcRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed for request handle = %0x", request_handle));
            break;
        }

        if(CMDC_RCM_Create_Request_Handle(pSrcRequestDataInstance->clientHdl, &new_request_handle) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_Create_Request_Handle failed"));
            break;
        }

        if(Cmdc_Rcm_GetRequestDataInstance(new_request_handle, &pDestRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed for request handle = %0x", new_request_handle));
            break;
        }

        if(Cmdc_Rcm_CopyConfigParams(&pSrcRequestDataInstance->req_config_params, pDestRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_CopyConfigParams is failed"));
            break;
        }

        if(pSrcRequestDataInstance->filter_param_handle != CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_CopyParameterBag(pSrcRequestDataInstance->filter_param_handle, &pDestRequestDataInstance->filter_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_CopyParameterBag is failed"));
                break;
            }
        }

        if(pSrcRequestDataInstance->sort_param_handle != CMDC_PARAMBAG_INVALID_HANDLE)
        {
            if(CMDC_ParamBag_CopyParameterBag(pSrcRequestDataInstance->sort_param_handle, &pDestRequestDataInstance->sort_param_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_ParamBag_CopyParameterBag is failed"));
                break;
            }
        }

        /* we shouldn't be copying the error response */
        pDestRequestDataInstance->ExtndErrorInfo = NULL;

        /* At present we are not copying communication params */
        pDestRequestDataInstance->numCommOptions = 0U;
        pDestRequestDataInstance->commOptions = NULL;
        pDestRequestDataInstance->httpSessionHdl = NULL;
        /*pDestRequestDataInstance->rootNode = NULL;*/ /*TBD need to copy this ?*/

        (void)attempt_to_state_Change(new_request_handle,
                                      NULL,
                                      CMDC_EVENT_CREATE,
                                      &prevState);

        *cloned_request_handle = new_request_handle;

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
static int32_t Cmdc_CompareNodeDelayedRequest (const void *dataLeft,
                                               const void *dataRight)
{
    CMDC_Delayed_Request     *lRequestLeft = (CMDC_Delayed_Request*)dataLeft;
    CMDC_Delayed_Request     *lRequestRight = (CMDC_Delayed_Request*)dataRight;
    int32_t                          result;

    if ((dataLeft==NULL) || (dataRight==NULL))
    {
        return 0;
    }
    if (SYSTEMTIME_Compare(lRequestLeft->executionTime, lRequestRight->executionTime, &result) != SYSTEMTIME_STATUS_OK)
    {
        return 0;
    }
    return result;
}
#endif


static void Cmdc_Request_Performer_DelayedRequestTimerCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    CMDC_FN_ENTRY("Cmdc_Request_Performer_DelayedRequestTimerCallback");

    CMDC_LOG_INFO(("user_data_handle=0x%x", user_data_handle));
    if (SYSTEMITC_API_PostEvent(&g_Cmdc_DelayedRequestQueue,
                                CMDC_ITC_EVENT_EXECUTE,
                                (void *)&user_data_handle,
                                sizeof(uint32_t)) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    CMDC_FN_EXIT(0);
}


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Execute the request with a random delay
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * @param[in]
 * randomPeriod - max delay of the request
 * @param[out]
 * executionTime - time of execution of the request
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_AddRequest_To_Delay_List() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_AddRequest_To_Delay_List() failed
 */

SYSTEM_STATUS CMDC_RCM_AddRequest_To_Delay_List(CMDC_API_Request_Handle request_handle,
                                                uint32_t randomPeriod,
                                                SYSTEMTIME_TIMEDATE *executionTime)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    float                       randNum;
    CMDC_Request_Data_Instance  *pRequestDataInstance;
    CMDC_RegisteredClient_t     lRegisteredClient;
    bool                        lListFull;
    CMDC_Delayed_Request        *pDelayedRequest;
    SYSTEMUTIL_DLIST_ListNode_t lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        wasListEmpty;
    SYSTEMALARM_ALARM_INFO      alarmInfo;

    CMDC_FN_ENTRY("CMDC_RCM_AddRequest_To_Delay_List");

    if(SYSTEMUTIL_DLIST_IsEmpty(f_rcm_requestListDelay,&wasListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }

    if (Cmdc_Rcm_GetRequestDataInstance(request_handle, &pRequestDataInstance) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance failed"));
    }
    else if(Cmdc_GetClient(pRequestDataInstance->clientHdl,&lRegisteredClient) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
    }
    else if (g_cmdcContext.g_randomizeMaxTime==0U)
    {
        CMDC_LOG_ERROR(("Invalid random period config parameters"));
    }
    else if ((randomPeriod == SYSTEMTIME_TIMEDATE_INVALID) ||
             (randomPeriod <= g_cmdcContext.g_randomizeMinTime))
    {
        CMDC_LOG_ERROR(("Invalid random period parameters"));
    }
    else
    {
        randNum = (float)rand();
        CMDC_LOG_WARN(("randNum=%d maxRandomPeriod=%d RAND_MAX=%d",(int)randNum,(int)g_cmdcContext.g_randomizeMaxTime,(int)RAND_MAX));
        randNum /= (float)RAND_MAX;
        randNum *=(float)g_cmdcContext.g_randomizeMaxTime;
        CMDC_LOG_WARN(("  =>randNum=%d",(int32_t)randNum));

        if (randNum > (float)randomPeriod)
        {
            CMDC_LOG_ERROR(("delay is smaller than minRandomPeriod"));
        }
        else if(SYSTEMTIME_GetTime(executionTime) != SYSTEMTIME_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMTIME_GetTime() Failed"));
        }
        else if (SYSTEMTIME_AddSeconds(executionTime,(int32_t)randNum) != SYSTEMTIME_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMTIME_AddSeconds() Failed"));
        }
        else if (SYSTEMUTIL_DLIST_IsFull(f_rcm_requestListDelay, &lListFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
        }
        else if (lListFull == true)
        {
            CMDC_LOG_ERROR(("List is full"));
        }
        else if ((pDelayedRequest = (CMDC_Delayed_Request*)CMDC_MALLOC(sizeof(CMDC_Delayed_Request))) == NULL)
        {
            CMDC_LOG_ERROR(("Cannot allocate memory for request"));
        }
        else
        {
            pDelayedRequest->request_handle = request_handle;
            pDelayedRequest->executionTime = *executionTime;

            if (SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, pDelayedRequest) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate() Failed"));
                CMDC_FREE(pDelayedRequest);
                pDelayedRequest = NULL;
            }
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
            else if (SYSTEMUTIL_DLIST_InsertSorted(f_rcm_requestListDelay,
                                        lNode,
                                        Cmdc_CompareNodeDelayedRequest) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_InsertSorted() Failed"));
                (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
                CMDC_FREE(pDelayedRequest);
                pDelayedRequest = NULL;
            }
            else
            {
                CMDC_LOG_INFO(("Request added to list"));
            }
#endif

            if(wasListEmpty == true)
            {
                /* arm the timer if needed */
                alarmInfo.is_absolute = true;
                alarmInfo.alarm_data.abs_info.timeout = *executionTime;
                alarmInfo.alarm_data.abs_info.callback = Cmdc_Request_Performer_DelayedRequestTimerCallback;
                alarmInfo.alarm_data.abs_info.user_data = (uint32_t)request_handle;

                CMDC_LOG_WARN(("Set alarm for request_handle 0x%x",request_handle));
                if (SYSTEMALARM_Set(&alarmInfo,&f_timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                {
                    CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
                }
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }
    lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static int32_t Cmdc_Compare_Request_Handle(const void *data, const void *key)
{
    CMDC_API_Request_Handle     *request_handle;
    CMDC_Delayed_Request        *pDelayedRequest;

    CMDC_FN_ENTRY("Cmdc_Compare_Request_Handle");

    request_handle = (CMDC_API_Request_Handle*)key;
    pDelayedRequest = (CMDC_Delayed_Request*)data;

    if (pDelayedRequest==NULL)
    {
        CMDC_LOG_WARN(("Cmdc_Compare_Request_Handle. Data is null"));
        return -1;
    }

    if ((CMDC_API_Request_Handle)(pDelayedRequest->request_handle) == *request_handle)
    {
        return 0;
    }
    return -1;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Removes a request from the delayed requests list
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 *
 * @retval  CMDC_API_STATUS_OK   Request was found in the list and was removed.
 * @retval  CMDC_API_STATUS_FAILED   Request was not found in the list
 */

SYSTEM_STATUS CMDC_RCM_RemoveRequestFromDelayList(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node        = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Delayed_Request            *pDelayedRequest;
    SYSTEMUTIL_DLIST_ListNode_t     nodeFirst   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Delayed_Request            *lDelaydRequestFirst;
    SYSTEMALARM_ALARM_INFO          alarmInfo;
    bool                            isEmpty;

    CMDC_FN_ENTRY("CMDC_RCM_RemoveRequestFromDelayList");

    if (SYSTEMUTIL_DLIST_IsEmpty(f_rcm_requestListDelay,&isEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (isEmpty != true)
        {
            if ((node=SYSTEMUTIL_DLIST_Find(f_rcm_requestListDelay,(void*)&request_handle,Cmdc_Compare_Request_Handle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* The request is not in the delay list (either an immediate request or a random delayed request already executed) */
                CMDC_LOG_INFO(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else
            {
                /* if the request is found in the delayed request list, return OK even if the next operations fail
                 * otherwise CMDC will attempt to cancel the HTTP request. But this request is not started.
                 */
                lStatus = CMDC_API_STATUS_OK;

                if ((pDelayedRequest=SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else
                {
                    /* Before removing a node, check if this is the first node in the list.
                     * If so, we must cancel the timer and set it to the the time of the next node (or set invalid value if no other node in list)
                     */
                    if ((nodeFirst = SYSTEMUTIL_DLIST_First(f_rcm_requestListDelay)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_First failed"));
                    }
                    else if ((lDelaydRequestFirst = (CMDC_Delayed_Request*)SYSTEMUTIL_DLIST_NodeGet(nodeFirst)) == NULL)
                    {
                        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
                    }
                    else if (lDelaydRequestFirst->request_handle != pDelayedRequest->request_handle)
                    {
                        CMDC_LOG_INFO(("This is not the first node in the list"));
                    }
                    else if (SYSTEMALARM_Cancel(f_timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMALARM_CANCEL failed"));
                    }
                    else if ((nodeFirst = SYSTEMUTIL_DLIST_Next(f_rcm_requestListDelay,nodeFirst)) == NULL)
                    {
                        CMDC_LOG_INFO(("There are no more node in the list of delayed requests"));
                        f_timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
                    }
                    else if ((lDelaydRequestFirst = (CMDC_Delayed_Request*)SYSTEMUTIL_DLIST_NodeGet(nodeFirst)) == NULL)
                    {
                        CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
                        f_timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
                    }
                    else
                    {
                        /* arm the timer if needed */
                        alarmInfo.is_absolute = true;
                        alarmInfo.alarm_data.abs_info.timeout = lDelaydRequestFirst->executionTime;
                        alarmInfo.alarm_data.abs_info.callback = Cmdc_Request_Performer_DelayedRequestTimerCallback;
                        alarmInfo.alarm_data.abs_info.user_data = (uint32_t)request_handle;

                        CMDC_LOG_INFO(("Set alarm for request_handle 0x%x",request_handle));
                        if (SYSTEMALARM_Set(&alarmInfo,&f_timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                        {
                            CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
                            f_timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
                        }
                    }
                    (void)SYSTEMUTIL_DLIST_Remove(f_rcm_requestListDelay,node);
                    CMDC_FREE(pDelayedRequest);
                    CMDC_LOG_INFO(("node 0x%x removed",node));
                    (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


void* Cmdc_DelayedRequestThread(void* args)
{
    SYSTEM_STATUS                   status                              = SYSTEMITC_OK;
    uint8_t                         buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = "";
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t                        event                               = 0U;
    size_t                            buf_size                            = 0U;
#else
    uint32_t                        event                               = 0U;
    uint32_t                        buf_size                            = 0U;
#endif
    CMDC_API_Request_Handle         request_handle;
    SYSTEMUTIL_DLIST_ListNode_t     lNode;
    CMDC_Delayed_Request            *pDelayedRequest;
    SYSTEMALARM_ALARM_INFO          alarmInfo;
    bool                            isEmpty;

    CMDC_FN_ENTRY("Cmdc_DelayedRequestThread");

    args = args; /* To keep Misra happy */
    thread_delayed_request_shutdown = false;
    while (true != thread_delayed_request_shutdown)
    {
        status = SYSTEMITC_API_PendEvent(&g_Cmdc_DelayedRequestQueue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == status)
        {
            /* read event */
            buf_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&g_Cmdc_DelayedRequestQueue, &event, buf, &buf_size);

            if (SYSTEMITC_OK == status)
            {
                if (event == CMDC_ITC_EVENT_EXECUTE)
                {
                    (void)memcpy(&request_handle, buf, sizeof(CMDC_API_Request_Handle));
                    CMDC_LOG_INFO(("Received ITC message. Perform request 0x%x", request_handle));
                    (void)CMDC_Request_Perfomer_Request_Perform(request_handle);

                    /* TODO : re-arm the timer */
                    if (SYSTEMUTIL_DLIST_IsEmpty(f_rcm_requestListDelay,&isEmpty) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
                    }
                    else if (isEmpty == true)
                    {
                        /* unexpected situation */
                        CMDC_LOG_INFO(("List of delayed requests is empty"));
                    }
                    else if (SYSTEMUTIL_DLIST_RemoveFirst(f_rcm_requestListDelay,&lNode) != SYSTEMUTIL_STATUS_OK) /* TODO: is there anything to de-allocate? */
                    {
                        CMDC_LOG_INFO(("SYSTEMUTIL_DLIST_RemoveFirst failed"));
                    }
                    else
                    {
                        if ((pDelayedRequest = (CMDC_Delayed_Request*)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
                        {
                            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                        }
                        else
                        {
                            CMDC_FREE(pDelayedRequest);
                        }
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);

                        if ((lNode = SYSTEMUTIL_DLIST_First(f_rcm_requestListDelay)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            CMDC_LOG_INFO(("List of delayed requests is empty"));
                        }
                        else if ((pDelayedRequest = (CMDC_Delayed_Request*)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
                        {
                            CMDC_LOG_ERROR(("Node data is NULL"));
                        }
                        else
                        {
                            /* arm the timer if needed */
                            alarmInfo.is_absolute = true;
                            alarmInfo.alarm_data.abs_info.timeout = pDelayedRequest->executionTime;
                            alarmInfo.alarm_data.abs_info.callback = Cmdc_Request_Performer_DelayedRequestTimerCallback;
                            alarmInfo.alarm_data.abs_info.user_data = (uint32_t)(request_handle);

                            CMDC_LOG_INFO(("Set alarm for request_handle 0x%x",request_handle));
                            if (SYSTEMALARM_Set(&alarmInfo,&f_timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                            {
                                CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
                            }
                        }
                    }

                }
            }
        }
    }
    (void)SYSTEMUTIL_THR_CondSignal(&cmdcConditionDelayedRequest);
    return NULL;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose value count to be retireved
 * @param[out]
 * numOfValues - ponter to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_NumberOfFilterParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_NumberOfFilterParamValues() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pRequestDataInstance;
    CMDC_ParamBag_Parameter_t   *pParam;

    CMDC_FN_ENTRY("CMDC_RCM_Get_NumberOfFilterParamValues");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
            break;
        }

        if(CMDC_ParamBag_GetParameter(pRequestDataInstance->filter_param_handle, (CMDC_PARAMBAG_PARAM_ID)filter_param_id, &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_GetParameter is failed"));
            break;
        }

        *num_of_values = pParam->data.filterInfo->num_of_values;
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the filter param
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * values - pointer to array of values
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_FilterParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_FilterParam() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t uiIndex,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pRequestDataInstance;

    CMDC_FN_ENTRY("CMDC_RCM_Get_FilterParam");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
            break;
        }

        if(CMDC_ParamBag_CopyParameterValues(pRequestDataInstance->filter_param_handle, (CMDC_PARAMBAG_PARAM_ID)filter_param_id, num_of_values, uiIndex, values) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_CopyParameterValues is failed"));
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated sort parameter
 * sort_criteria - sort criteria, whose value count to be retireved
 * @param[out]
 * numOfValues - ponter to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_NumberSortParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_NumberSortParamValues() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pRequestDataInstance;
    CMDC_ParamBag_Parameter_t   *pParam;

    CMDC_FN_ENTRY("CMDC_RCM_Get_NumberOfSortParamValues");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
            break;
        }

        if(CMDC_ParamBag_GetParameter(pRequestDataInstance->sort_param_handle, (CMDC_PARAMBAG_PARAM_ID)((uint32_t)sort_criteria), &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_GetParameter is failed"));
            break;
        }

        *num_of_values = pParam->data.sortInfo->num_of_values;
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the sort parameter
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * sort_criteria - sort parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * sort_direction - sort direction is filled
 * values - pointer to array of values
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_SortParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_SortParam() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t uiIndex,
                                     CMDC_API_PB_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *pRequestDataInstance;
    CMDC_ParamBag_Parameter_t   *pParam;

    CMDC_FN_ENTRY("CMDC_RCM_Get_SortParam");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &pRequestDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
            break;
        }

        if(CMDC_ParamBag_CopyParameterValues(pRequestDataInstance->sort_param_handle, (CMDC_PARAMBAG_PARAM_ID)((uint32_t)sort_criteria), num_of_values, uiIndex, values) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_CopyParameterValues is failed"));
            break;
        }

        if(CMDC_ParamBag_GetParameter(pRequestDataInstance->sort_param_handle, (CMDC_PARAMBAG_PARAM_ID)((uint32_t)sort_criteria), &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ParamBag_GetParameter is failed"));
            break;
        }

        *sort_direction = pParam->data.sortInfo->sort_direction;
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*Internal functions */

static int32_t Cmdc_RequestListCompareRequestHdl(const void *node, const void *value)
{
    int32_t                    returnVal           = 1;
    CMDC_API_Request_Handle    *requestHandle      = NULL;
    CMDC_Request_Data_Instance *lReqDataInstance   = NULL;

    CMDC_FN_ENTRY("Cmdc_RequestListCompareRequestHdl");

    lReqDataInstance      = (CMDC_Request_Data_Instance *)node;
    requestHandle = (CMDC_API_Request_Handle *)value;
    if (lReqDataInstance->request_handle == *requestHandle)
    {
        returnVal = 0;
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;

}

SYSTEM_STATUS Cmdc_Rcm_GetReqState(CMDC_API_Request_Handle request_handle, CMDC_STATE *stateVariable)
{

    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_GetReqState");

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {

        if(CMDC_API_STATUS_OK != Cmdc_Rcm_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
        }
        else
        {
            *stateVariable = lReqDataInstance->state.stateVariable;
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_Rcm_SetReqState(CMDC_API_Request_Handle request_handle, CMDC_STATE stateVariable)
{

    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_SetReqState");
    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {

        if(CMDC_API_STATUS_OK != Cmdc_Rcm_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
        }
        else
        {
            lReqDataInstance->state.stateVariable = stateVariable;
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_Rcm_GetRequestDataInstance(CMDC_API_Request_Handle request_handle, CMDC_Request_Data_Instance **lReqDataInstance)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_FN_ENTRY("Cmdc_Rcm_GetRequestDataInstance");

    if((lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList, (const void *)&request_handle, Cmdc_RequestListCompareRequestHdl))
                              == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {

        if ((*lReqDataInstance = (CMDC_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lStatus = CMDC_API_STATUS_OK;
        }
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static Cmdc_Param_Datatype_t Cmdc_Rcm_GetParamDataType(uint32_t uiParamId, CMDC_ParamBag_Param_Type_t type)
{
    CMDC_Filter_Param_Type_t urigParamType;
    Cmdc_Param_Datatype_t    rcmDataType = CMDC_PARAM_DATATYPE_UNDEFINED;

    CMDC_FN_ENTRY(("Cmdc_Rcm_GetParamDataType"));

    if(type == CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM)
    {
        urigParamType = cmdc_Urlg_GetFilterParamType(uiParamId);
    }
    else
    {
        urigParamType = cmdc_Urlg_GetSortParamType(uiParamId);
    }

    switch(urigParamType)
    {
        case CMDC_FILTER_PARAM_TYPE_BOOL:
            rcmDataType = CMDC_PARAM_DATATYPE_BOOL;
            break;

        case CMDC_FILTER_PARAM_TYPE_ENUM:
        case CMDC_FILTER_PARAM_TYPE_BITFIELD:
        case CMDC_FILTER_PARAM_TYPE_INT:
        case CMDC_FILTER_PARAM_TYPE_UINT:
            rcmDataType = CMDC_PARAM_DATATYPE_INT;
            break;

        case CMDC_FILTER_PARAM_TYPE_INT64:
            rcmDataType = CMDC_PARAM_DATATYPE_INT64;
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSLOC:
        case CMDC_FILTER_PARAM_TYPE_CHANNEL:
            rcmDataType = CMDC_PARAM_DATATYPE_SYSTEMLOCATOR;
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSSTR:
            rcmDataType = CMDC_PARAM_DATATYPE_SYSTEMSTRING;
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSLANG:
            rcmDataType = CMDC_PARAM_DATATYPE_SYSTEMLANG;
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSTIME:
            rcmDataType = CMDC_PARAM_DATATYPE_SYSTEMTIME;
            break;

        case CMDC_FILTER_PARAM_TYPE_NO_VALUE:
            rcmDataType = CMDC_PARAM_DATATYPE_BOOL;
            break;

        default:
            rcmDataType = CMDC_PARAM_DATATYPE_UNDEFINED;
            break;
    }

    CMDC_FN_EXIT(0);
    return rcmDataType;
}


static SYSTEM_STATUS Cmdc_Rcm_CopyConfigParams(const CMDC_API_Request_Config_Params_t *req_config_params,
                                               CMDC_Request_Data_Instance       *pDestRequestDataInstance)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY(("Cmdc_Rcm_CopyConfigParams"));

    memcpy(&(pDestRequestDataInstance->req_config_params), req_config_params, sizeof(CMDC_API_Request_Config_Params_t));

    CMDC_LOG_INFO(("pDestRequestDataInstance.req_config_params.reqId = %d", pDestRequestDataInstance->req_config_params.reqId));
    CMDC_LOG_INFO(("pDestRequestDataInstance.req_config_params.callback = %p", pDestRequestDataInstance->req_config_params.callback));
    if(req_config_params->prop_set_id != NULL)
    {
        pDestRequestDataInstance->req_config_params.prop_set_id = CMDC_MALLOC((size_t)(strlen((char *)req_config_params->prop_set_id) + 1U));
        if(pDestRequestDataInstance->req_config_params.prop_set_id == NULL)
        {
            CMDC_LOG_ERROR(("memory allocation failed for property set id"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            strcpy((char *)pDestRequestDataInstance->req_config_params.prop_set_id, (const char *)req_config_params->prop_set_id);
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t Cmdc_Rcm_RequestListCompareHttpSessionHdl(const void *node,
                                                        const void * value)
{
    int32_t returnVal = 1;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;
    HTTP_API_Handle_t *lHttpSessionHdl = NULL;

    CMDC_FN_ENTRY("Cmdc_PB_RequestListCompareHttpSessionHdl");

    lReqDataInstance = ((CMDC_Request_Data_Instance *)node);
    lHttpSessionHdl = (HTTP_API_Handle_t *) value;

    if(lReqDataInstance->httpSessionHdl == lHttpSessionHdl)
    {
        returnVal = 0;
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}


/**
 * At present only evolution needs extendedErrorInfo.
 * If required for fusion, these stubs can be removed.
*/
#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
SYSTEM_STATUS CMDC_RCM_Set_ExtndInternalError(CMDC_Request_Data_Instance *pReqInfo,
                                              SYSTEM_STATUS cmdcStatus)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    CMDC_API_Extnd_Error_Internal_t *intErrPtr = NULL;

    CMDC_FN_ENTRY(("CMDC_RCM_Set_ExtndInternalError"));

    do
    {
        if((NULL == pReqInfo) || (CMDC_API_STATUS_OK == cmdcStatus))
        {
            retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)CMDC_RCM_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (CMDC_API_Extended_Error_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Extended_Error_Response_t));
        intErrPtr = (CMDC_API_Extnd_Error_Internal_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Internal_t));
        if((NULL == extndErrInfoPtr) || (NULL == intErrPtr))
        {
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC memory allocation failed"));
            break;
        }

        intErrPtr->status = cmdcStatus;
        extndErrInfoPtr->errorGroup = CMDC_API_EXTND_ERROR_GROUP_INTERNAL;
        extndErrInfoPtr->extndError.intErr = intErrPtr;
        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;

        CMDC_LOG_INFO(("Internal error, setting error status to cmdcStatus = 0x%X", cmdcStatus));
        retStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            CMDC_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != intErrPtr)
        {
            CMDC_FREE(intErrPtr);
            intErrPtr = NULL;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS CMDC_RCM_Set_ExtndComunicationError(CMDC_Request_Data_Instance *pReqInfo,
                                                  SYSTEM_STATUS httpStatus)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    CMDC_API_Extnd_Error_Communication_t *comErrPtr = NULL;

    CMDC_FN_ENTRY(("CMDC_RCM_Set_ExtndComunicationError"));

    do
    {
        if((NULL == pReqInfo) || (HTTP_API_E_OK == httpStatus))
        {
            retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)CMDC_RCM_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (CMDC_API_Extended_Error_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Extended_Error_Response_t));
        comErrPtr = (CMDC_API_Extnd_Error_Communication_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Communication_t));
        if((NULL == extndErrInfoPtr) || (NULL == comErrPtr))
        {
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC memory allocation failed"));
            break;
        }

        comErrPtr->status = httpStatus;
        extndErrInfoPtr->errorGroup = CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION;
        extndErrInfoPtr->extndError.comErr = comErrPtr;
        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;

        CMDC_LOG_INFO(("Communication error, setting error status to httpStatus = 0x%X", httpStatus));
        retStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            CMDC_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != comErrPtr)
        {
            CMDC_FREE(comErrPtr);
            comErrPtr = NULL;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS CMDC_RCM_Set_ExtndServerError(CMDC_Request_Data_Instance *pReqInfo,
                                            SYSTEM_STATUS httpStatus,
                                            uint32_t httpCode,
                                            CMDC_API_Error_Response_t *errPayload)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    CMDC_API_Extnd_Error_Server_t *serverErrPtr = NULL;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescriptions = 0U;
    uint32_t lIndx = 0U;

    CMDC_FN_ENTRY(("CMDC_RCM_Set_ExtndServerError"));

    do
    {
        if((NULL == pReqInfo) || (HTTP_API_E_OK == httpStatus))
        {
            retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)CMDC_RCM_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (CMDC_API_Extended_Error_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Extended_Error_Response_t));
        serverErrPtr = (CMDC_API_Extnd_Error_Server_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Server_t));
        if((NULL == extndErrInfoPtr) || (NULL == serverErrPtr))
        {
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC memory allocation failed"));
            break;
        }

        extndErrInfoPtr->errorGroup = CMDC_API_EXTND_ERROR_GROUP_SERVER;
        extndErrInfoPtr->extndError.serverErr = serverErrPtr;

        serverErrPtr->status = httpStatus;
        serverErrPtr->httpErrorCode = httpCode;
        memset(&(serverErrPtr->errorPayload), 0x0, sizeof(CMDC_API_Error_Response_t));

        /* if any JSON error payload returned from server */
        if(NULL != errPayload)
        {
            serverErrPtr->errorPayload.errorId = errPayload->errorId;
            serverErrPtr->errorPayload.errorSource = errPayload->errorSource;

            if((0U != errPayload->num_of_description) && (NULL != errPayload->description))
            {
                numDescriptions = errPayload->num_of_description;
                descPtr = (SYSTEMSTRING_Handle *)CMDC_MALLOC(numDescriptions * sizeof(SYSTEMSTRING_Handle));

                if(NULL != descPtr)
                {
                    memset(descPtr, 0x0, (numDescriptions * sizeof(SYSTEMSTRING_Handle)));
                    for(lIndx = 0U; lIndx < numDescriptions; lIndx++)
                    {
                        SYSTEMSTRING_Clone(errPayload->description[lIndx], &(descPtr[lIndx]));
                    }
                }
                else
                {
                    numDescriptions = 0U;
                    retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }

            serverErrPtr->errorPayload.num_of_description = numDescriptions;
            serverErrPtr->errorPayload.description = descPtr;
        }

        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;
        CMDC_LOG_INFO(("Server error, setting error status to httpStatus = 0x%X, httpCode = %u", httpStatus, httpCode));
        retStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            CMDC_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != serverErrPtr)
        {
            CMDC_FREE(serverErrPtr);
            serverErrPtr = NULL;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS CMDC_RCM_Free_ExtndErrorInfo(CMDC_API_Extended_Error_Response_t *errResp)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescr = 0U;
    uint32_t indx = 0U;
    void *voidPtr = NULL;

    CMDC_FN_ENTRY("CMDC_RCM_Free_ExtndErrorInfo");

    if(NULL != errResp)
    {
        switch(errResp->errorGroup)
        {
            case CMDC_API_EXTND_ERROR_GROUP_UNDEF:
            {
                voidPtr = NULL; /* nothing to delete */
            }
            break;

            case CMDC_API_EXTND_ERROR_GROUP_INTERNAL:
            {
                voidPtr = (void *)errResp->extndError.intErr;
            }
            break;

            case CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION:
            {
                voidPtr = (void *)errResp->extndError.comErr;
            }
            break;

            case CMDC_API_EXTND_ERROR_GROUP_SERVER:
            {
                voidPtr = (void *)errResp->extndError.serverErr;

                numDescr = errResp->extndError.serverErr->errorPayload.num_of_description;
                descPtr = errResp->extndError.serverErr->errorPayload.description;
                if((0U != numDescr) && (NULL != descPtr))
                {
                    for(indx = 0U; indx < numDescr; indx++)
                    {
                        SYSTEMSTRING_Destroy(descPtr[indx]);
                    }

                    CMDC_FREE(descPtr);
                    descPtr = NULL;
                }
            }
            break;
        }

        CMDC_FREE(errResp);
        errResp = NULL;
        retStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(NULL != voidPtr)
    {
        CMDC_FREE(voidPtr);
        voidPtr = NULL;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS CMDC_RCM_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t *extndErrInfo)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *pReqInfo = NULL;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescriptions = 0U;
    uint32_t lIndx = 0U;
    CMDC_API_Extnd_Error_Internal_t *intErrPtr = NULL;
    CMDC_API_Extnd_Error_Communication_t *comErrPtr = NULL;
    CMDC_API_Extnd_Error_Server_t *serverErrPtr = NULL;

    CMDC_FN_ENTRY("CMDC_RCM_Get_ExtendedErrorInfo");

    do
    {
        if(Cmdc_Rcm_GetRequestDataInstance(requestHndl, &pReqInfo) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Request node not found"));
            break;
        }

        if(NULL == pReqInfo->ExtndErrorInfo)
        {
            CMDC_LOG_ERROR(("No extended error information found"));
            extndErrInfo->errorGroup = CMDC_API_EXTND_ERROR_GROUP_UNDEF;
            break;
        }

        extndErrInfo->errorGroup = pReqInfo->ExtndErrorInfo->errorGroup;

        switch(extndErrInfo->errorGroup)
        {
            case CMDC_API_EXTND_ERROR_GROUP_INTERNAL:
            {
                intErrPtr = (CMDC_API_Extnd_Error_Internal_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Internal_t));
                if(NULL != intErrPtr)
                {
                    intErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.intErr->status;
                    extndErrInfo->extndError.intErr = intErrPtr;
                    retStatus = CMDC_API_STATUS_OK;
                }
            }
            break;

            case CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION:
            {
                comErrPtr = (CMDC_API_Extnd_Error_Communication_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Communication_t));
                if(NULL != comErrPtr)
                {
                    comErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.comErr->status;
                    extndErrInfo->extndError.comErr = comErrPtr;
                    retStatus = CMDC_API_STATUS_OK;
                }
            }
            break;

            case CMDC_API_EXTND_ERROR_GROUP_SERVER:
            {
                serverErrPtr = (CMDC_API_Extnd_Error_Server_t *)CMDC_MALLOC(sizeof(CMDC_API_Extnd_Error_Server_t));
                if(NULL != serverErrPtr)
                {
                    serverErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.serverErr->status;
                    serverErrPtr->httpErrorCode = pReqInfo->ExtndErrorInfo->extndError.serverErr->httpErrorCode;
                    serverErrPtr->errorPayload.errorId = pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.errorId;
                    serverErrPtr->errorPayload.errorSource = pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.errorSource;

                    numDescriptions = pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.num_of_description;
                    if(0U != numDescriptions)
                    {
                        descPtr = (SYSTEMSTRING_Handle *)CMDC_MALLOC(numDescriptions * sizeof(SYSTEMSTRING_Handle));
                        if(NULL != descPtr)
                        {
                            for(lIndx = 0U; lIndx < numDescriptions; lIndx++)
                            {
                                SYSTEMSTRING_Clone(pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.description[lIndx], &(descPtr[lIndx]));
                            }
                        }
                        else
                        {
                            /* retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE; */
                            /** Commented out above line intentionally - client can makeuse of
                             * other details, even if descriptions copying is problem.
                             */
                        }
                    }
                    serverErrPtr->errorPayload.num_of_description = numDescriptions;
                    serverErrPtr->errorPayload.description = descPtr;

                    extndErrInfo->extndError.serverErr = serverErrPtr;
                    retStatus = CMDC_API_STATUS_OK;
                }
            }
            break;

            default:
            {
                retStatus = CMDC_API_STATUS_OK;
            }
            break;
        }
    }while(0);

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}
#else
SYSTEM_STATUS CMDC_RCM_Set_ExtndInternalError(CMDC_Request_Data_Instance *pReqInfo,
                                              SYSTEM_STATUS cmdcStatus)
{
    CMDC_FN_ENTRY("CMDC_RCM_Set_ExtndInternalError");

    pReqInfo = pReqInfo;
    cmdcStatus = cmdcStatus;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_RCM_Set_ExtndComunicationError(CMDC_Request_Data_Instance *pReqInfo,
                                                  SYSTEM_STATUS httpStatus)
{
    CMDC_FN_ENTRY("CMDC_RCM_Set_ExtndComunicationError");

    pReqInfo = pReqInfo;
    httpStatus = httpStatus;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_RCM_Set_ExtndServerError(CMDC_Request_Data_Instance *pReqInfo,
                                            SYSTEM_STATUS httpStatus,
                                            uint32_t httpCode,
                                            CMDC_API_Error_Response_t *errPayload)
{
    CMDC_FN_ENTRY("CMDC_RCM_Set_ExtndComunicationError");

    pReqInfo = pReqInfo;
    httpStatus = httpStatus;
    httpCode = httpCode;
    errPayload = errPayload;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_RCM_Free_ExtndErrorInfo(CMDC_API_Extended_Error_Response_t *errResp)
{
    CMDC_FN_ENTRY("CMDC_RCM_Set_ExtndComunicationError");

    errResp = errResp;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_RCM_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t *extndErrInfo)
{
    CMDC_FN_ENTRY("CMDC_RCM_Set_ExtndComunicationError");

    requestHndl = requestHndl;
    extndErrInfo = extndErrInfo;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}
#endif


SYSTEM_STATUS Cmdc_Rcm_getReqhttpSessionHdl(CMDC_API_Request_Handle request_handle, HTTP_API_Handle_t **phttpSessionHdl)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_getReqhttpSessionHdl");

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        if(CMDC_API_STATUS_OK != Cmdc_Rcm_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
        }
        else
        {
            *phttpSessionHdl = lReqDataInstance->httpSessionHdl;
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to lock mutex"));
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_Rcm_setReqhttpSessionHdl(CMDC_API_Request_Handle request_handle, const void *phttpSessionHdl)
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;
    HTTP_API_Handle_t *lHttpSessionHdl = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_GetReqClientHdl");

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        lHttpSessionHdl = (HTTP_API_Handle_t *)phttpSessionHdl;

        if(CMDC_API_STATUS_OK != Cmdc_Rcm_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            CMDC_LOG_ERROR(("Cmdc_Rcm_GetRequestDataInstance is failed"));
        }
        else
        {
            lReqDataInstance->httpSessionHdl = lHttpSessionHdl;
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to lock mutex"));
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_Rcm_GetRequestHandleByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                    CMDC_API_Request_Handle *lReqHdl)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_GetRequestHandleByHttpHandle");

    httpSessionHdl = httpSessionHdl; /*FOR MISRA WARNING*/

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        lNode = SYSTEMUTIL_DLIST_Find(f_rcm_requestList,
                                      (const void *)httpSessionHdl,
                                      Cmdc_Rcm_RequestListCompareHttpSessionHdl);

        if(lNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
        }
        else
        {
            lReqDataInstance = (CMDC_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode);
            if( lReqDataInstance == NULL)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                *lReqHdl = lReqDataInstance->request_handle;
                lStatus = CMDC_API_STATUS_OK;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_Rcm_ResetRequestHttpHandle(CMDC_API_Request_Handle request_handle,
                                                const HTTP_API_Handle_t *httpSessionHdl)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_FN_ENTRY("Cmdc_Rcm_ResetRequestHttpHandle");

    if(SYSTEMUTIL_THR_MutexLock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        if(Cmdc_Rcm_GetRequestDataInstance(request_handle, &lReqDataInstance) != CMDC_API_STATUS_FAILED)
        {
            if(lReqDataInstance->httpSessionHdl == httpSessionHdl)
            {
                lReqDataInstance->httpSessionHdl = NULL;
                lStatus = CMDC_API_STATUS_OK;
            }
        }
        else
        {
            CMDC_LOG_INFO(("couldn't find request, looks like it got deleted "));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_Cmdc_RcmMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @breif: Wrapper to CMDC_API_Configure_Request
 */
SYSTEM_STATUS CMDC_Configure_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Config_Parameter_Name_t configPropName,
                                     void * configPropValue)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_Configure_Request");

/*Request is in progress of parsing and trying to reset the filters
  So, locking and making things to wait till response thread is done */
    if( CMDC_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                      NULL,
                                                      CMDC_EVENT_CREATE,
                                                      &previous_state))
    {
        status = CMDC_API_STATUS_FAILED;
        CMDC_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {

        status = CMDC_RCM_Request_Configure(request_handle, configPropName, configPropValue);
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Set_FilterParams
 */
SYSTEM_STATUS CMDC_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Info_t *filter_info )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_FN_ENTRY("CMDC_Set_FilterParams");

    /*Request is in progress of parsing and trying to reset the filters
      So, locking and making things to wait till response thread is done */
    if(CMDC_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     CMDC_EVENT_CREATE,
                                                     &previous_state))
    {
        status = CMDC_API_STATUS_FAILED;
        CMDC_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {
        status = CMDC_RCM_SetFilterParams(request_handle, num_filters, filter_info);

        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_LOG_INFO(("CMDC_API_Set_FilterParams for request_handle %x successfully set", request_handle));
        }
        /* Put the state back to READY if there is an error */
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Set_SortParams
 */
SYSTEM_STATUS CMDC_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_Sort_Info_t *sort_info )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_FN_ENTRY("CMDC_Set_SortParams");

    if(CMDC_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     CMDC_EVENT_CREATE,
                                                     &previous_state))
    {
        status = CMDC_API_STATUS_FAILED;
        CMDC_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {
        status = CMDC_RCM_SetSortParams(request_handle, num_sort_criteria, sort_info);

        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_LOG_INFO(("CMDC_Set_SortParams for request_handle %x successfully set", request_handle));
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Clear_Filter
 */
SYSTEM_STATUS CMDC_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                uint32_t num_filters,
                                CMDC_API_Filter_Params_t *filter_params)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_Clear_Filter");

    if(CMDC_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     CMDC_EVENT_CREATE,
                                                     &previous_state))
    {
        status = CMDC_API_STATUS_FAILED;
        CMDC_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {
        status = CMDC_RCM_ClearFilter(request_handle, num_filters, filter_params);
        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_LOG_INFO(("CMDC_API_Clear_Filter for request_handle %x successfully done", request_handle));
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_RCM_ClearFilter failed"));
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Clear_Sort
 */
SYSTEM_STATUS CMDC_Clear_Sort(CMDC_API_Request_Handle request_handle,
                              uint32_t num_sort_criteria,
                              CMDC_API_PB_Sort_Type_t *sort_params)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_FN_ENTRY("CMDC_Clear_Sort");

    /*
     * 1) If num_sort_criteria is 0, clear all
     * 2) If num_sort_criteria is Non-Zero, sort_params is NULL, it is parameter error
     * 3) If num_sort_criteria is Non-Zero, sort_params is NOT null, proceed
     */
    if(CMDC_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     CMDC_EVENT_CREATE,
                                                     &previous_state))
    {
        status = CMDC_API_STATUS_FAILED;
        CMDC_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {
        status = CMDC_RCM_ClearSort(request_handle, num_sort_criteria, sort_params);
        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_LOG_INFO(("CMDC_Clear_Sort for request_handle %x successfully done", request_handle));
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_Clear_Sort failed"));
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Cancel_Request
 */
SYSTEM_STATUS CMDC_Cancel_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE prevState = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_Cancel_Request");

/* PLEASE NOTE : Cancel and Destroy Should not update the ReqData, it should solely be done from RespThread CTX */
    if(CMDC_API_STATUS_OK == (status = attempt_to_state_Change( request_handle,
                                                                NULL,
                                                                CMDC_EVENT_CANCEL,
                                                                &prevState)) )
    {
        /* We can only cancel the HTTP session if we have not started parsing */
        /* HTTP Cancel will produce the CANCEL_DOWNLOADED Event to AsyncV2
           where we will destroy the HTTP Chunks */
        /* It may also happen that the HTTP Module has already given the FINAL Notification */
        /* Which still in our Response Queue and not processed yet, in which case the state will
           not have been moved to PROCESS_DATA although HTTP has completed. In this case, calling
           HTTP Cancel below will fail and we need to ignore */

        if(prevState < CMDC_STATE_PROCESS_DATA)
        {
            if(CMDC_Request_Perfomer_Request_Cancel(request_handle) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_Request_Perfomer_Request_Cancel failed"));
            }

        }
        status = CMDC_API_STATUS_OK;
    }
    else if ( CMDC_API_STATUS_REQUEST_IN_PROGRESS == status )
    {
/*Request is in progress of parsing and need to wait till response thread is done */
/* The above attemtp_to_state_Change() would have already moved the REQ to READY */
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&cmdcRequestConfgMutex))
        {
            if (SYSTEMUTIL_THR_MutexUnlock(&cmdcRequestConfgMutex) == SYSTEMUTIL_STATUS_OK)
            {
                    status = CMDC_API_STATUS_OK;
            }
        }
        else
        {
            status = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CATASTROPHIC ERROR : Failed to lock mutex"));
        }
    }
    else
    {
/* This can happen only when we are in NOTIFY_CLIENT state */
/* In this case, we give back CMDC_API_STATUS_NOT_OK here and
end up giving the call back */
            status = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CMDC_Cancel_Request Failed as we are Notifying already"));
    }

    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @breif: Wrapper to CMDC_API_Destroy_Request
 */
SYSTEM_STATUS CMDC_Destroy_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE prevState = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_Destroy_Request");

/* PLEASE NOTE : Cancel and Destroy Should not update the ReqData,
                 it should solely be done from RespThread CTX.
                 CMDC_RCM_Request_Destroy can be called from here */
    if(CMDC_API_STATUS_OK == attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     CMDC_EVENT_INITIATE_DESTROY,
                                                     &prevState))
    {

/* Here we also call HTTP Cancel, which produce the CANCEL_DOWNLOADED Event to AsyncV2
   where we will destroy the HTTP Chunks */
/* It may also happen that the HTTP Module has already given the FINAL Notification.
   Which still in our Response Queue and not processed yet, in which case the state will
   not have been moved to PROCESS_DATA although HTTP has completed. In this case, calling
   HTTP Cance below will fail and we need to ignore. We are also destroying the requestData below
   which could have caused a problem during parsing as we make references to reqDataInfo, but
   since we also make a state check there when actually processing the pending HTTP COMPLETE event
   we are safe. */

/* CAUTION : In all states below PROCESS_DATA, reference to request data
   should not be made when this is happening */
        if(prevState < CMDC_STATE_PROCESS_DATA)
        {
            if(CMDC_API_STATUS_OK != CMDC_RCM_Request_Destroy(request_handle))
            {
                CMDC_LOG_ERROR(("CMDC_RCM_Request_Destroy failed"));
            }
        }
        else
        {
/*  We still need to maintain a reference to this request as its data will probably
    be used from the CMDC respnse thread context while parsing */
/*  We will be destroying the request after parsing */
            CMDC_LOG_WARN(("not destroyed now, request in parsing state. will be deleted from CMDC thread"));
        }

        status = CMDC_API_STATUS_OK;
    }
    else
    {
/* This can never happen as State Machine will always allow Destroy no matter the current state */
        CMDC_LOG_ERROR(("Can not destroy. Unknown Error"));
        status = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(status);
    return status;

}


