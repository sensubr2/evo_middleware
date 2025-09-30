#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <parser_api.h>
#include <http_api.h>
#include <http_api_async.h>
#include <diag_log.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_request.h"
#include "cmdc_response.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb.h"
#include "cmdc_struct_pb_common_response.h"
#include "cmdc_response_property.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

static CMDC_Prop_Data_t * CMDC_ResponseGetPropertyIndex(CMDC_Response_Data_t *pObjData, uint32_t property_id);
static uint32_t CMDC_ResponseInternalObjCount(CMDC_Response_Data_t *pObjData, uint32_t propID, uint32_t *numElmts);
SYSTEM_STATUS CMDC_ResponseGetObjHandles(uint32_t uiStartIndex, uint32_t *numElmts,CMDC_API_Object_Handle* values, CMDC_Response_Data_t    *pObjData);
SYSTEM_STATUS CMDC_ResponseInternalSingleObjCount(CMDC_Response_Data_t *pObjData, uint32_t* numElmts);

typedef SYSTEM_STATUS (*CMDC_COPYTOCLIENT)(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);

SYSTEM_STATUS CMDC_CopyUndefined(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopyBoolean(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopyString(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopySysloc(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopySyslang(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopyInt(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopyInt64(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);
SYSTEM_STATUS CMDC_CopySysTime(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar);

CMDC_COPYTOCLIENT gCmdcCopyValfns[CMDC_TYPE_LAST] = {
    CMDC_CopyUndefined,
    CMDC_CopyBoolean,
    CMDC_CopyString,
    CMDC_CopySysloc,
    CMDC_CopySyslang,
    CMDC_CopyInt,
    CMDC_CopyInt64,
    CMDC_CopySysTime
};

typedef void (*CMDC_HANDLECOPYCLIENTERROR)(uint32_t numOfValues,
                                            void *values);

void CMDC_DeleteUndefined(uint32_t numOfValues, void *values);
void CMDC_DeleteString(uint32_t numOfValues, void *values);
void CMDC_DestroySysloc(uint32_t numOfValues, void *values);

CMDC_HANDLECOPYCLIENTERROR gCmdcCopyClientError[CMDC_TYPE_LAST] = {
    CMDC_DeleteUndefined,
    CMDC_DeleteUndefined,
    CMDC_DeleteString,
    CMDC_DestroySysloc,
    CMDC_DeleteUndefined,
    CMDC_DeleteUndefined,
    CMDC_DeleteUndefined,
    CMDC_DeleteUndefined
};

#define CMDC_GET_COPY_VAL_FN(TYPE)      (gCmdcCopyValfns[(TYPE)])
#define CMDC_GET_CLIENT_ERROR_FN(TYPE)  (gCmdcCopyClientError[(TYPE)])

SYSTEM_STATUS CMDC_CopyBoolean(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    CMDC_FN_ENTRY("CMDC_CopyBoolean");

    *((CMDC_API_Boolean_Type_t *)(((CMDC_API_Boolean_Type_t *)to) + uiLoopVar)) = *((CMDC_API_Boolean_Type_t *)(from));
       
    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_CopyString(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    SYSTEMSTRING_Handle     *pStringHandle     = NULL;
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("CMDC_CopyString");
    pStringHandle = (SYSTEMSTRING_Handle *)from;
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(*pStringHandle, ((SYSTEMSTRING_Handle *)(((SYSTEMSTRING_Handle *)to) + uiLoopVar))))
    {
        lStatus = CMDC_API_STATUS_FAILED;
        *((SYSTEMSTRING_Handle *)(((SYSTEMSTRING_Handle *)to) + uiLoopVar)) = SYSTEMSTRING_NULL_HANDLE;
        CMDC_LOG_ERROR(("SYSTEMSTRING_Clone failed"));
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_CopySysloc(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    SYSTEMLOCATOR_Handle *pLocatorHandle = NULL;
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("CMDC_CopySysloc");
    pLocatorHandle = (SYSTEMLOCATOR_Handle *)from;

    if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(*pLocatorHandle, ((SYSTEMLOCATOR_Handle *)(((SYSTEMLOCATOR_Handle *)to) + uiLoopVar))))
    {
        lStatus = CMDC_API_STATUS_FAILED;
        *((SYSTEMLOCATOR_Handle *)(((SYSTEMLOCATOR_Handle *)to) + uiLoopVar)) = SYSTEMLOCATOR_NULL_HANDLE;
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_Clone failed"));
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_CopySyslang(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    CMDC_FN_ENTRY("CMDC_CopySyslang");
    *((SYSTEMLANG_ISO639 *)(((SYSTEMLANG_ISO639 *)to) + uiLoopVar)) = *((SYSTEMLANG_ISO639 *)(from));
    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_CopyInt(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    CMDC_FN_ENTRY("CMDC_CopyInt");

    if(CMDC_PARAM_DATATYPE_INT == uiStorageType)
    {
        *((uint32_t *)(((uint32_t *)to) + uiLoopVar)) = (uint32_t)(*((uint32_t *)from));
    }
    else if(CMDC_PARAM_DATATYPE_INT64 == uiStorageType)
    {
        *((uint32_t *)(((uint32_t *)to) + uiLoopVar)) = (uint32_t)(*((xuint64_t *)from));
    }
    else
    {
        CMDC_LOG_ERROR(("datatype not handled uiStorageType = %d", uiStorageType));
    }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
    }

SYSTEM_STATUS CMDC_CopyInt64(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    CMDC_FN_ENTRY("CMDC_CopyInt64");
    *((xuint64_t *)(((xuint64_t *)to) + uiLoopVar)) = *((xuint64_t *)(from));
    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_CopySysTime(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    xuint64_t     temp_timedate = 0U;
    CMDC_FN_ENTRY("CMDC_CopySysTime");
    temp_timedate = (*(xuint64_t *)from) + 500U;
/* Converting miliseconds to seconds */
    temp_timedate = temp_timedate/1000U;
/* Down-casting from 64 to 32 bit */
    *((SYSTEMTIME_TIMEDATE *)(((SYSTEMTIME_TIMEDATE *)to) + uiLoopVar)) = (SYSTEMTIME_TIMEDATE)(temp_timedate);
    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_CopyUndefined(uint16_t uiStorageType, const void *from, void *to, uint32_t uiLoopVar)
{
    CMDC_FN_ENTRY("CMDC_CopyUndefined");
    CMDC_FN_EXIT(CMDC_API_STATUS_FAILED);
    return CMDC_API_STATUS_FAILED;
}

void CMDC_DeleteUndefined(uint32_t numOfValues, void *values)
{
    CMDC_FN_ENTRY("CMDC_DeleteUndefined");
    CMDC_FN_EXIT(0);
}

void CMDC_DeleteString(uint32_t numOfValues, void *values)
{
    uint32_t uiIndex = 0U;
    CMDC_FN_ENTRY("CMDC_DeleteString");
    for(uiIndex = 0U;uiIndex <= numOfValues;uiIndex++)
    {
        SYSTEMSTRING_Destroy(((SYSTEMSTRING_Handle *)values)[uiIndex]);
        ((SYSTEMSTRING_Handle *)values)[uiIndex] = SYSTEMSTRING_NULL_HANDLE;
    }
    CMDC_FN_EXIT(0);
}

void CMDC_DestroySysloc(uint32_t numOfValues, void *values)
{
    uint32_t uiIndex = 0U;
    CMDC_FN_ENTRY("CMDC_DestroySysloc");
    for(uiIndex = 0U;uiIndex <= numOfValues;uiIndex++)
    {
        SYSTEMLOCATOR_Delete(((SYSTEMLOCATOR_Handle *)values)[uiIndex]);
        ((SYSTEMLOCATOR_Handle *)values)[uiIndex] = SYSTEMLOCATOR_NULL_HANDLE;
    }
    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS Cmdc_Response_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t *numElmts)
{
    CMDC_Response_Data_t    *pObjData       = NULL;
    uint32_t                uiPropID        = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_Response_Get_PropertyCount");

    pObjData = (CMDC_Response_Data_t *)object_handle;

    *numElmts = 0U;
    do
    {
        if(!pObjData)
        {
            CMDC_LOG_ERROR(("Object Data is NULL\n"));
            lStatus   = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }
/* We need to give the values out of 10 bits - or we have to loose perforamnce */

        uiPropID = CMDC_API_GET_PROPERTY_ID(propID);
        if( !(pObjData->pPropList) &&
            !(pObjData->pNextObj) &&
            (pObjData->isArr != CMDC_RESPONSE_IS_ARR_VALID) )
        {
            CMDC_LOG_INFO((" no proplist and Next Object - NULL\n"));
            lStatus = CMDC_API_STATUS_FAILED;
            break;
        }

        if(pObjData->pPropList)
        {
            if(((uint32_t)pObjData->pPropList->iTotalElem >= uiPropID) && (pObjData->pPropList->pPropBag))
            {
                if((uint32_t)pObjData->pPropList->pPropBag[uiPropID].uiPropId == propID)
                {
                    *numElmts = pObjData->pPropList->pPropBag[uiPropID].usNumOfElem;
                }
                else
                {
                    CMDC_LOG_INFO(("property %d not found in the object, pObjData->pPropList->pPropBag[uiPropID].uiPropId = %0x", uiPropID, pObjData->pPropList->pPropBag[uiPropID].uiPropId));
                }
            }
        }

        if(!(*numElmts))
        {
            CMDC_ResponseInternalObjCount(pObjData, propID, numElmts);
        }

     }while(0);


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static uint32_t CMDC_ResponseInternalObjCount(CMDC_Response_Data_t *pObjData, uint32_t propID, uint32_t *numElmts)
{
    CMDC_Response_Data_t    *pItearateData  = NULL;
    uint32_t                uiPropertyGot   = 0U;
    uint32_t                uiReturnStatus  = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_ResponseInternalObjCount");

    if(pObjData->propId == propID)
    {
        /*Direct match*/
        lStatus = CMDC_ResponseInternalSingleObjCount(pObjData, numElmts);
    }

    if(CMDC_API_STATUS_FAILED == lStatus)
    {
        /*need to travese to get the object*/
        for(pItearateData = pObjData->pNextObj; (pItearateData != NULL);
                                    pItearateData = pItearateData->pNextObj)
        {
            if( (pItearateData->propId == propID) || (pItearateData->actualObjId == propID) )
            {
                uiPropertyGot = 1U;
                break;
            }
        }
        if(uiPropertyGot)
        {
            lStatus = CMDC_ResponseInternalSingleObjCount(pItearateData, numElmts);
            if(CMDC_API_STATUS_FAILED == lStatus)
            {
                *numElmts = 0U;
            }
        }
        else
        {
            CMDC_LOG_ERROR(("object property->%x not found", propID));
            *numElmts = 0U;
        }
    }

    uiReturnStatus =  *numElmts ;
    CMDC_FN_EXIT(uiReturnStatus);

    return uiReturnStatus;
}

SYSTEM_STATUS CMDC_ResponseInternalSingleObjCount(CMDC_Response_Data_t *pObjData, uint32_t* numElmts)
{
    CMDC_Response_Data_t    *pItearateData  = NULL;
    uint32_t                uiNumElem       = 0U;
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("CMDC_ResponseInternalSingleObjCount");

    pObjData = pObjData; /* MISRA */
    if(pObjData != NULL)
    {
        if(pObjData->isArr == (uint8_t)CMDC_RESPONSE_IS_ARR_VALID)
        {
            pItearateData = (CMDC_Response_Data_t *)pObjData->pNextArrElmt;
            uiNumElem = 0U;
            while(pItearateData)
            {
                pItearateData = pItearateData->pNextArrElmt;
                uiNumElem++;
            }

            *numElmts = uiNumElem;
        }
        else if(NULL != pObjData->pChildObjList)
        {
            *numElmts = 1U;
        }
        else
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
    /*MISRA*/
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;

}

SYSTEM_STATUS Cmdc_Response_Get_PropertyObject(CMDC_API_Object_Handle object_handle, uint32_t property_id,
                                               uint32_t uiIndex, uint32_t *numElmts, CMDC_API_Object_Handle *values)
{
    CMDC_Response_Data_t    *pObjData       = NULL;
    CMDC_Response_Data_t    *pItearateData  = NULL;
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_OK;
    uint32_t                uiPropertyGot   = 0U;
    SYSTEM_STATUS           returnStatus    = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_Response_Get_PropertyObject");

    pObjData = (CMDC_Response_Data_t *)object_handle;

    do
    {
        if(!pObjData)
        {
            CMDC_LOG_ERROR(("Object Data is NULL or it is the propert ID->%x", property_id));
            *numElmts = 0U;
            lStatus   = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(pObjData->propId == property_id)
        {
            returnStatus = CMDC_ResponseGetObjHandles(uiIndex, numElmts, values, pObjData);
        }

        if(CMDC_API_STATUS_FAILED == returnStatus)
        {
            for(pItearateData = pObjData->pNextObj; pItearateData; pItearateData = pItearateData->pNextObj)
            {
                if( (pItearateData->propId == property_id) || (pItearateData->actualObjId == property_id) )
                {
                    uiPropertyGot = 1U;
                    break;
                }
            }
            if(!(uiPropertyGot))
            {
                CMDC_LOG_INFO(("Object handle is not available in heirarchy->%x", property_id));
                *numElmts       = 0U;
                lStatus         = CMDC_API_STATUS_FAILED;
                break;
            }
            else
            {
                returnStatus = CMDC_ResponseGetObjHandles(uiIndex, numElmts, values, pItearateData);
                if(CMDC_API_STATUS_FAILED == returnStatus)
                {
                    *numElmts = 0U;
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs(CMDC_API_Object_Handle parentObjHandle,
                                                        uint32_t dynamicKeyPropId,
                                                        uint32_t dynamicValuePropId,
                                                        uint32_t *numOfDynamicKVPair,
                                                        uint32_t indx,
                                                        SYSTEMLOCATOR_Handle *keyList,
                                                        CMDC_API_Object_Handle *valList )
{
    uint32_t uiNumKeys = 0U;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs");

    /* All parameters would have already been validated */

    /* First retrieve the keys and see how many are there */
    lStatus = Cmdc_Response_Get_Property(parentObjHandle,
                                         dynamicKeyPropId,
                                         indx,
                                         numOfDynamicKVPair,
                                         keyList,
                                         CMDC_TYPE_SYSLOC);

    if(CMDC_API_STATUS_OK == lStatus)
    {
        uiNumKeys = *numOfDynamicKVPair;

        /* Once we have the keys, retrieve the object handles for the "values" */
        lStatus = Cmdc_Response_Get_DynamicPropertyObjects(parentObjHandle,
                                                           dynamicValuePropId,
                                                           indx,
                                                           numOfDynamicKVPair,
                                                           valList);

        /* Check if the number of keys and te number of dynObjs ret are same */
        /* If not, throw error */
        if( (lStatus != CMDC_API_STATUS_OK) && (uiNumKeys != *numOfDynamicKVPair) )
        {
            CMDC_LOG_INFO(("Cmdc_Response_Get_DynamicPropertyObjects FAILED"));
        }
    }
    else
    {
        CMDC_LOG_INFO(("Cmdc_Response_Create_PropertyLocator FAILED"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}



SYSTEM_STATUS Cmdc_Response_Get_DynamicPropertyObjects(CMDC_API_Object_Handle parentObjectHandle,
                                                       uint32_t dynamicValuePropId,
                                                       uint32_t uiIndx,
                                                       uint32_t *numElmts,
                                                       CMDC_API_Object_Handle *values)

{
    CMDC_Response_Data_t    *pObjData = NULL;
    CMDC_Response_Data_t    *pTemp  = NULL;
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    uint32_t                numObjectsGot   = 0U;

    CMDC_FN_ENTRY("Cmdc_Response_Get_DynamicPropertyObject");

    pObjData = (CMDC_Response_Data_t *)parentObjectHandle;


    /* Iterate over each object checking if it matches the propId */
    for( ( pTemp = pObjData->pNextObj );
         ( pTemp != NULL ) ;
         ( pTemp = pTemp->pNextObj ) )
    {

        if( numObjectsGot == *numElmts )
        {
            break;
        }

        /* Check if propId matches */
        if( (pTemp->propId == dynamicValuePropId) ||
            (pTemp->actualObjId == dynamicValuePropId) )
        {
            /* index points to the number of matching objects to skip */
            if(uiIndx > 0U)
            {
                --uiIndx;

            }
            else
            {
                values[numObjectsGot] = (CMDC_API_Object_Handle)pTemp;
                ++numObjectsGot;
            }

        }

    }

    *numElmts = numObjectsGot;

    if( 0U == numObjectsGot )
    {
        CMDC_LOG_ERROR(("Object 0x%x not present ", dynamicValuePropId));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        CMDC_LOG_INFO(("the total number of dynamic Obj handles ->%u", *numElmts));
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}



SYSTEM_STATUS CMDC_ResponseGetObjHandles(uint32_t uiStartIndex,
                                                   uint32_t *numElmts,
                                                   CMDC_API_Object_Handle *values,
                                                   CMDC_Response_Data_t *pObjData)
{
    CMDC_Response_Data_t *pObjRelative = NULL;
    uint32_t             loop_var      = 0U;
    uint32_t             uiLnumElems   = 0U;
    SYSTEM_STATUS        lStatus       = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_ResponseGetObjHandles");

    pObjData = pObjData; /* MISRA */
    if(pObjData != NULL)
    {
        if(pObjData->isArr == (uint8_t)CMDC_RESPONSE_IS_ARR_VALID)
        {
            pObjRelative = (CMDC_Response_Data_t *)pObjData->pNextArrElmt;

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
                    values[uiLnumElems] = (CMDC_API_Object_Handle)pObjRelative;
                    pObjRelative = pObjRelative->pNextArrElmt;
                }
                *numElmts = uiLnumElems;
            }
            else
            {
                *numElmts = 0U;
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("Index exceeds num of elements present"));
            }
        }
        else
        {
            if(*numElmts > 1U)
            {
                CMDC_LOG_ERROR(("Caller is expecting more than on element, but object has only one element"));
            }

            if(pObjData->pChildObjList != NULL)
            {
                *numElmts = 1U;
                values[0] = (CMDC_API_Object_Handle)pObjData->pChildObjList;
            }
            else
            {
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }
    else
    {
    /*MISRA*/
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;

}

SYSTEM_STATUS Cmdc_Response_Get_Property(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         void *values,
                                         Cmdc_CopyToClientValue propType)
{

    uint32_t                    uiLoopVar = 0U;
    uint32_t                    uiLoopVar1 = 0U;
    CMDC_Prop_Data_t            *pData = NULL;
    CMDC_Response_Data_t        *pObjData = NULL;
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    CMDC_COPYTOCLIENT           copyFn = CMDC_CopyUndefined;
    CMDC_HANDLECOPYCLIENTERROR  errorFn = CMDC_DeleteUndefined;
    uint32_t                    *uiIndexArr = NULL;

    CMDC_FN_ENTRY("Cmdc_Response_Get_Property");

    values = values; /*Misra*/

    copyFn = CMDC_GET_COPY_VAL_FN(propType);
    errorFn = CMDC_GET_CLIENT_ERROR_FN(propType);

    pObjData = (CMDC_Response_Data_t *)object_handle;

    do
    {
        pData = CMDC_ResponseGetPropertyIndex(pObjData, property_id);
        if(pData == NULL)
        {
            CMDC_LOG_WARN(("data not found for object Id = %u property_id = %u",  CMDC_API_GET_OBJECT_ID(property_id), CMDC_API_GET_PROPERTY_ID(property_id)));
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

                if(lStatus != CMDC_API_STATUS_OK)
                {
                    break;
                }

            }

            /* If there was error in copying, we need to undo and return Error */
            if(lStatus != CMDC_API_STATUS_OK)
            {
                *numElmts = 0U;
                lStatus = CMDC_API_STATUS_FAILED;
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


        lStatus = CMDC_API_STATUS_OK;
    }while(0);


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static CMDC_Prop_Data_t* CMDC_ResponseGetPropertyIndex(CMDC_Response_Data_t *pObjData, uint32_t property_id)
{
    CMDC_Prop_Data_t *pDataNode     = NULL;
    uint32_t         uiPropetyIndex = 0U;

    CMDC_FN_ENTRY("CMDC_ResponseGetPropertyIndex");

    uiPropetyIndex = CMDC_API_GET_PROPERTY_ID(property_id);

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
            CMDC_LOG_ERROR(("pObjData->pPropList->pPropBag == NULL "));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("pObjData->pPropList == NULL "));
    }

    CMDC_FN_EXIT(0);
    return pDataNode;
}

#ifdef CMDC_DVB_EVENT_ID_HACK
uint16_t HackCmdc_GetEventIDForLTV(CMDC_Response_Data_t *pObjData)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    uint32_t source = 0;
    SYSTEMLOCATOR_Handle sysLocHandle = SYSTEMLOCATOR_NULL_HANDLE;
    uint16_t onid = 0, tsid = 0, sid = 0, evtid = 0;
    uint8_t     lTempLocStr[CMDC_MAX_SYSLOC_STRING_SIZE] = "";
    SYSTEMLOCATOR_Protocol lLocatorProtocol;

    CMDC_FN_ENTRY("HackCmdc_GetEventIDForLTV");

    do
    {
        if(NULL == pObjData)
        {
            CMDC_LOG_ERROR(("NULL == pObjData"));
            break;
        }

        /* First see if the source is LTV or not */
        if(CMDC_API_STATUS_OK != Cmdc_Response_Get_Property((CMDC_API_Object_Handle)pObjData,
                                                             CMDC_API_PROPERTY_CONTENT_I_SOURCE,
                                                             0,
                                                             &numElmts,
                                                             &source,
                                                             CMDC_TYPE_INT))
        {
            CMDC_LOG_ERROR(("Cmdc_Response_Get_Property::type-int failed"));
            break;
        }


        if(CMDC_API_PB_CONTENT_SOURCE_LTV != source)
        {
            CMDC_LOG_ERROR(("CMDC_API_PB_CONTENT_SOURCE_LTV != source"));
            break;
        }

        numElmts = 1;

        if(CMDC_API_STATUS_OK != Cmdc_Response_Get_Property((CMDC_API_Object_Handle)pObjData,
                                                             CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
                                                             0,
                                                             &numElmts,
                                                             &sysLocHandle,
                                                             CMDC_TYPE_SYSLOC))
        {
            CMDC_LOG_ERROR(("Cmdc_Response_Create_PropertyLocator FAIELD"));
            break;
        }

        if(sysLocHandle == SYSTEMLOCATOR_NULL_HANDLE)
        {
            CMDC_LOG_ERROR(("sysLocHandle is invalid"));
            break;
        }

        if(SYSTEMLOCATOR_GetProtocol(sysLocHandle, &lLocatorProtocol) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetProtocol failed"));
            break;
        }

        if(lLocatorProtocol != SYSTEMLOCATOR_PROTOCOL_GENERIC_ID)
        {
            CMDC_LOG_ERROR(("protocol is not SYSTEMLOCATOR_PROTOCOL_GENERIC_ID"));
            break;
        }

        if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                           SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                           CMDC_MAX_SYSLOC_STRING_SIZE,
                                           lTempLocStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
            break;
        }

        if(!strcmp((char *)lTempLocStr, ""))
        {
            CMDC_LOG_ERROR(("Property string is empty"));
            break;
        }

        /* Now we have the string, extract the event ID out */
        /* Expecting server to return dvb quad in decimal format */
        if( CMDC_API_STATUS_OK != Cmdc_GetDvbQuadrupletFromStringDec(lTempLocStr,
                                                                      &onid,
                                                                      &tsid,
                                                                      &sid,
                                                                      &evtid) )
        {
            evtid = 0;
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(sysLocHandle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        /* Destroy the locator that was used */
         SYSTEMLOCATOR_Delete(sysLocHandle);
    }

    CMDC_FN_EXIT(lStatus);
    return evtid;
}
#endif /* CMDC_DVB_EVENT_ID_HACK */

