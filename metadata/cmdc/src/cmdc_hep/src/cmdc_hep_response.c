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


#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

#include <http_api.h>
#include <http_api_async.h>
#include <diag_log.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"
#include "parser_api.h"
#include "hep_response.h"

/* Macros */
#define CMDC_HEP_RM_MAX_RESPONSES                       255U
#define CMDC_HEP_RESPONSE_BASE_ARRAY                    1U  /*@brief the macro is used to tell it is base array  or not */
#define CMDC_HEP_RESPONSE_OBJLIST                       1U  /*@brief the macro is used to update Objlist  or not */
#define CMDC_HEP_RESPONSE_ARRLIST                       2U  /*@brief the macro is used to update Arrlist  or not */
#define CMDC_HEP_RESPONSE_ARR_OF_BASIC_TYPES            1U
#define CMDC_HEP_RESPONSE_ARR_OF_HETEROGENOUS_TYPE      0U
#define CMDC_HEP_RESPONSE_DEFAULT_PROPERTIES            15U
#define CMDC_HEP_RESPONSE_MD_INTERNAL_STATUS_ERROR      1U
#define CMDC_HEP_RESPONSE_MD_INTERNAL_STATUS_OK         0U

/* globals - static */
SYSTEMUTIL_DLIST_List_t f_responsemgr_responseList = NULL;

/* Proptotypes */
void CMDC_HEP_ResponseMgr_InitErrorResponse(CMDC_HEP_API_ErrorResponse_t *errorResponse);

int CMDC_HEP_ResponseMgr_AsciiToInt(const char * a);

static int CMDC_HEP_ResponseMgr_CharToInt(char a);

static CMDC_HEP_API_PurchaseTransactionResponse_t * CMDC_HEP_GetTransactionResponse(CMDC_HEP_API_ObjectHandle_t responseHandle);
static void CMDC_HEP_ConvertResponseErrorCode(uint32_t http_code, uint32_t *error_id);

SYSTEM_STATUS CMDC_HEP_HandleResponse(CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                      uint8_t                    *buffer,
                                      CMDC_HEP_API_NotifyResponse_t *pNotifyResponse,
                                      uint32_t                   http_code)
{
    void                        *jsonObject = NULL;
    SYSTEM_STATUS               lStatus     = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleResponse");

    buffer = buffer;
    pReqDataInfo = pReqDataInfo;

    if (buffer != NULL)
    {
        jsonObject = ParseString((char *)buffer);
    }

    if((http_code == HTTP_RESPONSE_STATUS_OK) || (http_code == HTTP_RESPONSE_STATUS_SEE_OTHER))
    {
        if(NULL != jsonObject)
        {
            switch(pReqDataInfo->req_config_params.req_id)
            {
                case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS :
                       lStatus = CMDC_HEP_decode_purchaceOption_Response(jsonObject,
                                                                pReqDataInfo,
                                                                pNotifyResponse);
                break;
                case CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION :
                       lStatus = CMDC_HEP_decode_authorisation_Response(jsonObject,
                                                               pReqDataInfo,
                                                               pNotifyResponse);
                break;
                case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION :
                       lStatus = CMDC_HEP_decode_purchaseTransaction_Response(jsonObject,
                                                                       pReqDataInfo,
                                                                       pNotifyResponse);
                break;
                case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY:
                       lStatus = CMDC_HEP_decode_purchaseHistory_Response(jsonObject,
                                                                   pReqDataInfo,
                                                                   pNotifyResponse);
                break;
                case CMDC_HEP_API_RETRIEVAL_TYPE_COMMIT_PURCHASE :
                case CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF :
                case CMDC_HEP_API_RETRIEVAL_TYPE_LAST :
                    {
                        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
                        pNotifyResponse->status = CMDC_HEP_API_STATUS_NOT_SUPPORTED;
                        lStatus = CMDC_HEP_API_STATUS_NOT_SUPPORTED;
                    }
                break;
                case CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT :
                       lStatus = CMDC_HEP_decode_viewedEvent_Response(jsonObject,
                                                                       pReqDataInfo,
                                                                       pNotifyResponse);
                default:
                    break;
            }
            FreeObject(jsonObject);
        }
        else
        {
            if (CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT == pReqDataInfo->req_config_params.req_id)
            {
                pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
                lStatus = CMDC_HEP_API_STATUS_OK;
                pNotifyResponse->status = CMDC_HEP_API_STATUS_OK;
            }
            else
            {
                CMDC_HEP_LOG_INFO(("CMDC_HEP_HandleResponse Invalid Object"));
            }
        }
    }
    else if(HTTP_RESPONSE_STATUS_SUCCESS_RESP_EMPTY == http_code)
    {
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
        pNotifyResponse->status = CMDC_HEP_API_STATUS_OK;
        lStatus = CMDC_HEP_API_STATUS_OK;
    }
    else
    {
        pNotifyResponse->error_response = (CMDC_HEP_API_ErrorResponse_t*)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_API_ErrorResponse_t));
        if (pNotifyResponse->error_response != NULL)
        {
            CMDC_HEP_ResponseMgr_InitErrorResponse(pNotifyResponse->error_response);
            if(CMDC_HEP_decode_Error_object(jsonObject, pNotifyResponse->error_response, SYSTEMLANG_ANY) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("Decoding error object failed"));
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Decoding error object success"));
            }
            CMDC_HEP_ConvertResponseErrorCode(http_code, &pNotifyResponse->error_response->error_id);
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("No error response available for http_code %u",http_code));
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}


