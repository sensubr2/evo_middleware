#include "parser_api.h"

#include "cmdc_hep_internal.h"
#include "cmdc_hep_api_common.h"
#include "hep_response_pb_buffer.h"
#include "hep_response.h"
#include "cmdc_hep_response_property.h"
#include "hep_response_pb_storage.h"
#include "cmdc_hep_response.h"

#define HEP_NUM_OF_OBJECTS                                 20

extern SYSTEMUTIL_DLIST_List_t f_responsemgr_responseList;

/* 
* gHEPObjectNumProps is global structure that contains num of properties
* for given object
*/
/* HEP_NUM_OF_OBJECTS needs to be updated everytime new object is inserted in gHEPObjectNumProps structure*/
CMDC_HEP_Object_Num_Props_t      gHEPObjectNumProps[HEP_NUM_OF_OBJECTS] = 
{
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_OBJECT, 4},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT, 10},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_OBJECT, 3},
    {CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_SWAP_OBJECT, 1},
    {CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_OBJECT, 6},
    {CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_OBJECT, 3},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_OBJECT, 4},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT, 7},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT, 11},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_OBJECT, 3},
    {CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_BUNDLE_OBJECT, 1},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT, 13},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_OBJECT, 1},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_OBJECT, 2},
    {CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_OBJECT, 2}
};

CMDC_HEP_Response_Buffer_Manager_Head_t *pHEPBuffHead = NULL;

extern void CMDC_HEP_ResponseMgr_InitErrorResponse(CMDC_HEP_API_ErrorResponse_t *errorResponse);

/*!
 * @brief Returns the static Buffer head required in many calls.
 * The reason it is put in fuction is -
 * later if we need to support multiple threads handling response then this function will be updated.
 *
 * @param[in]
 * void
 *
 * @retval CMDC_Response_Buffer_Manager_Head_t is retunred,
 *
 */

CMDC_HEP_Response_Buffer_Manager_Head_t *CMDC_HEP_Get_Buff_Head(void)
{
    return pHEPBuffHead;
}

/*
* This function allocates memory for CMDC_HEP_Response_Data_t structure
* It also intializes its corresponsding structure members
*/

CMDC_HEP_Response_Data_t *CMDC_HEP_Response_Data_Allocate_Init_Node(void)
{
    CMDC_HEP_Response_Data_t *pDataNode = NULL;

    pDataNode = (CMDC_HEP_Response_Data_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_Response_Data_t));

    if(pDataNode)
    {
        pDataNode ->pSubLevelObj = NULL;
        pDataNode ->propId = 0xFFFFFFFF;
        pDataNode->actualObjId = CMDC_HEP_INVALID_PROP_ID;
        pDataNode ->isArr  = CMDC_HEP_RESPONSE_IS_ARR_NOT_VALID;
        pDataNode ->pPropList = NULL;
        pDataNode ->pNextArrElmt= NULL;
        pDataNode ->pSingleObject = NULL;
    }

    return pDataNode;
}

/* This will Free the Object */
void CMDC_HEP_Response_Free_Objects(CMDC_HEP_Response_Data_t *pObject, unsigned int uiIsArrElem)
{
    if(pObject == NULL)
    {
        return;
    }
    if((pObject ->pSubLevelObj != NULL) && (uiIsArrElem != CMDC_HEP_RESPONSE_IS_ARR_ELEM_TRUE))
    {
        CMDC_HEP_Response_Free_Objects(pObject->pSubLevelObj, CMDC_HEP_RESPONSE_IS_ARR_ELEM_FALSE);
    }

    if( (pObject ->isArr) || (uiIsArrElem == CMDC_HEP_RESPONSE_IS_ARR_ELEM_TRUE))
    {
        if((uiIsArrElem == CMDC_HEP_RESPONSE_IS_ARR_ELEM_TRUE) && (pObject->pSubLevelObj) )
        {
            CMDC_HEP_Response_Free_Objects(pObject->pSubLevelObj, CMDC_HEP_RESPONSE_IS_ARR_ELEM_FALSE);
        }

        if(pObject->pNextArrElmt != NULL)
        {
            CMDC_HEP_Response_Free_Objects(pObject->pNextArrElmt, CMDC_HEP_RESPONSE_IS_ARR_ELEM_TRUE);
        }

    }
    else if (pObject->pSingleObject!= NULL)
    {
        CMDC_HEP_Response_Free_Objects(pObject->pSingleObject, CMDC_HEP_RESPONSE_IS_ARR_ELEM_FALSE);
    }
    else
    {
        /* MISRA */
    }

    CMDC_HEP_Response_Free_Element(&pObject);
    return;

}


/*
* This function will free prope list and corresponding propList data
*/
void  CMDC_HEP_Response_Free_Element(CMDC_HEP_Response_Data_t **pFreeNode)
{
    uint8_t i = 0U;
    CMDC_HEP_Prop_Data_t *pTempPropData = NULL;

    if(*pFreeNode)
    {
        if((*pFreeNode)->pPropList)
        {
            if((*pFreeNode)->pPropList->pPropBag)
            {
                for(i = 0U; i < (*pFreeNode)->pPropList->iTotalElem; i++)
                {
                    pTempPropData = &((*pFreeNode)->pPropList->pPropBag[i + 1]);
                    if((NULL != pTempPropData) && (pTempPropData->usNumOfElem > 1))
                    {
                        CMDC_HEP_FREE(pTempPropData->data);
                        pTempPropData->data = NULL;
                    }
                }
                CMDC_HEP_FREE((*pFreeNode)->pPropList->pPropBag);
                (*pFreeNode)->pPropList->pPropBag = NULL;
            }
            /* Now free the propList itself */
            CMDC_HEP_FREE((*pFreeNode)->pPropList);
            (*pFreeNode)->pPropList = NULL;
        }
    }
    CMDC_HEP_FREE(*pFreeNode);
    *pFreeNode = NULL;
    return;
}



