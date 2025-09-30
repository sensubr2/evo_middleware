/*
   Copyright (c) NDS Limited 2011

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
#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_req_perf.h"
#include "cmdc_hep_urlgeneratorconfig.h"
#include "parser_api.h"
#include "cmdc_hep_requestconfig.h"

static SYSTEM_STATUS CMDC_HEP_Request_formUrlForHTTPPostRequest(
                                                            const CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                            uint8_t **pReqUrl,
                                                            CMDC_HEP_ReadData_t     *postBodyData);
static SYSTEM_STATUS CMDC_HEP_Request_formUrlForHTTPGetRequest(const CMDC_HEP_Request_Data_Instance *pReqDataInfo,uint8_t **pReqUrl);
static SYSTEM_STATUS CMDC_HEP_Request_Perfomer_FormUrlAndMakeReq(CMDC_HEP_Request_Data_Instance *pReqDataInfo);

/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) CMDC_HEP-C takes all the properties associated in the CMDC_HEP_RCM_Request_Configure()
 * 2) CMDC_HEP-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for CMDC_HEP Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to CMDC_HEP Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC_HEP is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */


SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Request_Perform(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS uiStatus = CMDC_HEP_API_STATUS_FAILED ;
    CMDC_HEP_Request_Data_Instance *pReqDataInfo2 = NULL;
    HTTP_API_Handle_t              *lHttpSessionHdl = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Request_Perfomer_Request_Perform");

    if(CMDC_HEP_API_GET_SERVER_LOC() == NULL)
    {
        CMDC_HEP_LOG_ERROR(("HEP server location not set"));
    }
    else if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &pReqDataInfo2) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_GetRequestInfo failed"));
        uiStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {

        if((lHttpSessionHdl = HTTP_API_SessionCreate()) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_SessionCreate failed"));
        }
        else
        {

            pReqDataInfo2->httpSessionHdl= lHttpSessionHdl;

            if((uiStatus = CMDC_HEP_Request_Perfomer_FormUrlAndMakeReq(pReqDataInfo2)) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_Request_Perfomer_FormUrlAndMakeReq failed: -> %x", pReqDataInfo2));
            }
        }
    }

    /* If Status is NOT OK and httpSession has been created, 
     * the seesion needs to be destroyed and the request data info will be updated 
     */
    if(CMDC_HEP_API_STATUS_OK != uiStatus)
    {
        if(NULL != lHttpSessionHdl)
        {
            HTTP_API_SessionDestroy(lHttpSessionHdl);

            /* Update the Request Info struct for the httpSessionHdl */

            if(NULL != pReqDataInfo2)
            {
                pReqDataInfo2->httpSessionHdl= NULL;
            }
        }
    }

    CMDC_HEP_FN_EXIT(uiStatus);
    return uiStatus;

}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After CMDC_HEP Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the CMDC_HEP Client.
 *  So, CMDC_HEP Client will not notify (CMDC_HEP_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is cancelled successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Request_Cancel(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS uiStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance *pReqDataInfo;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Request_Perfomer_Request_Cancel");

    if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &pReqDataInfo) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_GetRequestInfo failed"));
        uiStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if(pReqDataInfo->httpSessionHdl == NULL)
    {
        CMDC_HEP_LOG_INFO(("Session might be already cancelled or not opened at all"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_CancelDownload(pReqDataInfo->httpSessionHdl))
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_CancelDownload failed"));
    }
    else
    {
        uiStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(uiStatus);
    return uiStatus;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Depending on the HTTP type of request - POST/GET the appropriate function is initiated to form the Request URL
 *              Once the request URL is built, the request is sent to HEP server via HTTP
 *
 * @param[in]
 * pReqDataInfo - Request data info associated with the request handle
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if the URL formation fails or the request sending to the server fails
 */

static SYSTEM_STATUS CMDC_HEP_Request_Perfomer_FormUrlAndMakeReq(CMDC_HEP_Request_Data_Instance *pReqDataInfo)
{
    SYSTEM_STATUS       uiStatus = CMDC_HEP_API_STATUS_FAILED;
    uint8_t             *pReqUrl = NULL;
    CMDC_HEP_ReadData_t    *postBodyData = NULL;
    CMDC_HEP_Http_Request_Method_t  httpReqMethod = CMDC_HEP_HTTP_REQUEST_METHOD_UNDEFINED;
    CMDC_HEP_UserData           *httpUserData = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Request_Perfomer_FormUrlAndMakeReq");

    switch(pReqDataInfo->req_config_params.req_id)
    {
        case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION:
        case CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT:
        case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS:
        {
            postBodyData = (CMDC_HEP_ReadData_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_ReadData_t));
            if (postBodyData != NULL)
            {
                uiStatus = CMDC_HEP_Request_formUrlForHTTPPostRequest(pReqDataInfo,&pReqUrl,postBodyData);
                if (uiStatus == CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_INFO(("POST Request Url %s",pReqUrl));
                    CMDC_HEP_LOG_INFO(("POST Request Body %s",postBodyData->readData));
                    httpReqMethod = CMDC_HEP_HTTP_REQUEST_METHOD_POST;
                }
            }
        }
        break;
        
        case CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION:
        case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY:
        case CMDC_HEP_API_RETRIEVAL_TYPE_COMMIT_PURCHASE:
        {
            uiStatus = CMDC_HEP_Request_formUrlForHTTPGetRequest(pReqDataInfo,&pReqUrl);
            if (uiStatus == CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_INFO(("GET Request Url %s",pReqUrl));
                httpReqMethod = CMDC_HEP_HTTP_REQUEST_METHOD_GET;
            }
        }
        break;
        
        default:
        {
            CMDC_HEP_LOG_ERROR(("Invalid Input[%d]",pReqDataInfo->req_config_params.req_id));
        }
        break;
    }

    if(CMDC_HEP_API_STATUS_OK == uiStatus)
    {

        httpUserData = (CMDC_HEP_UserData *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_UserData));

        if(NULL != httpUserData)
        {
            httpUserData->requestHandle = pReqDataInfo->request_handle;
            httpUserData->postBodyData = postBodyData;
            httpUserData->httpSessionHdl = pReqDataInfo->httpSessionHdl;

            if(CMDC_HEP_SendRequestToHttp(pReqDataInfo, pReqDataInfo->httpSessionHdl,httpReqMethod , pReqUrl,httpUserData) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_SendRequestToHttp failed"));
            }
        }
        else
        {
            uiStatus = CMDC_HEP_API_STATUS_FAILED;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC for httpUserData failed"));
        }
    }

    if ((CMDC_HEP_API_STATUS_FAILED == uiStatus) && (NULL != postBodyData))
    {
        releaseRenderedText(postBodyData->readData);
        postBodyData->readData = NULL;
        CMDC_HEP_FREE(postBodyData);
    }

    if(NULL != pReqUrl)
    {
        CMDC_HEP_FREE(pReqUrl);
    }

    CMDC_HEP_FN_EXIT(uiStatus);
    return  uiStatus;

}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Genrates the URL for the HTTP Post based request
 * 1) HEP-C takes all the properties associated in the CMDC_HEP_RCM_Request_Configure()
 * 2) HEP-C retrives all the encoding object related info
 * 3) Build the request string for HEP Server 
 *
 * @param[in]
 * pReqDataInfo - Request data info associated with the request
 *
 * @param[out]
 * pReqUrl - Request URL
 * postBodyData - Request POST body
 *
 *
 * @retval CMDC_API_STATUS_OK - if request URL is generated successfuly
 * @retval CMDC_API_STATUS_FAILED - if request URL creation is failed
 */
