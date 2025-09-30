#include "parser_api.h"

#include "cmdc_hep_internal.h"
#include "cmdc_hep_api_common.h"
#include "hep_response_pb_buffer.h"
#include "hep_response.h"
#include "cmdc_hep_response_property.h"
#include "hep_response_pb_storage.h"
#include "cmdc_hep_response.h"

extern CMDC_HEP_Response_Buffer_Manager_Head_t *pHEPBuffHead;

/*
* Decodes and strores purchase transaction response
*/
SYSTEM_STATUS   CMDC_HEP_decode_purchaseTransaction_Response(const void *jsonObject,
                                                    CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                    CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{

    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Response_Data_t     *tranResponseObject = NULL;
    CMDC_HEP_Response_Data_t     *itemObj = NULL;

    HEP_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {HEP_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {HEP_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {HEP_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_authorisation_Response");

    do
    {

      /* Creating the buffer */
        lStatus = HEP_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pHEPBuffHead);
        if( CMDC_HEP_API_STATUS_OK != lStatus )
        {
            CMDC_HEP_LOG_ERROR(("HEP_Response_Buffer_Manager_Create_Response_Buffers Failde lStatus - 0x%x",lStatus));
            break;
        }

        /* Allocate the init/root node */
        tranResponseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
        if( NULL == tranResponseObject)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
            break;
        }

        tranResponseObject->actualObjId = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT;
        tranResponseObject->propId      = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT;

       itemObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"purchase",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT_PURCHASE_TRANSACTION,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                             CMDC_HEP_decode_purchase_object);
        if(NULL != itemObj)
        {
            tranResponseObject->pSubLevelObj = itemObj;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_FAILED;
        }

    }while(0);

    if((CMDC_HEP_API_STATUS_OK == lStatus) && (NULL != tranResponseObject))
    {
        lStatus = CMDC_HEP_Response_pb_AddResponse((CMDC_HEP_API_ObjectHandle_t)tranResponseObject,
                                               pReqDataInfo->clientHdl,
                                               CMDC_HEP_Get_Buff_Head());
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)tranResponseObject;
    }

/* Error Handling, if there was an error in parsing, clean up */
    if( (CMDC_HEP_API_STATUS_OK != lStatus) && (NULL != tranResponseObject) )
    {
        CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)tranResponseObject, 0U);
        (void)HEP_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_HEP_Get_Buff_Head());
    }

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchase_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchase_object");
    do
    {

        purchaseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
        if(NULL == purchaseObject)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        purchaseObject->propId = objId;
        purchaseObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseObject);
            purchaseObject = NULL;
            break;
        }

        CMDC_HEP_extractStringAndStore(jsonObject, purchaseObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_OFFER_ID);
        CMDC_HEP_extractStringAndStore(jsonObject, purchaseObject, "purchaseId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_PURCHASE_ID);
        CMDC_HEP_extractIntegerAndStore(jsonObject, purchaseObject, "rentalPeriod", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_I_RENTAL_PERIOD);
        CMDC_HEP_extractSystimeAndStore(jsonObject, purchaseObject, "expirationDate", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_SYSTIME_EXPIRATION_DATE);

    }while(0);

    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseObject;
}