static void CMDC_HEP_ConvertResponseErrorCode(uint32_t http_code, uint32_t *error_id)
{
    uint32_t error_id_value = (*error_id);
	
    switch(http_code)
    {
        case HTTP_RESPONSE_STATUS_CREATED:
            error_id_value = HEPC_ERROR_REASON_ALREADY_UPDATED;
            break;

        case HTTP_RESPONSE_STATUS_SERVER_ERROR:
            /* All the errors reported by SMS are made to the part of
             * HTTP_RESPONSE_STATUS_SERVER_ERROR(500) by HEP server
             * because there is no provision in HEP to make it as different http_code
             */
            switch(error_id_value)
            {
                case HEP_ERROR_ID_SMS_ERROR1:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR1;
                    break;
                case HEP_ERROR_ID_SMS_ERROR2:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR2;
                    break;
                case HEP_ERROR_ID_SMS_ERROR3:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR3;
                    break;
                case HEP_ERROR_ID_SMS_ERROR4:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR4;
                    break;
                case HEP_ERROR_ID_SMS_ERROR5:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR5;
                    break;
                case HEP_ERROR_ID_SMS_ERROR6:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR6;
                    break;
                case HEP_ERROR_ID_SMS_ERROR7:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR7;
                    break;
                case HEP_ERROR_ID_SMS_ERROR8:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR8;
                    break;
                case HEP_ERROR_ID_SMS_ERROR9:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR9;
                    break;
                case HEP_ERROR_ID_SMS_ERROR10:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR10;
                    break;
                case HEP_ERROR_ID_SMS_ERROR11:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR11;
                    break;
                case HEP_ERROR_ID_SMS_ERROR12:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR12;
                    break;
                case HEP_ERROR_ID_SMS_ERROR13:
                    error_id_value = HEPC_ERROR_REASON_SMS_ERROR13;
                    break;
                default:
            error_id_value = HEPC_ERROR_REASON_COMMUNICATION_ERROR;
            break;
            }
            break;

        case HTTP_RESPONSE_STATUS_SERVER_BUSY:
            error_id_value = HEPC_ERROR_REASON_SERVER_BUSY;
            break;

        default:
        switch(error_id_value)
        {
                case HEP_ERROR_ID_CREDIT_LIMIT_EXCEEDED:
                    error_id_value = HEPC_ERROR_REASON_CREDIT_LIMIT_EXCEEDED;
                    break;
                case HEP_ERROR_ID_OFFER_NOT_FOUND:
                    error_id_value = HEPC_ERROR_REASON_OFFER_NOT_FOUND;
                    break;

                case HEP_ERROR_ID_HOUSEHOLD_NOT_FOUND_FOR_DEVICE:
                case HEP_ERROR_ID_HOUSEHOLD_NOT_ACTIVATED:
                case HEP_ERROR_ID_HOUSEHOLD_NOT_FOUND:
                case HEP_ERROR_ID_USER_PROFILE_NOT_FOUND:
                    error_id_value = HEPC_ERROR_REASON_ACCOUNT_NOT_IN_SERVICE;
                    break;

                case HEP_ERROR_ID_PARAM_VALUE_INVALID:
                case HEP_ERROR_ID_INVALID_PARAMETER:
                case HEP_ERROR_ID_MISSING_PARAMETER:
                case HEP_ERROR_ID_INVALID_PARAMETER_FORMAT:
                case HEP_ERROR_ID_AUTH_TYPE_NOT_MATCHING:
                    error_id_value = HEPC_ERROR_REASON_PARAM_VALUE_INVALID;
                    break;

               case HEP_ERROR_ID_INCONSISTENT_IDENTIFICATION:
                    error_id_value = HEPC_ERROR_REASON_DEVICE_NOT_AUTHORIZED;
                    break;

                case HEP_ERROR_ID_UNDEFINED_ERROR:
                    error_id_value = HEPC_ERROR_REASON_UNDEFINED_ERROR;
                    break;
                case HEP_ERROR_ID_AUTHENTICATION_FAILED:
                    error_id_value = HEPC_ERROR_REASON_AUTHENTICATION_FAILED;
                    break;
                case HEP_ERROR_ID_MEDIA_TYPE_NOT_SUPPORTED:
                    error_id_value = HEPC_ERROR_REASON_MEDIA_TYPE_NOT_SUPPORTED;
                    break;
                case HEP_ERROR_ID_NOT_IMPLEMENTED:
                    error_id_value = HEPC_ERROR_REASON_NOT_IMPLEMENTED;
                    break;
                case HEP_ERROR_ID_HOUSEHOLD_CANNOT_PURCHASE:
                    error_id_value = HEPC_ERROR_REASON_HH_CANNOT_PURCHASE;
                    break;
                case HEP_ERROR_ID_SERVICE_TYPES_MIXED:
                    error_id_value = HEPC_ERROR_REASON_SERVICE_TYPES_MIXED;
                    break;
                case HEP_ERROR_ID_NO_USERMGT_ADDRESSING:
                    error_id_value = HEPC_ERROR_REASON_NO_USERMGT_ADDRESSING;
                    break;
                case HEP_ERROR_ID_REQ_AFTER_OFFER_EXPIRY:
                    error_id_value = HEPC_ERROR_REASON_REQ_AFTER_OFFER_EXPIRY;
                    break;
                default:
                    error_id_value = HEPC_ERROR_REASON_UNKNOWN_ERROR;
                    break;
            }
        break;
    }
    (*error_id) = error_id_value;
}

