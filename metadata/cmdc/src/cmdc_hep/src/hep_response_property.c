
#include "cmdc_hep_internal.h"
#include "hep_response.h"
#include "hep_response_property.h"

static CMDC_HEP_Prop_Data_t  *HEP_ResponseGetPropertyDataNode(CMDC_HEP_Response_Data_t *pObjData, uint32_t property_id);
static uint32_t HEP_ResponseGetInternalObjCount(CMDC_HEP_Response_Data_t *pObjData, uint32_t propID, uint32_t *numElmts);
SYSTEM_STATUS HEP_ResponseGetObjHandles(uint32_t uiStartIndex,
                                        uint32_t *numElmts,
                                        CMDC_HEP_API_ObjectHandle_t *values,
                                        CMDC_HEP_Response_Data_t *pObjData);
SYSTEM_STATUS HEP_ResponseInternalGetSingleObjCount(CMDC_HEP_Response_Data_t *pObjData, uint32_t* numElmts);

typedef SYSTEM_STATUS (*HEP_COPYTOCLIENT)(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);

SYSTEM_STATUS HEP_CopyUndefined(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopyBoolean(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopyString(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopySysloc(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopySyslang(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopyInt(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopyInt64(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS HEP_CopySysTime(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);

HEP_COPYTOCLIENT gHEPCopyValfns[CMDC_HEP_TYPE_LAST] = {
    HEP_CopyUndefined,
    HEP_CopyBoolean,
    HEP_CopyString,
    HEP_CopySysloc,
    HEP_CopySyslang,
    HEP_CopyInt,
    HEP_CopyInt64,
    HEP_CopySysTime
};

typedef void (*HEP_HANDLECOPYCLIENTERROR)(uint32_t numOfValues,
                                            void *values);

void HEP_DeleteUndefined(uint32_t numOfValues, void *values);
void HEP_DeleteString(uint32_t numOfValues, void *values);
void HEP_DestroySysloc(uint32_t numOfValues, void *values);

HEP_HANDLECOPYCLIENTERROR gHEPCopyClientError[CMDC_HEP_TYPE_LAST] = {
    HEP_DeleteUndefined,
    HEP_DeleteUndefined,
    HEP_DeleteString,
    HEP_DestroySysloc,
    HEP_DeleteUndefined,
    HEP_DeleteUndefined,
    HEP_DeleteUndefined,
    HEP_DeleteUndefined
};

#define HEP_GET_COPY_VAL_FN(TYPE)      (gHEPCopyValfns[(TYPE)])
#define HEP_GET_CLIENT_ERROR_FN(TYPE)  (gHEPCopyClientError[(TYPE)])

SYSTEM_STATUS HEP_CopyBoolean(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
     *((CMDC_HEP_API_BooleanType_t *)(((CMDC_HEP_API_BooleanType_t *)to) + uiLoopVar)) = *((CMDC_HEP_API_BooleanType_t *)(from));
    return CMDC_HEP_API_STATUS_OK;
}

SYSTEM_STATUS HEP_CopyString(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    SYSTEMSTRING_Handle     *pStringHandle     = NULL;
    SYSTEM_STATUS           lStatus = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_FN_ENTRY("HEP_CopyString");
    pStringHandle = (SYSTEMSTRING_Handle *)from;
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(*pStringHandle, ((SYSTEMSTRING_Handle *)(((SYSTEMSTRING_Handle *)to) + uiLoopVar))))
    {
        lStatus = CMDC_HEP_API_STATUS_FAILED;
        *((SYSTEMSTRING_Handle *)(((SYSTEMSTRING_Handle *)to) + uiLoopVar)) = SYSTEMSTRING_NULL_HANDLE;
        CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Clone failed"));
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS HEP_CopySysloc(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{

    SYSTEM_STATUS        lStatus = CMDC_HEP_API_STATUS_OK;
#if 0
    SYSTEMLOCATOR_Handle *pLocatorHandle = NULL;
    CMDC_HEP_FN_ENTRY("HEP_CopySysloc");
    pLocatorHandle = (SYSTEMLOCATOR_Handle *)from;

    if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(*pLocatorHandle, ((SYSTEMLOCATOR_Handle *)(((SYSTEMLOCATOR_Handle *)to) + uiLoopVar))))
    {
        lStatus = CMDC_HEP_API_STATUS_FAILED;
        *((SYSTEMLOCATOR_Handle *)(((SYSTEMLOCATOR_Handle *)to) + uiLoopVar)) = SYSTEMLOCATOR_NULL_HANDLE;
        CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Clone failed"));
    }
    CMDC_HEP_FN_EXIT(lStatus);
#endif
    return lStatus;
}

SYSTEM_STATUS HEP_CopySyslang(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    *((SYSTEMLANG_ISO639 *)(((SYSTEMLANG_ISO639 *)to) + uiLoopVar)) = *((SYSTEMLANG_ISO639 *)(from));
    return CMDC_HEP_API_STATUS_OK;
}

SYSTEM_STATUS HEP_CopyInt(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    if(CMDC_HEP_PARAM_DATATYPE_INT == uiStorageType)
    {
        *((uint32_t *)(((uint32_t *)to) + uiLoopVar)) = (uint32_t)(*((uint32_t *)from));
    }
    else if(CMDC_HEP_PARAM_DATATYPE_INT64 == uiStorageType)
    {
        *((uint32_t *)(((uint32_t *)to) + uiLoopVar)) = (uint32_t)(*((xuint64_t *)from));
    }
    else
    {
        /*Data type not handled*/
    }
    return CMDC_HEP_API_STATUS_OK;
    }

SYSTEM_STATUS HEP_CopyInt64(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    *((xuint64_t *)(((xuint64_t *)to) + uiLoopVar)) = *((xuint64_t *)(from));
    return CMDC_HEP_API_STATUS_OK;
}

SYSTEM_STATUS HEP_CopySysTime(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    *((SYSTEMTIME_TIMEDATE *)(((SYSTEMTIME_TIMEDATE *)to) + uiLoopVar)) = (SYSTEMTIME_TIMEDATE)(*((SYSTEMTIME_TIMEDATE *)from));
    return CMDC_HEP_API_STATUS_OK;
}

SYSTEM_STATUS HEP_CopyUndefined(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    return CMDC_HEP_API_STATUS_FAILED;
}

void HEP_DeleteUndefined(uint32_t numOfValues, void *values)
{
    return;
}

void HEP_DeleteString(uint32_t numOfValues, void *values)
{
    uint32_t uiIndex = 0U;
    for(uiIndex = 0U;uiIndex <= numOfValues;uiIndex++)
    {
        SYSTEMSTRING_Destroy(((SYSTEMSTRING_Handle *)values)[uiIndex]);
        ((SYSTEMSTRING_Handle *)values)[uiIndex] = SYSTEMSTRING_NULL_HANDLE;
    }
}

void HEP_DestroySysloc(uint32_t numOfValues, void *values)
{
#if 0
    uint32_t uiIndex = 0U;
    for(uiIndex = 0U;uiIndex <= numOfValues;uiIndex++)
    {
        SYSTEMLOCATOR_Delete(((SYSTEMLOCATOR_Handle *)values)[uiIndex]);
        ((SYSTEMLOCATOR_Handle *)values)[uiIndex] = SYSTEMLOCATOR_NULL_HANDLE;
    }
#endif
}

SYSTEM_STATUS HEP_Response_Get_PropertyCount(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t propID, uint32_t *numElmts)
{
    CMDC_HEP_Response_Data_t    *pObjData       = NULL;
    uint32_t                uiPropID        = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("HEP_Response_Get_PropertyCount");

    pObjData = (CMDC_HEP_Response_Data_t *)object_handle;

    *numElmts = 0U;

    if(!pObjData)
    {
        CMDC_HEP_LOG_ERROR(("Object Data is NULL"));
        lStatus   = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if( !(pObjData->pPropList) &&
         !(pObjData->pSubLevelObj) &&
         (pObjData->isArr != CMDC_HEP_RESPONSE_IS_ARR_VALID) )
    {
        CMDC_HEP_LOG_ERROR(("No proplist and pSubLevelObj Object - NULL"));
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }
    else if(pObjData->pPropList)
    {
        uiPropID = CMDC_HEP_API_GET_PROPERTY_ID(propID);
        if(((uint32_t)pObjData->pPropList->iTotalElem >= uiPropID) && (pObjData->pPropList->pPropBag))
        {
            if((uint32_t)pObjData->pPropList->pPropBag[uiPropID].uiPropId == propID)
            {
                *numElmts = pObjData->pPropList->pPropBag[uiPropID].usNumOfElem;
            }
            else
            {
                CMDC_HEP_LOG_INFO(("property 0x%x not found in the object", uiPropID));
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property list is empty"));
    }

    if(!(*numElmts))
    {
        if(HEP_ResponseGetInternalObjCount(pObjData, propID, numElmts))
        {
          CMDC_HEP_LOG_INFO(("For Object the num of elem->%d", *numElmts));
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static uint32_t HEP_ResponseGetInternalObjCount(CMDC_HEP_Response_Data_t *pObjData, uint32_t propID, uint32_t *numElmts)
{
    CMDC_HEP_Response_Data_t    *pItearateData  = NULL;
    uint32_t                uiPropertyGot   = 0U;
    uint32_t                uiReturnStatus  = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("HEP_ResponseGetInternalObjCount");

    if(pObjData->propId == propID)
    {
        CMDC_HEP_LOG_INFO(("Direct match"));
        lStatus = HEP_ResponseInternalGetSingleObjCount(pObjData, numElmts);
    }

    if(CMDC_HEP_API_STATUS_FAILED == lStatus)
    {
        CMDC_HEP_LOG_INFO(("Need to traverse subLevelOBj to get the object"));
        for(pItearateData = pObjData->pSubLevelObj; pItearateData != NULL; pItearateData = pItearateData->pSubLevelObj)
        {
            if( (pItearateData->propId == propID) || (pItearateData->actualObjId == propID) )
            {
                uiPropertyGot = 1U;
                break;
            }
        }
        if(uiPropertyGot)
        {
            lStatus = HEP_ResponseInternalGetSingleObjCount(pItearateData, numElmts);
            if(CMDC_HEP_API_STATUS_FAILED == lStatus)
            {
                *numElmts = 0U;
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("No 0x[%x] property is stored", propID));
            *numElmts = 0U;
        }
    }

    uiReturnStatus =  *numElmts ;
    CMDC_HEP_FN_EXIT(uiReturnStatus);

    return uiReturnStatus;
}

SYSTEM_STATUS HEP_ResponseInternalGetSingleObjCount(CMDC_HEP_Response_Data_t *pObjData, uint32_t* numElmts)
{
    CMDC_HEP_Response_Data_t    *pItearateData  = NULL;
    uint32_t                uiNumElem       = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_OK;

    pObjData = pObjData; /* MISRA */
    if(pObjData != NULL)
    {
        if(pObjData->isArr == (uint8_t)CMDC_HEP_RESPONSE_IS_ARR_VALID)
        {
            pItearateData = (CMDC_HEP_Response_Data_t *)pObjData->pNextArrElmt;
            uiNumElem = 0U;
            while(pItearateData)
            {
                pItearateData = pItearateData->pNextArrElmt;
                uiNumElem++;
            }

            *numElmts = uiNumElem;
        }
        else if(NULL != pObjData->pSingleObject)
        {
            *numElmts = 1U;
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_FAILED;
        }
    }
    else
    {
    /*MISRA*/
    }

    return lStatus;

}

SYSTEM_STATUS HEP_Response_Get_PropertyObject(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t property_id,
                                               uint32_t uiIndex, uint32_t *numElmts, CMDC_HEP_API_ObjectHandle_t *values)
{
    CMDC_HEP_Response_Data_t    *pObjData       = NULL;
    CMDC_HEP_Response_Data_t    *pItearateData  = NULL;
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_OK;
    uint32_t                uiPropertyGot   = 0U;
    SYSTEM_STATUS           returnStatus    = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("HEP_Response_Get_PropertyObject");

    pObjData = (CMDC_HEP_Response_Data_t *)object_handle;

    if(!pObjData)
    {
        CMDC_HEP_LOG_ERROR(("Object Data is NULL or it is the propert ID->%x\n", property_id));
        *numElmts = 0U;
        lStatus   = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(pObjData->propId == property_id)
        {
            returnStatus = HEP_ResponseGetObjHandles(uiIndex, numElmts, values, pObjData);
            CMDC_HEP_LOG_INFO(("The toatl of Obj handle s->%d", *numElmts));
        }

        if(CMDC_HEP_API_STATUS_FAILED == returnStatus)
        {
            for(pItearateData = pObjData->pSubLevelObj; pItearateData; pItearateData = pItearateData->pSubLevelObj)
            {
                if( (pItearateData->propId == property_id) || (pItearateData->actualObjId == property_id) )
                {
                    uiPropertyGot = 1U;
                    break;
                }
            }

            if(!(uiPropertyGot))
            {
                CMDC_HEP_LOG_ERROR(("Object habnndle is not available in heirarchy->%x", property_id));
                *numElmts       = 0U;
                lStatus         = CMDC_HEP_API_STATUS_FAILED;
            }
            else
            {
                returnStatus = HEP_ResponseGetObjHandles(uiIndex, numElmts, values, pItearateData);
                if(CMDC_HEP_API_STATUS_FAILED == returnStatus)
                {
                    *numElmts = 0U;
                    lStatus = CMDC_HEP_API_STATUS_FAILED;
                }
                CMDC_HEP_LOG_INFO(("The toatl of Obj handle s->%d\n ", *numElmts));
            }
        }
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS HEP_ResponseGetObjHandles(uint32_t uiStartIndex,
                                        uint32_t *numElmts,
                                        CMDC_HEP_API_ObjectHandle_t *values,
                                        CMDC_HEP_Response_Data_t *pObjData)
{
    CMDC_HEP_Response_Data_t *pObjRelative = NULL;
    uint32_t             loop_var      = 0U;
    uint32_t             uiLnumElems   = 0U;
    SYSTEM_STATUS        lStatus       = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("HEP_ResponseGetObjHandles");

    pObjData = pObjData; /* MISRA */
    if(pObjData != NULL)
    {
        if(pObjData->isArr == (uint8_t)CMDC_HEP_RESPONSE_IS_ARR_VALID)
        {
            pObjRelative = (CMDC_HEP_Response_Data_t *)pObjData->pNextArrElmt;

            for(loop_var = 0U; loop_var < uiStartIndex; loop_var++)
            {
                pObjRelative = pObjRelative->pNextArrElmt;
                if(!pObjRelative)
                {
                    break;
                }
            }

            if(pObjRelative)
            {
                for(uiLnumElems = 0U; ((uiLnumElems < *numElmts) && (pObjRelative)); uiLnumElems++)
                {
                    values[uiLnumElems] = (CMDC_HEP_API_ObjectHandle_t)pObjRelative;
                    pObjRelative = pObjRelative->pNextArrElmt;
                }
                *numElmts = uiLnumElems;
            }
            else
            {
                *numElmts = 0U;
                lStatus = CMDC_HEP_API_STATUS_FAILED;
                CMDC_HEP_LOG_ERROR(("Index exceeds num of elements present"));
            }
        }
        else
        {
            if(*numElmts > 1U)
            {
                CMDC_HEP_LOG_ERROR(("Caller is expecting more than on element, but object has only one element"));
            }

            if(pObjData->pSingleObject!= NULL)
            {
                *numElmts = 1U;
                values[0] = (CMDC_HEP_API_ObjectHandle_t)pObjData->pSingleObject;
            }
            else
            {
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
    }
    else
    {
    /*MISRA*/
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;

}

SYSTEM_STATUS HEP_Response_Get_Property(CMDC_HEP_API_ObjectHandle_t object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         void *values,
                                         HEP_CopyToClientValue propType)
{

    uint32_t                    uiLoopVar = 0U;
    uint32_t                    uiLoopVar1 = 0U;
    CMDC_HEP_Prop_Data_t            *pData = NULL;
    CMDC_HEP_Response_Data_t        *pObjData = NULL;
    SYSTEM_STATUS              lStatus = CMDC_HEP_API_STATUS_FAILED;
    HEP_COPYTOCLIENT           copyFn = HEP_CopyUndefined;
    HEP_HANDLECOPYCLIENTERROR  errorFn = HEP_DeleteUndefined;
    uint32_t                   *uiIndexArr = NULL;

    CMDC_HEP_FN_ENTRY("HEP_Response_Get_Property");

    values = values; /*Misra*/

    copyFn = HEP_GET_COPY_VAL_FN(propType);
    errorFn = HEP_GET_CLIENT_ERROR_FN(propType);

    pObjData = (CMDC_HEP_Response_Data_t *)object_handle;

    do
    {
        pData = HEP_ResponseGetPropertyDataNode(pObjData, property_id);
        if(pData == NULL)
        {
            CMDC_HEP_LOG_ERROR(("Data not found for property_id = %0x", property_id));
            *numElmts = 0U;
            break;
        }

/*
 * Check - if array out of bound i.e if index passed from which we need to copy
 * exceeds num of elemnts stored/returned from server.If so NOT_Ok returned and
 * reset numElmts to zero.
*/
        if(uiIndex < pData->usNumOfElem)
        {

/*
 * Check if index passed + numElmts to copy exceeds number of elements stored
 * If so copy elements from index upto num of elements stored.
*/
            if((uiIndex + (*numElmts)) > pData->usNumOfElem)
            {
                *numElmts = (pData->usNumOfElem) - uiIndex;
            }

            for( uiLoopVar=0; uiLoopVar<*numElmts; uiLoopVar++ )
            {
                uiLoopVar1 = uiLoopVar + uiIndex;
/*
 * pData->data in case of single element contains pointer to data
 * in buffer , where as in case of multiple elements contains pointer to array of pointers
 * to data in buffer. So Check if pData has single element
 * or multiple element
 */
                if(pData->usNumOfElem == 1)
                {
                    lStatus = copyFn(pData->usType, pData->data, values, uiLoopVar);
                }
                else
                {
/*
 * In case of multiple elements present in pData, pData->data is pointer to array of pointers
 * Casting pData->data to any pointer will work, here we are casting to (uint32_t *).
*/
                    uiIndexArr = (uint32_t *)pData->data;
                    lStatus = copyFn(pData->usType, (void *)*(uiIndexArr + uiLoopVar1), values, uiLoopVar);
                }

                if(lStatus != CMDC_HEP_API_STATUS_OK)
                {
                    break;
                }

            }

            /* If there was error in copying, we need to undo and return Error */
            if(lStatus != CMDC_HEP_API_STATUS_OK)
            {
                *numElmts = 0U;
                lStatus = CMDC_HEP_API_STATUS_FAILED;
/*
 * In case of system_string/system_locator failure we need to delete/destroy handles
 * created till now.Erro function will delete/destroy handles created till now.
 * Passing (uiLoopVar - 1) since uiLoopVar includes error case as well so removing that.
*/

                if(0U != uiLoopVar)
                {
                    errorFn((uiLoopVar - 1), values);
                }
                break;
            }

        }
/* uiIndex is greater than the number of elements present in response*/
/* So returning error and resetting In-out param : numElmts */
        else
        {
            *numElmts = 0U;
            break;
        }

        lStatus = CMDC_HEP_API_STATUS_OK;
    }while(0);


    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static CMDC_HEP_Prop_Data_t  *HEP_ResponseGetPropertyDataNode(CMDC_HEP_Response_Data_t *pObjData, uint32_t property_id)
{
    CMDC_HEP_Prop_Data_t *pDataNode     = NULL;
    uint32_t         uiPropetyIndex = 0U;

    CMDC_HEP_FN_ENTRY("HEP_ResponseGetPropertyDataNode");

    uiPropetyIndex = CMDC_HEP_API_GET_PROPERTY_ID(property_id);

    pObjData = pObjData; /* MISRA */
    if(pObjData->pPropList)
    {
        if(pObjData->pPropList->pPropBag)
        {
            if(uiPropetyIndex <= (uint32_t)pObjData->pPropList->iTotalElem)
            {
                if(((pObjData->pPropList->pPropBag[uiPropetyIndex].uiPropId == property_id)  && (pObjData->pPropList->pPropBag[uiPropetyIndex].usNumOfElem > 0U)))
                {
                    pDataNode = &pObjData->pPropList->pPropBag[uiPropetyIndex];
                }
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("Property bag is empty for property ID 0x[%x]", property_id));
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("Property list is empty for object = 0x[%x]", pObjData->propId));
    }

    CMDC_HEP_FN_EXIT(0);
    return pDataNode;
}