/*
* This function returns number of properties present in object
*/
void CMDC_HEP_Response_Get_Total_Obj_Props(uint32_t uiActualObjId, uint32_t *uiTotalPropsInSchema)
{
    uint16_t i = 0U;

    *uiTotalPropsInSchema = 0U;

    for(i = 0U;i < HEP_NUM_OF_OBJECTS; i++)
    {
        if(uiActualObjId == (uint32_t)(gHEPObjectNumProps[i].uiObjectId))
        {
            *uiTotalPropsInSchema = (uint32_t)(gHEPObjectNumProps[i].usNumOfProps);
        }
    }
    return;
}

/*
* Decodes and storescheck authorisation response
*/
SYSTEM_STATUS   CMDC_HEP_decode_authorisation_Response(const void *jsonObject,
                                              CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                              CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{

    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Response_Data_t     *AuthResponseObject = NULL;
    CMDC_HEP_Response_Data_t     *itemObj = NULL;

    HEP_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {HEP_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {HEP_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {HEP_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_authorisation_Response");

    /*Misra*/
    pReqDataInfo = pReqDataInfo;

/* Creating the buffer */
    lStatus = HEP_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pHEPBuffHead);
    if( CMDC_HEP_API_STATUS_OK == lStatus )
    {
        /* Allocate the init/root node */
        AuthResponseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
        if( NULL != AuthResponseObject)
        {

            AuthResponseObject->actualObjId = CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT;
            AuthResponseObject->propId      = CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT;

            itemObj = CMDC_HEP_decode_array_object(jsonObject,
                                                   (uint8_t *)"item",
                                                   CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT_AUTHORIZATION_ITEM,
                                                   CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                   CMDC_HEP_decode_item_object);
            if(NULL != itemObj)
            {
                AuthResponseObject->pSubLevelObj = itemObj;
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
            else
            {
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Buffer_Manager_Create_Response_Buffers Failde lStatus - 0x%x",lStatus));
    }

    if((CMDC_HEP_API_STATUS_OK == lStatus) && (NULL != AuthResponseObject))
    {
        lStatus = CMDC_HEP_Response_pb_AddResponse((CMDC_HEP_API_ObjectHandle_t)AuthResponseObject,
                                               pReqDataInfo->clientHdl,
                                               CMDC_HEP_Get_Buff_Head());
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)AuthResponseObject;
    }

/* Error Handling, if there was an error in parsing, clean up */
    if( (CMDC_HEP_API_STATUS_OK != lStatus) && (NULL != AuthResponseObject) )
    {
        CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)AuthResponseObject, 0U);
        (void)HEP_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_HEP_Get_Buff_Head());
    }

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}

/*
* Decodes and strores purchase option response
*/
SYSTEM_STATUS   CMDC_HEP_decode_purchaceOption_Response(const void *jsonObject,
                                               CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                               CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{

    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Response_Data_t     *purchaseResponseObject = NULL;
    CMDC_HEP_Response_Data_t     *purchaseInfoObj        = NULL;

    HEP_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {HEP_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {HEP_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {HEP_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaceOption_Response");

    /*Misra*/
    pReqDataInfo = pReqDataInfo;

  /* Creating the buffer */
    lStatus = HEP_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pHEPBuffHead);
    if( CMDC_HEP_API_STATUS_OK == lStatus )
    {
        /* Allocate the init/root node */
        purchaseResponseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
        if( NULL != purchaseResponseObject)
        {

            purchaseResponseObject->actualObjId = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT;
            purchaseResponseObject->propId      = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT;

            purchaseInfoObj = CMDC_HEP_decode_array_object(jsonObject,
                                                           (uint8_t *)"purchaseInfo",
                                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT_PURCHASE_INFO,
                                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_OBJECT,
                                                            CMDC_HEP_decode_purchaseInfo_object);

            if(NULL != purchaseInfoObj)
            {
                purchaseResponseObject->pSubLevelObj = purchaseInfoObj;
            }

            /* Allocate memory by asking how much the object contains, else default will be allocated. */
            lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseResponseObject);

            if(CMDC_HEP_API_STATUS_OK == lStatus)
            {
                CMDC_HEP_extractStringAndStore(jsonObject, purchaseResponseObject, "cookie", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_S_COOKIE);
            }
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Buffer_Manager_Create_Response_Buffers Failde lStatus - 0x%x",lStatus));
    }

    if((CMDC_HEP_API_STATUS_OK == lStatus) && (NULL != purchaseResponseObject))
    {
        lStatus = CMDC_HEP_Response_pb_AddResponse((CMDC_HEP_API_ObjectHandle_t)purchaseResponseObject,
                                               pReqDataInfo->clientHdl,
                                               CMDC_HEP_Get_Buff_Head());
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)purchaseResponseObject;
    }

/* Error Handling, if there was an error in parsing, clean up */

    if( (CMDC_HEP_API_STATUS_OK != lStatus) && (NULL != purchaseResponseObject) )
    {
        CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)purchaseResponseObject, 0U);
        (void)HEP_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_HEP_Get_Buff_Head());
    }

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}

/*
 * CMDC_HEP_decode_array_object() function extracts object  given its key string value 
 * and populates CMDC_HEP_Response_Data_t structure.
 *
 * @param[in]
 * jsonObject - pointer to json object 
 * key - key string value  of object which needs to be parsed and stored
 * objId - object ID of the object to be decoded
 * actualObjId - actual objecu ID of the object to be decoded
 * decodeFn - decode function to be called to decode object
 * 
 * @retval - pointer to CMDC_HEP_Response_Data_t containg onbject to be parsed is retunred if SUCESS 
 * else NULL is returned if object is not present in JSON
 *
 */
CMDC_HEP_Response_Data_t   *CMDC_HEP_decode_array_object(const void                       *jsonObject,
                                                    uint8_t                    *key,
                                                    CMDC_HEP_property_id_t          objId,
                                                    CMDC_HEP_property_id_t          actualObjId,
                                                    CMDC_HEP_DECODEOBJECT           decodeFn)
{

    SYSTEM_STATUS                   lStatus                 = CMDC_HEP_API_STATUS_OK;
    uint32_t                        lArraySize          = 0U, i = 0U;
    void                            *lArrayObj          = NULL, *lObj = NULL;
    CMDC_HEP_Response_Data_t             *objArr = NULL;
    CMDC_HEP_Response_Data_t             *objPointer = NULL;
    CMDC_HEP_Response_Data_t             *pTempArrayData = NULL;
    CMDC_HEP_Response_Data_t             *pTempPrevArrayData = NULL;
    parserValueType_t               type = PV_TYPE_UNDEF;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_array_object");

    /*Misra*/
    key = key;

/* Allocates and inits CMDC_HEP_Response_Data_t structure */
    objArr = CMDC_HEP_Response_Data_Allocate_Init_Node();
    type = getType(jsonObject, (const char *)key);

/*Check if memory is alocated for objArr */
    if(NULL == objArr)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        CMDC_HEP_LOG_ERROR(("MEMORY UNAVAILABLE"));
    }
/* Determine if object i an array or not*/
    else if(PV_ARRAY == type)
    {
        objArr->propId = objId;
        objArr->actualObjId = actualObjId;
        objArr->isArr = CMDC_HEP_RESPONSE_IS_ARR_VALID;

        lArrayObj = GetArray(jsonObject, (const char *)key);
        lArraySize = (uint32_t)GetArraySize(lArrayObj);

        CMDC_HEP_LOG_INFO(("Key is %s and array size is %d", key, lArraySize));

        for(i = 0U; i < lArraySize; i++)
        {
            lObj = GetArrayItem(lArrayObj, i);
            /*Decode properties that are present in the object*/
            objPointer = decodeFn(lObj,
                                  objId,
                                  actualObjId);
            if(NULL != objPointer)
            {
                /* Store the pointer in respective position*/
                /*Get insert position */
                pTempPrevArrayData = objArr;
                for(pTempArrayData = objArr->pNextArrElmt;
                    pTempArrayData != NULL;
                    pTempArrayData = pTempArrayData->pNextArrElmt)
                {
                     pTempPrevArrayData = pTempPrevArrayData->pNextArrElmt;
                }
                pTempPrevArrayData->pNextArrElmt = objPointer;
            }
        }
    }
    else if(PV_OBJECT == type)
    {
            objArr->propId = objId;
            objArr->actualObjId = actualObjId;

            lArrayObj = extractObject(jsonObject, (const char *)key);

            objPointer = decodeFn(lArrayObj,
                                   objId,
                                   actualObjId);
            if(NULL != objPointer)
            {
                objArr->pSingleObject = objPointer;
            }
    }
    else
    {
        CMDC_HEP_FREE(objArr);
        objArr = NULL;
        CMDC_HEP_LOG_INFO(("No object"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return objArr;

}


CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseInfo_object(const void *jsonObject,
                                                   CMDC_HEP_property_id_t          objId,
                                                   CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseInfoObject = NULL;
    CMDC_HEP_Response_Data_t     *purchaseOptionObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseInfo_object");

    purchaseInfoObject = CMDC_HEP_Response_Data_Allocate_Init_Node();

    if(NULL != purchaseInfoObject)
    {
        purchaseInfoObject->propId = objId;
        purchaseInfoObject->actualObjId = actualObjId;

        /*purchase option object*/

        purchaseOptionObject = CMDC_HEP_decode_array_object(jsonObject,
                                                           (uint8_t *)"purchaseOption",
                                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION,
                                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                                           CMDC_HEP_decode_purchaseOptions_object);
        if(NULL != purchaseOptionObject)
        {
            purchaseInfoObject->pSubLevelObj = purchaseOptionObject;
        }

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseInfoObject);

        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseInfoObject);
            purchaseInfoObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseInfoObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_S_OFFER_ID);
            CMDC_HEP_extractBooleanAndStore(jsonObject, purchaseInfoObject, "isAuthorized", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_B_AUTHORIZED);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseInfoObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseOptions_object(const void *jsonObject,
                                                       CMDC_HEP_property_id_t          objId,
                                                       CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseOptionObject = NULL;
    CMDC_HEP_Response_Data_t     *bundleReselectObject = NULL;
    CMDC_HEP_Response_Data_t     *swapOfferObject = NULL;
    CMDC_HEP_Response_Data_t     *newBundleObject = NULL;
    CMDC_HEP_Response_Data_t     *monetaryObject = NULL;
    CMDC_HEP_Response_Data_t     *pTempPrevSubLevelData = NULL;
    CMDC_HEP_Response_Data_t     *pTempSubLevelData = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseOptions_object");

    purchaseOptionObject = CMDC_HEP_Response_Data_Allocate_Init_Node();

    if(NULL != purchaseOptionObject)
    {
        purchaseOptionObject->propId = objId;
        purchaseOptionObject->actualObjId = actualObjId;

        bundleReselectObject = CMDC_HEP_decode_array_object(jsonObject,
                                                            (uint8_t *)"bundleReselect",
                                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_RESELECT,
                                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_OBJECT,
                                                            CMDC_HEP_decode_bundleReselect_object);
        if(NULL != bundleReselectObject)
        {
            purchaseOptionObject->pSubLevelObj = bundleReselectObject;
        }

        swapOfferObject = CMDC_HEP_decode_array_object(jsonObject,
                                                       (uint8_t *)"swapOffer",
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_SWAP,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_SWAP_OBJECT,
                                                       CMDC_HEP_decode_swapOffer_object);
        if(NULL != swapOfferObject)
        {
            /*Get insert position */
            pTempPrevSubLevelData = purchaseOptionObject;
            for(pTempSubLevelData = purchaseOptionObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = swapOfferObject;
         }

        newBundleObject = CMDC_HEP_decode_array_object(jsonObject,
                                                       (uint8_t *)"newBundle",
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_NEW,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_OBJECT,
                                                       CMDC_HEP_decode_newBundle_object);
        if(NULL != newBundleObject)
        {
                /*Get insert position */
            pTempPrevSubLevelData = purchaseOptionObject;
            for(pTempSubLevelData = purchaseOptionObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = newBundleObject;
         }

        monetaryObject = CMDC_HEP_decode_array_object(jsonObject,
                                                      (uint8_t *)"monetary",
                                                      CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_MONETARY,
                                                      CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_OBJECT,
                                                      CMDC_HEP_decode_monetary_object);
        if(NULL != monetaryObject)
        {
                /*Get insert position */
            pTempPrevSubLevelData = purchaseOptionObject;
            for(pTempSubLevelData = purchaseOptionObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = monetaryObject;
         }

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseOptionObject);

        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseOptionObject);
            purchaseOptionObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseOptionObject, "uid", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_UID);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseOptionObject, "description", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION);
            CMDC_HEP_extractIntegerAndStore(jsonObject, purchaseOptionObject, "messageRef", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REF_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseOptionObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_OFFER_ID);
            CMDC_HEP_extractIntegerAndStore(jsonObject, purchaseOptionObject, "listedPrice", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseOptionObject, "currency", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_CURRENCY_CODE);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseOptionObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_bundleReselect_object(const void *jsonObject,
                                                     CMDC_HEP_property_id_t          objId,
                                                     CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *bundleReselectObject = NULL;
    CMDC_HEP_Response_Data_t     *offerToReselectObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_bundleReselect_object");

    bundleReselectObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != bundleReselectObject)
    {
        bundleReselectObject->propId = objId;
        bundleReselectObject->actualObjId = actualObjId;

        offerToReselectObject = CMDC_HEP_decode_array_object(jsonObject,
                                           (uint8_t *)"offerToReselect",
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_OBJECT_OFFER_TO_RESELECT,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_OBJECT,
                                           CMDC_HEP_decode_offerToReselect);
        if(NULL != offerToReselectObject)
        {
            bundleReselectObject->pSubLevelObj = offerToReselectObject;
        }

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(bundleReselectObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(bundleReselectObject);
            bundleReselectObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, bundleReselectObject, "bundleId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_S_BUNDLE_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, bundleReselectObject, "bundleDescription", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_S_BUNDLE_DESCRIPTION);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return bundleReselectObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_swapOffer_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *swapOfferObject = NULL;
    CMDC_HEP_Response_Data_t     *OfferToSwapObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_swapOffer_object");

    swapOfferObject = CMDC_HEP_Response_Data_Allocate_Init_Node();

    if(NULL != swapOfferObject)
    {
        swapOfferObject->propId = objId;
        swapOfferObject->actualObjId = actualObjId;

        OfferToSwapObject = CMDC_HEP_decode_array_object(jsonObject,
                                                        (uint8_t *)"offerToSwap",
                                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_SWAP_OBJECT_OFFER_TO_SWAP,
                                                        CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_OBJECT,
                                                        CMDC_HEP_decode_offerToSwap);
        if(NULL != OfferToSwapObject)
        {
            swapOfferObject->pSubLevelObj = OfferToSwapObject;
        }
        else
        {
            CMDC_HEP_FREE(swapOfferObject);
            swapOfferObject = NULL;
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return swapOfferObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_newBundle_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *newBundleObject = NULL;
    CMDC_HEP_Response_Data_t     *childOfferObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_newBundle_object");

    newBundleObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != newBundleObject)
    {
        newBundleObject->propId = objId;
        newBundleObject->actualObjId = actualObjId;

        childOfferObject = CMDC_HEP_decode_array_object(jsonObject,
                                                       (uint8_t *)"childOffer",
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_OBJECT_CHILD_OFFER,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT,
                                                       CMDC_HEP_decode_childOffer);
        if(NULL != childOfferObject)
        {
            newBundleObject->pSubLevelObj = childOfferObject;
        }

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(newBundleObject);
        if(CMDC_HEP_API_STATUS_OK == lStatus)
        {
            CMDC_HEP_extractStringAndStore(jsonObject, newBundleObject, "bundleId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_S_BUNDLE_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, newBundleObject, "bundleDescription", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_S_BUNDLE_DESCRIPTION);
            CMDC_HEP_extractIntegerAndStore(jsonObject, newBundleObject, "pickNum", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_SELECT_CHILD_OFFER_NUM);
            CMDC_HEP_extractIntegerAndStore(jsonObject, newBundleObject, "bundlePrice", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_BUNDLE_PRICE);
            CMDC_HEP_extractIntegerAndStore(jsonObject, newBundleObject, "retentionPeriod", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_RETENTION_PERIOD);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return newBundleObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_monetary_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *monetaryObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_monetary_object");

    monetaryObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != monetaryObject)
    {
        monetaryObject->propId = objId;
        monetaryObject->actualObjId = actualObjId;
        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(monetaryObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(monetaryObject);
            monetaryObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, monetaryObject, "type", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_S_TYPE);
            CMDC_HEP_extractSystimeAndStore(jsonObject, monetaryObject, "expiration", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_SYSTIME_EXPIRATION_DATE);
            CMDC_HEP_extractIntegerAndStore(jsonObject, monetaryObject, "promotion", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_I_PROMOTION);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return monetaryObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_offerToReselect(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *offerToReselectObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_offerToReselect");

    offerToReselectObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != offerToReselectObject)
    {
        offerToReselectObject->propId = objId;
        offerToReselectObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(offerToReselectObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(offerToReselectObject);
            offerToReselectObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, offerToReselectObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, offerToReselectObject, "description", CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_DESCRIPTION);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return offerToReselectObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_offerToSwap(const void *jsonObject,
                                           CMDC_HEP_property_id_t          objId,
                                           CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *offerToSwapObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_offerToSwap");

    offerToSwapObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != offerToSwapObject)
    {
        offerToSwapObject->propId = objId;
        offerToSwapObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(offerToSwapObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(offerToSwapObject);
            offerToSwapObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, offerToSwapObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, offerToSwapObject, "description", CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_DESCRIPTION);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return offerToSwapObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_childOffer(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *childOfferpObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_childOffer");

    childOfferpObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL != childOfferpObject)
    {
        childOfferpObject->propId = objId;
        childOfferpObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(childOfferpObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(childOfferpObject);
            childOfferpObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, childOfferpObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, childOfferpObject, "description", CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return childOfferpObject;
}

/*
* Decodes and strores purchase history response
*/
SYSTEM_STATUS   CMDC_HEP_decode_purchaseHistory_Response(const void *jsonObject,
                                                    const CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                    CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{

    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Response_Data_t     *historyResponseObject = NULL;
    CMDC_HEP_Response_Data_t     *recordObj = NULL;
    HEP_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {HEP_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {HEP_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {HEP_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseHistory_Response");

    /* Creating the buffer */
    lStatus = HEP_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pHEPBuffHead);
    if( CMDC_HEP_API_STATUS_OK != lStatus )
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Buffer_Manager_Create_Response_Buffers Failde lStatus - 0x%x",lStatus));
    }
    else
    {
        /* Allocate the init/root node */
        historyResponseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
        if( NULL == historyResponseObject)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
        }
        else
        {
            /* Allocate memory by asking how much the object contains, else default will be allocated. */
            lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(historyResponseObject);
            if(CMDC_HEP_API_STATUS_OK != lStatus)
            {
                CMDC_HEP_FREE(historyResponseObject);
                historyResponseObject = NULL;
            }
            else
            {

                historyResponseObject->actualObjId = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT;
                historyResponseObject->propId      = CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT;

                CMDC_HEP_extractStringAndStore(jsonObject, historyResponseObject, "householdId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_S_HOUSEHOLD_ID);

                CMDC_HEP_extractIntegerAndStore(jsonObject, historyResponseObject, "numRecords", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS);

                CMDC_HEP_extractIntegerAndStore(jsonObject, historyResponseObject, "totalRecords", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_TOTAL_PURCHASE_RECORDS);

                CMDC_HEP_extractBooleanAndStore(jsonObject, historyResponseObject, "isFirstPage", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_B_FIRST_PAGE);

                CMDC_HEP_extractBooleanAndStore(jsonObject, historyResponseObject, "isLastPage", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_B_LAST_PAGE);

                CMDC_HEP_extractIntegerAndStore(jsonObject, historyResponseObject, "requiredBytes", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_REQUIRED_BYTES);

                recordObj = CMDC_HEP_decode_array_object(jsonObject,
                                                     (uint8_t *)"record",
                                                     CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                                     CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT,
                                                     CMDC_HEP_decode_purchaseHistory_recordObject);
                if(NULL != recordObj)
                {
                    historyResponseObject->pSubLevelObj = recordObj;
                }
            }
        }
    }

    if((CMDC_HEP_API_STATUS_OK == lStatus) && (NULL != historyResponseObject))
    {
        lStatus = CMDC_HEP_Response_pb_AddResponse((CMDC_HEP_API_ObjectHandle_t)historyResponseObject,
                                               pReqDataInfo->clientHdl,
                                               CMDC_HEP_Get_Buff_Head());
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)historyResponseObject;
    }

    /* Error Handling, if there was an error in parsing, clean up */
    if( (CMDC_HEP_API_STATUS_OK != lStatus) && (NULL != historyResponseObject) )
    {
        CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)historyResponseObject, 0U);
        (void)HEP_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_HEP_Get_Buff_Head());
    }

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseHistory_recordObject(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseHistoryObject = NULL;
    CMDC_HEP_Response_Data_t     *purchaseDeviceObj = NULL;
    CMDC_HEP_Response_Data_t     *bundleOfferObj = NULL;
    CMDC_HEP_Response_Data_t     *purchaseOptionObj = NULL;
    CMDC_HEP_Response_Data_t     *metadataObj = NULL;
    CMDC_HEP_Response_Data_t     *paymentInfoObj = NULL;
    CMDC_HEP_Response_Data_t     *pTempPrevSubLevelData = NULL;
    CMDC_HEP_Response_Data_t     *pTempSubLevelData = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseHistory_recordObject");

    purchaseHistoryObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseHistoryObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseHistoryObject->propId = objId;
        purchaseHistoryObject->actualObjId = actualObjId;

        purchaseDeviceObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"purchasingDevice",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_DEVICE,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_OBJECT,
                                             CMDC_HEP_decode_purchaseDeviceInfo_object);
        if(NULL != purchaseDeviceObj)
        {
            purchaseHistoryObject->pSubLevelObj = purchaseDeviceObj;
        }

        bundleOfferObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"bundleOffer",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_OFFER_BUNDLE,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_BUNDLE_OBJECT,
                                             CMDC_HEP_decode_purchaseBundleOffer_object);
        if(NULL != bundleOfferObj)
        {
            /*Get insert position */
            pTempPrevSubLevelData = purchaseHistoryObject;
            for(pTempSubLevelData = purchaseHistoryObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = bundleOfferObj;
        }

        purchaseOptionObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"purchaseOption",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_OPTION,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                             CMDC_HEP_decode_purchaseOptions_object);
        if(NULL != purchaseOptionObj)
        {
            /*Get insert position */
            pTempPrevSubLevelData = purchaseHistoryObject;
            for(pTempSubLevelData = purchaseHistoryObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = purchaseOptionObj;
        }

        metadataObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"metadata",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_METADATA,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT,
                                             CMDC_HEP_decode_purchaseMetadata_object);
        if(NULL != metadataObj)
        {
            /*Get insert position */
            pTempPrevSubLevelData = purchaseHistoryObject;
            for(pTempSubLevelData = purchaseHistoryObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = metadataObj;
        }

        paymentInfoObj = CMDC_HEP_decode_array_object(jsonObject,
                                             (uint8_t *)"paymentInfo",
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PAYMENT_INFO,
                                             CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_OBJECT,
                                             CMDC_HEP_decode_purchasePaymentInfo_object);
        if(NULL != paymentInfoObj)
        {
            /*Get insert position */
            pTempPrevSubLevelData = purchaseHistoryObject;
            for(pTempSubLevelData = purchaseHistoryObject->pSubLevelObj;
                pTempSubLevelData != NULL;
                pTempSubLevelData = pTempSubLevelData->pSubLevelObj)
            {
                 pTempPrevSubLevelData = pTempPrevSubLevelData->pSubLevelObj;
            }
            pTempPrevSubLevelData->pSubLevelObj = paymentInfoObj;
        }
        
        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseHistoryObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseHistoryObject);
            purchaseHistoryObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseHistoryObject, "purchaseId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PURCHASE_ID);
            CMDC_HEP_extractIntegerAndStore(jsonObject, purchaseHistoryObject, "itemStatus", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_I_RECORD_STATUS);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseHistoryObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_OFFER_ID);
            CMDC_HEP_extractDecimalAndStoreAsString(jsonObject, purchaseHistoryObject, "price", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PRICE);
            CMDC_HEP_extractSystimeAndStore(jsonObject, purchaseHistoryObject, "purchaseDate", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_SYSTIME_PURCHASE_DATE);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseHistoryObject, "billingRecord", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_BILLING_RECORD);
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseHistoryObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseDeviceInfo_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseDeviceInfoObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseDeviceInfo_object");

    purchaseDeviceInfoObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseDeviceInfoObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseDeviceInfoObject->propId = objId;
        purchaseDeviceInfoObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseDeviceInfoObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseDeviceInfoObject);
            purchaseDeviceInfoObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseDeviceInfoObject, "deviceId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_S_DEVICE_ID);
            CMDC_HEP_extractStringAndStoreAsInteger(jsonObject, purchaseDeviceInfoObject, "idType", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_I_DEVICE_ID_TYPE);
            CMDC_HEP_extractIntegerAndStore(jsonObject, purchaseDeviceInfoObject, "deviceType", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_I_DEVICE_TYPE);
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseDeviceInfoObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseBundleOffer_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseBundleOfferObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseBundleOffer_object");

    purchaseBundleOfferObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseBundleOfferObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseBundleOfferObject->propId = objId;
        purchaseBundleOfferObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseBundleOfferObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseBundleOfferObject);
            purchaseBundleOfferObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseBundleOfferObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_BUNDLE_S_OFFER_ID);
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseBundleOfferObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadata_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseMetadataObject = NULL;
    CMDC_HEP_Response_Data_t     *propObj = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseMetadata_object");

    purchaseMetadataObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseMetadataObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseMetadataObject->propId = objId;
        purchaseMetadataObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseMetadataObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseMetadataObject);
            purchaseMetadataObject = NULL;
        }
        else
        {
            CMDC_HEP_extractDecimalAndStoreAsString(jsonObject, purchaseMetadataObject, "displayPrice", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_DISPLAY_PRICE);
            CMDC_HEP_extractStringAndStoreAsInteger(jsonObject, purchaseMetadataObject, "authorizationType", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_AUTHORIZATION_TYPE);

            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "assetTitle", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_ASSET_TITLE);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "purchasedEntity", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PURCHASED_ENTITY);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "productName", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_NAME);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "productDescription", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_DESCRIPTION);

            CMDC_HEP_extractSystimeAndStore(jsonObject, purchaseMetadataObject, "startDate", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_START_DATE);
            CMDC_HEP_extractSystimeAndStore(jsonObject, purchaseMetadataObject, "endDate", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_END_DATE);

            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "profileId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PROFILE_ID);

            CMDC_HEP_extractStringAndStoreAsInteger(jsonObject, purchaseMetadataObject, "purchaseStatus", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_PURCHASE_STATUS);

            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "contentId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_CONTENT_ID);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataObject, "smsId", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_SMS_ID);

            propObj = CMDC_HEP_decode_array_object(jsonObject,
                                                 (uint8_t *)"properties",
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT_METADATA_EXTENDED,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_OBJECT,
                                                 CMDC_HEP_decode_purchaseMetadataExtended_object);
            if(NULL != propObj)
            {
                purchaseMetadataObject->pSubLevelObj = propObj;
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseMetadataObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadataExtended_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseMetadataExtObject = NULL;
    CMDC_HEP_Response_Data_t     *extPropObj = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseMetadataExtended_object");

    purchaseMetadataExtObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseMetadataExtObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseMetadataExtObject->propId = objId;
        purchaseMetadataExtObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseMetadataExtObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseMetadataExtObject);
            purchaseMetadataExtObject = NULL;
        }
        else
        {
            extPropObj = CMDC_HEP_decode_array_object(jsonObject,
                                                 (uint8_t *)"property",
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT_EXTENDED_PROPERTY,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_OBJECT,
                                                 CMDC_HEP_decode_purchaseMetadataExtendedProperty_object);
            if(NULL != extPropObj)
            {
                purchaseMetadataExtObject->pSubLevelObj = extPropObj;
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseMetadataExtObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadataExtendedProperty_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchaseMetadataExtPropertObj = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchaseMetadataExtendedProperty_object");

    purchaseMetadataExtPropertObj = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchaseMetadataExtPropertObj)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchaseMetadataExtPropertObj->propId = objId;
        purchaseMetadataExtPropertObj->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchaseMetadataExtPropertObj);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchaseMetadataExtPropertObj);
            purchaseMetadataExtPropertObj = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataExtPropertObj, "name", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_S_NAME);
            CMDC_HEP_extractStringAndStore(jsonObject, purchaseMetadataExtPropertObj, "value", CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_S_VALUE);
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return purchaseMetadataExtPropertObj;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchasePaymentInfo_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId)
{
    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *purchasePaymentInfoObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_purchasePaymentInfo_object");

    purchasePaymentInfoObject = CMDC_HEP_Response_Data_Allocate_Init_Node();
    if(NULL == purchasePaymentInfoObject)
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        purchasePaymentInfoObject->propId = objId;
        purchasePaymentInfoObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(purchasePaymentInfoObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(purchasePaymentInfoObject);
            purchasePaymentInfoObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, purchasePaymentInfoObject, "metadata", CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_S_METADATA);
            CMDC_HEP_extractIntegerAndStore(jsonObject, purchasePaymentInfoObject, "paymentType", CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_I_PAYMENT_TYPE);
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return purchasePaymentInfoObject;
}

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_item_object(const void *jsonObject,
                                           CMDC_HEP_property_id_t          objId,
                                           CMDC_HEP_property_id_t          actualObjId)
{

    SYSTEM_STATUS           lStatus          = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_Response_Data_t     *itemObject = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_item_object");

    itemObject = CMDC_HEP_Response_Data_Allocate_Init_Node();

    if(NULL != itemObject)
    {
        itemObject->propId = objId;
        itemObject->actualObjId = actualObjId;

        /* Allocate memory by asking how much the object contains, else default will be allocated. */
        lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(itemObject);
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            CMDC_HEP_FREE(itemObject);
            itemObject = NULL;
        }
        else
        {
            CMDC_HEP_extractStringAndStore(jsonObject, itemObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID);
            CMDC_HEP_extractBooleanAndStore(jsonObject, itemObject, "isAuthorized", CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED);
            CMDC_HEP_extractStringAndStore(jsonObject, itemObject, "assetId", CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_ASSET_ID);
            CMDC_HEP_extractSystimeAndStore(jsonObject, itemObject, "expirationDate", CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_SYSTIME_EXPIRATION_DATE);
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return itemObject;
}

/*!
 * @brief
 *  This is responsible for adding response to the response manager response list
 *
 * @param[in]
 * responseHandle - response handle
 * CMDC_HEP_API_Client_Handle - Client handle.
 * pResponseBufferHead - Buffer head
 *
 * @retval CMDC_HEP_API_STATUS_OK                   if response is added succesfully to the response manager list
 * @retval CMDC_HEP_API_STATUS_FAILED               if adding response to response manager response list failed.
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in HEP memory pool
 */

SYSTEM_STATUS CMDC_HEP_Response_pb_AddResponse(CMDC_HEP_API_ObjectHandle_t              responseHandle,
                                          CMDC_HEP_API_ClientHandle_t              clientHdl,
                                          CMDC_HEP_Response_Buffer_Manager_Head_t       *pResponseBufferHead)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_Response_Node_t        *pResponseNode = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Response_pb_AddResponse");

    pResponseNode = (CMDC_HEP_Response_Node_t*)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_Response_Node_t));

    if( NULL != pResponseNode )
    {
        pResponseNode->responseHandle = responseHandle;
        pResponseNode->clientHdl = clientHdl;
        pResponseNode->pResponseBufferHead = pResponseBufferHead;
        pResponseNode->isParamBag = true;
        if(SYSTEMUTIL_DLIST_NodeCreate(&lNode, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), pResponseNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            CMDC_HEP_FREE(pResponseNode);
            pResponseNode = NULL;
        }
        else
        {
            if(SYSTEMUTIL_DLIST_Append(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                CMDC_HEP_FREE(pResponseNode);
                pResponseNode = NULL;
                (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
            }
            else
            {
               lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;

}

/*
* Decodes and stores check Viewed event response
*/
SYSTEM_STATUS   CMDC_HEP_decode_viewedEvent_Response(const void *jsonObject,
                                              CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                              CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse)
{

    SYSTEM_STATUS           lStatus                 = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Response_Data_t     *viewedEventResponseObject = NULL;

    HEP_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {HEP_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {HEP_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {HEP_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_decode_viewedEvent_Response");

    /* Creating the buffer */
    lStatus = HEP_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pHEPBuffHead);

    if( CMDC_HEP_API_STATUS_OK != lStatus )
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Buffer_Manager_Create_Response_Buffers Failed lStatus - 0x%x",lStatus));
    }
    else
    {
        /* Allocate the init/root node */
        viewedEventResponseObject = CMDC_HEP_Response_Data_Allocate_Init_Node();

        if( NULL == viewedEventResponseObject)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
        }
        else
        {
            viewedEventResponseObject->actualObjId = CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_OBJECT;
            viewedEventResponseObject->propId      = CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_OBJECT;

            /* Allocate memory by asking how much the object contains, else default will be allocated. */
            lStatus = CMDC_HEP_Reponse_Allocate_Property_Data(viewedEventResponseObject);

            if(CMDC_HEP_API_STATUS_OK != lStatus)
            {
                CMDC_HEP_FREE(viewedEventResponseObject);
                viewedEventResponseObject = NULL;
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_Reponse_Allocate_Property_Data Failed lStatus - 0x%x",lStatus));
            }
            else
            {
                CMDC_HEP_extractStringAndStore(jsonObject, viewedEventResponseObject, "offerId", CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_S_OFFER_ID);

                CMDC_HEP_extractSystimeAndStore(jsonObject, viewedEventResponseObject, "expirationDate", CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_SYSTIME_EXPIRATION_DATE);
            }
        }
    }

    if((CMDC_HEP_API_STATUS_OK == lStatus) && (NULL != viewedEventResponseObject))
    {
        lStatus = CMDC_HEP_Response_pb_AddResponse((CMDC_HEP_API_ObjectHandle_t)viewedEventResponseObject,
                                               pReqDataInfo->clientHdl,
                                               CMDC_HEP_Get_Buff_Head());
        pNotifyResponse->response_handle = (CMDC_HEP_API_ObjectHandle_t)viewedEventResponseObject;
    }

    /* Error Handling, if there was an error in parsing, clean up */
    if( (CMDC_HEP_API_STATUS_OK != lStatus) && (NULL != viewedEventResponseObject) )
    {
        CMDC_HEP_Response_Free_Objects((CMDC_HEP_Response_Data_t *)viewedEventResponseObject, 0U);
        (void)HEP_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_HEP_Get_Buff_Head());
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_decode_viewedEvent_Response Failed lStatus - 0x%x",lStatus));
    }

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}