/*!
 * @brief
 *  Initialize CMDC_HEP Response Manager Module
 *  This should be called when CMDC_HEP client is initialized.
 *
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_ResponseMgr_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_ResponseMgr_Init() failed
 */


SYSTEM_STATUS CMDC_HEP_ResponseMgr_Init(void)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResponseMgr_Init");

    if (CMDC_HEP_ListCreate(&f_responsemgr_responseList, CMDC_HEP_RM_MAX_RESPONSES) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Response list creation failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("response list successfully created"));
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 *  Terminate CMDC_HEP Response module
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_ResponseMgr_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_ResponseMgr_Terminate() failed
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Terminate(void)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t    *pResponseNode;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_RCM_Terminate");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_HEP_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

            if(true == pResponseNode->isParamBag)
            {
                CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)pResponseNode->responseHandle, 0U);

                if(HEP_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("CMDC_HEP_BUFFER_MGR_Destroy_Response_Buffers failed"));
                }
            }
            else
            {
                CMDC_HEP_API_PurchaseTransactionResponse_t *response = CMDC_HEP_GetTransactionResponse(pResponseNode->responseHandle);
                (void)SYSTEMLOCATOR_Delete(response->cmdc_hep_purchase_id);
                response->cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                CMDC_HEP_FREE(response);
                lStatus = CMDC_HEP_HandleDestroy(CMDC_HEP_PtrToInt(pResponseNode->responseHandle));
                pResponseNode->responseHandle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            }

            CMDC_HEP_FREE(pResponseNode);
            pResponseNode = NULL;
        }

        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);

    }

    if (SYSTEMUTIL_DLIST_Destroy(f_responsemgr_responseList) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief Destroys response handle related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose response list need to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_ClientResponseList_Destroy(CMDC_HEP_API_ClientHandle_t clientHdl)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t        *pResponseNode;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResponseMgr_ClientResponseList_Destroy");

   lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_HEP_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else if(clientHdl == pResponseNode->clientHdl)
        {

            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

           if(true == pResponseNode->isParamBag)
           {
                CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)pResponseNode->responseHandle, 0U);

                if(HEP_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("CMDC_HEP_BUFFER_MGR_Destroy_Response_Buffers failed"));
                }
            }
            else
            {
                CMDC_HEP_API_PurchaseTransactionResponse_t *response = CMDC_HEP_GetTransactionResponse(pResponseNode->responseHandle);
                (void)SYSTEMLOCATOR_Delete(response->cmdc_hep_purchase_id);
                response->cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                CMDC_HEP_FREE(response);
                lStatus = CMDC_HEP_HandleDestroy(CMDC_HEP_PtrToInt(pResponseNode->responseHandle));
                pResponseNode->responseHandle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            }

            CMDC_HEP_FREE(pResponseNode);
            pResponseNode = NULL;
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Client Handle not found"));
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief Destroys response handle
 *
 * @param[in]
 * response_handle - response handle to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Response_Destroy(CMDC_HEP_API_ObjectHandle_t response_handle)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t        *pResponseNode;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResponseMgr_Response_Destroy");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_HEP_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else if((response_handle == pResponseNode->responseHandle)) /*MISRA*/
        {
            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

            if(true == pResponseNode->isParamBag)
            {
                CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)pResponseNode->responseHandle, 0U);

                if(HEP_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_WARN(("CMDC_BUFFER_MGR_Destroy_Response_Buffers failed"));
                }
            }
            else
            {
                CMDC_HEP_API_PurchaseTransactionResponse_t *response = CMDC_HEP_GetTransactionResponse(pResponseNode->responseHandle);
                (void)SYSTEMLOCATOR_Delete(response->cmdc_hep_purchase_id);
                response->cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                CMDC_HEP_FREE(response);
                lStatus = CMDC_HEP_HandleDestroy(CMDC_HEP_PtrToInt(pResponseNode->responseHandle));
                pResponseNode->responseHandle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            }

            CMDC_HEP_FREE(pResponseNode);
            pResponseNode = NULL;

            lStatus = CMDC_HEP_API_STATUS_OK;
            break;
        }
        else
        {
            /*MISRA*/
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}



