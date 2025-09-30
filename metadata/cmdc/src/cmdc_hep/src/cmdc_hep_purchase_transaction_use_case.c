#include "parser_api.h"

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_response.h"
#include "hep_response.h"

extern SYSTEMUTIL_DLIST_List_t f_responsemgr_responseList;

static SYSTEM_STATUS CMDC_HEP_decode_Purchase_Transaction_Response(const void *object, CMDC_HEP_API_PurchaseTransactionResponse_t *pruchaseResponse, SYSTEMLANG_ISO639 lang);

static SYSTEM_STATUS CMDC_HEP_ResponseMgr_AddResponse(CMDC_HEP_API_ObjectHandle_t              responseHandle,
                                                      CMDC_HEP_API_ClientHandle_t              clientHdl);

static SYSTEM_STATUS CMDC_HEP_decode_Purchase_Object(const void *object, CMDC_HEP_API_PurchaseTransactionResponse_t *pruchaseResponse, SYSTEMLANG_ISO639 lang);

void CMDC_HEP_ResponseMgr_InitPurchaseResponse(CMDC_HEP_API_PurchaseTransactionResponse_t *purchaseResponse);

extern int CMDC_HEP_ResponseMgr_AsciiToInt(const char * a);

/*
* Decodes and strores purchase option response
*/
SYSTEM_STATUS   CMDC_HEP_decode_purchaseTransaction_Response(const void *jsonObject,
                                                    CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                    CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{
    void *response = NULL;
    SYSTEMUTIL_HDL_Handle_t handle = SYSTEMUTIL_INVALID_HANDLE;
    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaceOption_Response");

    /*Misra*/
    pReqDataInfo = pReqDataInfo;

    response = CMDC_HEP_MALLOC(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

    if (response != NULL)
    {
        lStatus = CMDC_HEP_HandleCreate(response, &handle);
        if(lStatus == CMDC_HEP_API_STATUS_OK)
        {
            pNotifyResponse->response_handle = CMDC_HEP_IntToPtr(handle);

            if (CMDC_HEP_API_STATUS_OK == CMDC_HEP_decode_Purchase_Transaction_Response(jsonObject, (CMDC_HEP_API_PurchaseTransactionResponse_t*)response, SYSTEMLANG_ANY))
            {
                lStatus = CMDC_HEP_ResponseMgr_AddResponse(pNotifyResponse->response_handle,
                                                           pReqDataInfo->clientHdl);
                if(lStatus != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("Response handle creation failed"));
                }
                else
                {
                    CMDC_HEP_LOG_INFO(("Response object decoded successfully"));
                }
            }
            else
            {
                CMDC_HEP_LOG_ERROR(("Response decode failed"));
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleCreate is failed"));
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed"));
    }

    pNotifyResponse->status = lStatus;
    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}

static SYSTEM_STATUS CMDC_HEP_decode_Purchase_Transaction_Response(const void *object, CMDC_HEP_API_PurchaseTransactionResponse_t *pruchaseResponse, SYSTEMLANG_ISO639 lang)
{

    SYSTEM_STATUS lStatus  = CMDC_HEP_API_STATUS_OK;
    uint32_t      lArraySize = 0U, i = 0U;
    void          *lArrayObj = NULL,
                  *lPurchaseObj = NULL;
    uint32_t      no_of_purchase = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_Purchase_Transaction_Response");

    lArrayObj = GetArray(object, "purchase");
    lArraySize = (uint32_t)GetArraySize(lArrayObj);
    if (lArraySize > 0U)
    {
        /* No of purchase assumed to be 1 */
        no_of_purchase = lArraySize;
        for(i = 0U; i < no_of_purchase; i++)
        {
            lPurchaseObj = GetArrayItem(lArrayObj, i);
            if (CMDC_HEP_decode_Purchase_Object(lPurchaseObj, pruchaseResponse, lang) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_decode_Purchase_Object failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Nothing to decode"));
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS CMDC_HEP_decode_Purchase_Object(const void *object, CMDC_HEP_API_PurchaseTransactionResponse_t *pruchaseResponse, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS lStatus   = CMDC_HEP_API_STATUS_OK;
    uint8_t       *lStr     = NULL;
    uint32_t      lInteger  = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_Purchase_Transaction_Response");

    CMDC_HEP_ResponseMgr_InitPurchaseResponse(pruchaseResponse);

    if(object != NULL)
    {
        lStr = (uint8_t *)extractString(object, (char *)"offerId");

        if (lStr)
        {
            CMDC_HEP_LOG_INFO(("\"Offer Id\" %s",lStr));
            pruchaseResponse->cmdc_hep_offer_id = (uint32_t)CMDC_HEP_ResponseMgr_AsciiToInt((char *) lStr);
        }
        else
        {
            CMDC_HEP_LOG_INFO(("\"Offer Id\" property not present"));
        }
        lStr = (uint8_t *)extractString(object, (char *)"purchaseId");
        if (lStr)
        {
            CMDC_HEP_LOG_INFO(("\"Purchase Id\"  %s",lStr));
            /* Locator type should be changed in future */
            if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,  SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &pruchaseResponse->cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
            else if (SYSTEMLOCATOR_SetStringProperty(pruchaseResponse->cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
            else
            {
                CMDC_HEP_LOG_INFO(("SYSTEMLOCATOR_SetStringProperty for cmdc_hep_purchase_id passed"));
            }
        }
        else
        {
            CMDC_HEP_LOG_INFO(("\"Purchase Id\" property not present"));
        }

        lInteger = extractInteger(object, (char *)"rentalPeriod");
        if(lInteger > 0U)
        {
            CMDC_HEP_LOG_INFO(("\"Rental Period\" %d", lInteger));
            pruchaseResponse->cmdc_hep_rental_period = lInteger;
        }
        else
        {
            CMDC_HEP_LOG_INFO(("\"Rental Period\" property not present or zero"));
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

void CMDC_HEP_ResponseMgr_InitPurchaseResponse(CMDC_HEP_API_PurchaseTransactionResponse_t *purchaseResponse)
{
    if (purchaseResponse != NULL)
    {
        purchaseResponse->cmdc_hep_offer_id       = 0U;
        purchaseResponse->cmdc_hep_purchase_id    = SYSTEMLOCATOR_ILLEGAL_HANDLE;
        purchaseResponse->cmdc_hep_rental_period  = 0U;
    }
}

static SYSTEM_STATUS CMDC_HEP_ResponseMgr_AddResponse(CMDC_HEP_API_ObjectHandle_t              responseHandle,
                                                      CMDC_HEP_API_ClientHandle_t              clientHdl)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t        *pResponseNode;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResponseMgr_AddResponse");

    pResponseNode = (CMDC_HEP_Response_Node_t*)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_Response_Node_t));
    if (pResponseNode == NULL)
    {
        CMDC_HEP_LOG_ERROR(("Node allocation failed"));
    }
    else
    {
        pResponseNode->responseHandle = responseHandle;
        pResponseNode->clientHdl = clientHdl;
        pResponseNode->isParamBag = false;

        if(SYSTEMUTIL_DLIST_NodeCreate(&lNode, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), pResponseNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            CMDC_HEP_FREE(pResponseNode);
        }
        else if(SYSTEMUTIL_DLIST_Append(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
            CMDC_HEP_FREE(pResponseNode);
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;

}