static SYSTEM_STATUS CMDC_HEP_Request_formUrlForHTTPPostRequest(
                                                            const CMDC_HEP_Request_Data_Instance*   pReqDataInfo,
                                                            uint8_t**                               pReqUrl,
                                                            CMDC_HEP_ReadData_t*                    postBodyData)
{
    SYSTEM_STATUS           uiStatus    = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Urlg_Request_Config_t* reqConfig  = NULL;
    uint8_t         *TempMainUrl= NULL;
    uint8_t         *jsonUrl    = NULL;
    uint8_t         *serverLocation = NULL;
    uint32_t        TotalLen    = 0U,
                    locStrSize  = 0U,
                    remSize     = 0U,
                    jsonUrlStrSize,
                    preStrSize;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Request_formUrlForHTTPPostRequest");

    if((NULL != pReqUrl) && (NULL != postBodyData) && (NULL != pReqDataInfo) && (NULL != pReqDataInfo->rootNode))
    {
        serverLocation = CMDC_HEP_API_GET_SERVER_LOC();
        if(NULL != serverLocation)
        {
            reqConfig = CMDC_HEP_Urlg_GetRequestConfig(pReqDataInfo);

            jsonUrl = renderObjectToText(pReqDataInfo->rootNode, 0, 1);

            locStrSize = strlen((char*)serverLocation);
            preStrSize = strlen((char*)reqConfig->preParamString);
            jsonUrlStrSize = strlen((char *)jsonUrl);
            postBodyData->readData = jsonUrl;
            postBodyData->offset = 0U;
            postBodyData->bufferSize = jsonUrlStrSize;
            TotalLen = (uint32_t)(locStrSize + preStrSize + 1U);

            TempMainUrl = CMDC_HEP_MALLOC(TotalLen);
            if (NULL != TempMainUrl)
            {
                memset(TempMainUrl,0,(size_t)TotalLen);
                strncpy((char *)TempMainUrl,(char*)serverLocation,(size_t)locStrSize);
                TempMainUrl[locStrSize] = (uint8_t)'\0';
                remSize = (TotalLen - locStrSize) - 1U;
                strncat((char *)TempMainUrl,(const char*)reqConfig->preParamString,(size_t)remSize);
                TempMainUrl[TotalLen - 1U] = (uint8_t)'\0';
                *pReqUrl = TempMainUrl;
                uiStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    
    CMDC_HEP_FN_EXIT(uiStatus);
    return  uiStatus;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Genrates the URL for the HTTP GET based request
 *
 * @param[in]
 * pReqDataInfo - Request data info associated with the request
 *
 * @param[out]
 * pReqUrl - Request URL
 *
 *
 * @retval CMDC_API_STATUS_OK - if request URL is generated successfuly
 * @retval CMDC_API_STATUS_FAILED - if request URL creation is failed
 */
static SYSTEM_STATUS CMDC_HEP_Request_formUrlForHTTPGetRequest(
                                            const CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                            uint8_t **pReqUrl)
{
    SYSTEM_STATUS           uiStatus    = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Request_formUrlForHTTPGetRequest");

    if((pReqUrl != NULL) && (pReqDataInfo != NULL))
    {
        uiStatus = CMDC_HEP_GenerateRequestURL(pReqDataInfo, pReqUrl);
    }
    
    CMDC_HEP_FN_EXIT(uiStatus);
    return  uiStatus;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief Retrieves the Request config data structure based on the instance provided
 * 
 * @param[in]
 * pReqDataInfo - Request data info associated with the request
 *
 * @param[out]
 * CMDC_HEP_Urlg_Request_Config_t - pointer to Request config data structure based on the instance provided
 *
 * @retval CMDC_API_STATUS_OK - if request URL is generated successfuly
 * @retval CMDC_API_STATUS_FAILED - if request URL creation is failed
 */
CMDC_HEP_Urlg_Request_Config_t* CMDC_HEP_Urlg_GetRequestConfig(const CMDC_HEP_Request_Data_Instance *pReqDataInfo)
{
    CMDC_HEP_Urlg_Request_Config_t *requestConfig = NULL;
    CMDC_HEP_Urlg_Request_Config_t *pRequestConfigArray= NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_GetRequestConfig");
    
    if((pReqDataInfo->req_config_params.req_id > CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF) && 
        (pReqDataInfo->req_config_params.req_id < CMDC_HEP_API_RETRIEVAL_TYPE_LAST))
    {
        pRequestConfigArray = CMDC_HEP_Get_requestConfigArray();
        if(pRequestConfigArray[pReqDataInfo->req_config_params.req_id].eRequestType != pReqDataInfo->req_config_params.req_id)
        {
            CMDC_HEP_LOG_ERROR(("problem in the requestConfigArray configuration for request = %d", pReqDataInfo->req_config_params.req_id));
        }
        else
        {
            requestConfig = &pRequestConfigArray[pReqDataInfo->req_config_params.req_id];
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return requestConfig;
}
/** @endcond */