void CMDC_HEP_ResponseMgr_InitErrorResponse(CMDC_HEP_API_ErrorResponse_t *errorResponse)
{
    if (errorResponse != NULL)
    {
        errorResponse->error_id             = 0U;
        errorResponse->error_message        = SYSTEMSTRING_NULL_HANDLE;
        errorResponse->num_of_error_data   = 0U;
        errorResponse->error_data          = NULL;
    }
}

SYSTEM_STATUS CMDC_HEP_decode_Error_object(const void *object, CMDC_HEP_API_ErrorResponse_t *errorResponse, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS lStatus  = CMDC_HEP_API_STATUS_OK;
    uint8_t       *lStr = NULL;
    uint32_t      lArraySize = 0U, i = 0U;
    void          *lArrayObj = NULL, *lObj = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_Error_object");

    CMDC_HEP_ResponseMgr_InitErrorResponse(errorResponse);

    if(object != NULL)
    {
        lStr = (uint8_t *)extractString(object, (char *)"code");
        if (lStr)
        {
            errorResponse->error_id = (uint32_t)CMDC_HEP_ResponseMgr_AsciiToInt((char *) lStr);
        }

        lStr = (uint8_t *)extractString(object, (char *)"message");
        if (lStr)
        {
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &errorResponse->error_message) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_CreateLong failed for error message"));
            }
        }

        lArrayObj = GetArray(object, "errorData");
        lArraySize = (uint32_t)GetArraySize(lArrayObj);

        if (lArraySize > 0U)
        {
            errorResponse->num_of_error_data = lArraySize;
            errorResponse->error_data = (CMDC_HEP_ErrorData_t *)CMDC_HEP_MALLOC((size_t)lArraySize * sizeof(CMDC_HEP_ErrorData_t));
            if (errorResponse->error_data == NULL)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    lObj = GetArrayItem(lArrayObj, i);
                    if(lObj)
                    {

                        uint8_t       *errorDescription;
                        /* Name */
                        errorDescription = (uint8_t *)extractString(lObj, "name");
                        if (errorDescription != NULL)
                        {
                            if(SYSTEMSTRING_CreateLong(errorDescription, (uint16_t)strlen((char *)errorDescription), SYSTEMSTRING_ENCODING_UTF8, lang, true, &errorResponse->error_data[i].error_name) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                            }
                        }
                        /* Value */
                        errorDescription = (uint8_t *)extractString(lObj, "value");
                        if (errorDescription != NULL)
                        {
                            if(SYSTEMSTRING_CreateLong(errorDescription, (uint16_t)strlen((char *)errorDescription), SYSTEMSTRING_ENCODING_UTF8, lang, true, &errorResponse->error_data[i].error_value) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

void CMDC_HEP_Free_Error_Response(CMDC_HEP_API_ErrorResponse_t  *error_response)
{
    uint32_t lCount;

    if(error_response != NULL)
    {
        if(error_response->error_message != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(error_response->error_message);
        }

        if (NULL != error_response->error_data)
        {
            for(lCount = 0U; lCount < error_response->num_of_error_data; lCount++)
            {
                if(error_response->error_data[lCount].error_name != SYSTEMSTRING_NULL_HANDLE)
                {
                    (void)SYSTEMSTRING_Destroy(error_response->error_data[lCount].error_name);
                }
                if(error_response->error_data[lCount].error_value != SYSTEMSTRING_NULL_HANDLE)
                {
                    (void)SYSTEMSTRING_Destroy(error_response->error_data[lCount].error_value);
                }
            }
            CMDC_HEP_FREE(error_response->error_data);
            error_response->error_data = NULL;
        }
        CMDC_HEP_FREE(error_response);
    }
}

SYSTEM_STATUS CMDC_HEP_ResponseMgr_GetPurchaseResponse(
                                CMDC_HEP_API_ObjectHandle_t  response_handle,
                                CMDC_HEP_API_PurchaseTransactionResponse_t     *purchase_response)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t         *pResponseNode;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResponseMgr_GetPurchaseResponse");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_HEP_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else if((response_handle == pResponseNode->responseHandle) && (true != pResponseNode->isParamBag))
        {

            CMDC_HEP_API_PurchaseTransactionResponse_t     *purchase_Info = CMDC_HEP_GetTransactionResponse(pResponseNode->responseHandle);

            purchase_response->cmdc_hep_offer_id         = purchase_Info->cmdc_hep_offer_id;
            purchase_response->cmdc_hep_purchase_id      = purchase_Info->cmdc_hep_purchase_id;
            purchase_response->cmdc_hep_rental_period    = purchase_Info->cmdc_hep_rental_period;

            CMDC_HEP_LOG_INFO(("OfferId %d Rental Period %d PurchaseId %d",purchase_response->cmdc_hep_offer_id,
                                                                           purchase_response->cmdc_hep_rental_period,
                                                                           purchase_response->cmdc_hep_purchase_id));
            CMDC_HEP_LOG_INFO(("CMDC_HEP_ResponseMgr_GetPurchaseResponse is successful"));
            lStatus = CMDC_HEP_API_STATUS_OK;
            break;
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Response Handle Not Matched"));
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static CMDC_HEP_API_PurchaseTransactionResponse_t * CMDC_HEP_GetTransactionResponse(CMDC_HEP_API_ObjectHandle_t responseHandle)
{
    void *objectHandle = NULL;
    SYSTEM_STATUS  system_status;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetTransactionResponse");

    system_status = SYSTEMUTIL_HDL_GetObject(CMDC_HEP_PtrToInt(responseHandle),&objectHandle);

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        CMDC_HEP_LOG_ERROR(("Can't retrieve the object with this handle: 0x%x",responseHandle));
    }

    return (CMDC_HEP_API_PurchaseTransactionResponse_t *)objectHandle;
}




/* Convert a string numeric representation to an integer */

int CMDC_HEP_ResponseMgr_AsciiToInt(const char * a)
{
    int i = 0;
    int r = 0;
    int y = 1;
    int l = (int)strlen(a);
    int n = 0;

    for(i = l - 1; i > -1; i--)
    {
        n = CMDC_HEP_ResponseMgr_CharToInt(a[i]);
        if(n < 0)
        {
            return(-1);
        }

        r += (n * y);
        y *= 10;
    }

    return r;
}

static int CMDC_HEP_ResponseMgr_CharToInt(char a)
{
    int i = -1;
    char t = a;

    if((a >= '0') && ( a <= '9'))
    {
       t = t-(char)48;
       i = 0;
    }

    return ((-1 == i)? i : (int)t);
}

