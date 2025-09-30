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

#include <memman_api.h>
#include <systemutil_common.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <systemutil_hash.h>
#include <string.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_idman_internal.h"


#define ARRAY_INDX_TO_PROP_COLLECTION_HNDL(x) ((x) + CMDC_PROPERTY_COLLECTION_OFFSET)
#define PROP_COLLECTION_HNDL_TO_ARRAY_INDX(x) ((x) - CMDC_PROPERTY_COLLECTION_OFFSET)


extern SYSTEMUTIL_THR_Mutex_t tIdmPcmMutex;
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


static CMDC_PCM_PropCollection_t gPCMList[CMDC_PCM_MAX_COLLECTIONS];
static unsigned char gPcmMasterBitMap[CMDC_PCM_BITMAP_SIZE];


static SYSTEM_STATUS PCM_DestroyPropertyCollection(CMDC_API_PropertyCollection_Handle tPropCollectionHandle);
static void PCM_MarkObj(CMDC_IDMAN_SchemaObj_t *pObj,uint32_t uiNumPropId,const uint32_t *pPropIDList,uint32_t uiIndx);
static SYSTEM_STATUS PCM_MarkProperty(CMDC_IDMAN_ObjProperty_t *pProp,uint32_t uiNumPropId,const uint32_t *pPropIDList,uint32_t uiIndx);
static CMDC_API_Boolean_Type_t PCM_IsPropChild(uint32_t objId,
                                               uint32_t propId);



void PCM_SetBit(uint8_t *ptr, uint32_t indx)
{
    uint32_t temp = CMDC_PCM_MAX_BIT_LIMIT;

    if(indx <= temp)
    {
        ptr[indx/8U] |= (uint8_t)( (uint8_t)128U >> (indx%8U) );
    }

}


void PCM_ClrBit(uint8_t *ptr, uint32_t indx)
{
    uint32_t temp = CMDC_PCM_MAX_BIT_LIMIT;

    if(indx <= temp)
    {
       ptr[indx/8U] &= (uint8_t)(~(uint8_t)( (uint8_t)128U >> (indx%8U) ));
    }
}


char PCM_GetBit(const uint8_t *ptr, uint32_t indx)
{
    char retVal = 0;

    if(indx <= CMDC_PCM_MAX_BIT_LIMIT)
    {
        if(  (uint8_t)(ptr[indx/8U]) & (uint8_t)( (uint8_t)128U >>(indx%8U) )  )
        {
            retVal = 1;
        }
    }
    return (retVal);
}



/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Create a collection of properties. Each property in this collection can be
 *   specified by providing the ID (CMDC_API_Property_Identifier_t) or by providing
 *   the string for this property in this schema.
 * 2) If the propertyID belongs to an Object, PCM will expand the list of property IDs within the object.
 * 3) For a propCollectionHandle, PCM will maintain the list of property IDs for all the properties + object's properties
 * 4) This could be used to configure per client.
 *
 *
 * @param[in]
 * tClientHandle - Client's Handle registered with CMDC
 * uiNumPropId - Number of Properties in the propIDList
 * pPropIDList - List of property IDs required in the response.
 *         - This list will contain the list of known and unknown (to CMDC-C) property IDs of the object(s).
 *
 * @param[out]
 * pPropCollectionHandle - Handle which has the collection of  propIDList
 * PCM will return a valid handle even if one property is found in the a) CMDC schema b) pre-defined property_set (group); But return an error.
 *
 *
 * @retval CMDC_API_STATUS_OK -    if mapping of (atleast one of the properties in) pPropCollectionHandle  to CMDC Property Set is successful.
 * @retval CMDC_API_STATUS_FAILED - if none of the properties in pPropCollectionHandle is mapped to CMDC Property Set. */

SYSTEM_STATUS CMDC_PCM_CreatePropertyCollection(CMDC_API_Client_Handle tClientHandle,
                                                uint32_t uiNumPropId,
                                                const uint32_t *pPropIDList,
                                                CMDC_API_PropertyCollection_Handle *pPropCollectionHandle)
{


    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_PCM_PropCollection_t *pPrpCln = NULL;
    CMDC_IDMAN_SchemaObj_t *pObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pProp = NULL;
    CMDC_IDMAN_SchemaElement_t pSchemaElement;
    uint32_t i = 0U;


    CMDC_FN_ENTRY("CMDC_PCM_CreatePropertyCollection");

    *pPropCollectionHandle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        do
        {
            memset(&pSchemaElement,0,(size_t)sizeof(CMDC_IDMAN_SchemaElement_t));

            for(i=0U; i<(uint32_t)CMDC_PCM_MAX_COLLECTIONS; i++)
            {
                if( gPCMList[i].tClntHdl==0U )
                {
                    if ( PCM_GetBit(gPcmMasterBitMap, i)==0 )
                    {
                        pPrpCln = &gPCMList[i];
                        break;
                    }
                }

            }

            /* No free slot available */
            if(NULL==pPrpCln)
            {
                CMDC_LOG_ERROR(("No free property collection session/handle found"));
                break;
            }

            pPrpCln->uiNumProps = uiNumPropId;
            pPrpCln->uBitMapIndx = i;
            pPrpCln->tClntHdl = tClientHandle;


            /* Now update this bit in the prop collection bit mask for */
            /* all ID's */
            IDM_ClearPCBits(pPrpCln->uBitMapIndx);

            /* For the prop Ids given, set the bits */
            uiStatus = CMDC_API_STATUS_OK;

            for(i=0U; i<uiNumPropId; i++)
            {
                if(CMDC_API_STATUS_OK != IDM_GetInfoById(pPropIDList[i], &pSchemaElement) )
                {
                    uiStatus = CMDC_API_STATUS_FAILED;
                    CMDC_LOG_ERROR((" CMDC_API_STATUS_OK != IDM_GetInfoById \n"));
                    break;
                }

                if(CMDC_IDM_ELEMENT_TYPE_OBJECT == pSchemaElement.uiType)
                {
                    pObj = (CMDC_IDMAN_SchemaObj_t *)(pSchemaElement.pElement);

                    PCM_MarkObj(pObj,uiNumPropId,pPropIDList,pPrpCln->uBitMapIndx);
                }
                else if(CMDC_IDM_ELEMENT_TYPE_PROPERTY == pSchemaElement.uiType)
                {

                    pProp = (CMDC_IDMAN_ObjProperty_t *)(pSchemaElement.pElement);

                    (void)PCM_MarkProperty(pProp,uiNumPropId, pPropIDList, pPrpCln->uBitMapIndx);

                }
                else    /* This should not happen */
                {
                    uiStatus = CMDC_API_STATUS_FAILED;
                    break;
                }

            }

            /* There was an error above */
            if(uiStatus == CMDC_API_STATUS_FAILED)
            {
                memset(pPrpCln,0,sizeof(CMDC_PCM_PropCollection_t));
                break;
            }

            /* Update the master copy to indicate that a particular bit */
            /* is reserved for a prop collection */
            /* We do this only if everything at the top went right */
            PCM_SetBit(gPcmMasterBitMap, pPrpCln->uBitMapIndx);

            *pPropCollectionHandle = ARRAY_INDX_TO_PROP_COLLECTION_HNDL(pPrpCln->uBitMapIndx);

        }while(0);


        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}


static CMDC_API_Boolean_Type_t PCM_IsPropChild(uint32_t objId,
                                               uint32_t propId)
{
    CMDC_API_Boolean_Type_t bRet = CMDC_API_BOOLEAN_FALSE;

    CMDC_FN_ENTRY("PCM_IsPropChild");

    /* same property being compared */
    if(objId == propId)
    {
        bRet = CMDC_API_BOOLEAN_FALSE;
    }
    else if( CMDC_API_GET_OBJECT_ID(propId) == CMDC_API_GET_OBJECT_ID(objId) )
    {
        bRet = CMDC_API_BOOLEAN_TRUE;
    }
    else
    {
        /* MISRA */
    }

    CMDC_FN_EXITB(bRet);

    return bRet;
}



static void PCM_MarkObj(CMDC_IDMAN_SchemaObj_t *pObj,
                 uint32_t uiNumPropId,
                 const uint32_t *pPropIDList,
                 uint32_t uiIndx)
{

    uint32_t i = 0U;
    CMDC_API_Boolean_Type_t uiMarkAll = CMDC_API_BOOLEAN_TRUE;

    CMDC_FN_ENTRY("PCM_MarkObj");

    /* Mark the Object */
    PCM_SetBit( pObj->aPCBitMap,uiIndx);

/* Do we need to mark all the properties */
/* IMPORTANT : If there is even a single propId in the propCollection that is a property of this */
/* Object, then we dont need to mark all */
    for(i=0U; i<uiNumPropId; i++)
    {
        /* There is a prop in the prop collection that is explicitly being marked */
        /* So should not mark all the properties */
        if(CMDC_API_BOOLEAN_TRUE == PCM_IsPropChild(pObj->uiObjId,pPropIDList[i]))
        {
            uiMarkAll = CMDC_API_BOOLEAN_FALSE;
            break;
        }

    }


    if(uiMarkAll == CMDC_API_BOOLEAN_TRUE)
    {
        /* For all individual properties in the object, mark them */
        for(i=0U; i<pObj->uiNumProps; i++)
        {
            CMDC_IDMAN_ObjProperty_t * pProp = (CMDC_IDMAN_ObjProperty_t * )(&(pObj->pPropertyList[i]));

            (void)PCM_MarkProperty(pProp,uiNumPropId, pPropIDList,uiIndx);

        }

    }

    CMDC_FN_EXIT(0);

}

static SYSTEM_STATUS PCM_MarkProperty(CMDC_IDMAN_ObjProperty_t *pProp,
                               uint32_t uiNumPropId,
                               const uint32_t *pPropIDList,
                               uint32_t uiIndx)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaObj_t  *pObj = NULL;
    CMDC_IDMAN_SchemaElement_t pSchemaElement = {0U};
    char                       isObjMarked = 0;

    CMDC_FN_ENTRY("PCM_MarkProperty");

    do
    {
/* Mark the property first */
        PCM_SetBit(pProp->aPCBitMap,uiIndx);



/* Mark the parent object that contains this property */
        if(CMDC_API_STATUS_OK != IDM_GetInfoById(CMDC_API_CREATE_ID(CMDC_API_GET_OBJECT_ID(pProp->uiPropId),CMDC_IDM_INVALID_PROP_ID), &pSchemaElement) )
        {
            uiStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR((" CMDC_API_STATUS_OK != IDM_GetInfoById \n"));
            break;
        }

        pObj = (CMDC_IDMAN_SchemaObj_t *)(pSchemaElement.pElement);
        PCM_SetBit(pObj->aPCBitMap, uiIndx);


/* Check if the given Proprty itself is an Object */
/* Earlier if a property was an object, we used to trace that object based on the name */
/* This involved another getByName query. Instead of that, we are now using the actualId */
/* to get to the actual object */

        /* If the actualId is valid, then its an object, else its a simple prop */
        if( pProp->uiActualId == CMDC_IDM_INVALID_PROP_ID )
        {
            /* The  prop is not an object */
            uiStatus = CMDC_API_STATUS_OK;
            break;
        }

        /* Get the actual object to which this property points to */
        if(CMDC_API_STATUS_OK != IDM_GetInfoById(pProp->uiActualId, &pSchemaElement))
        {
            CMDC_LOG_ERROR((" CMDC_API_STATUS_OK != IDM_GetInfoById \n"));
            /* Break out as there is an error with status as not failed */
            break;
        }

        pObj = (CMDC_IDMAN_SchemaObj_t *)(pSchemaElement.pElement);

/* If we reach here, then the property is an object */
/* pObj would be pointing to the object representation of this property in the schema */
/* Check if object is marked already , if not mark the object */

        isObjMarked = PCM_GetBit(pObj->aPCBitMap, uiIndx);
        if(0 == isObjMarked)
        {
            PCM_MarkObj(pObj, uiNumPropId, pPropIDList, uiIndx);
        }

        uiStatus = CMDC_API_STATUS_OK;


    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}


/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) This is invoked - when CMDC_PCM_CreatePropertyCollection() is called.
 * 2) This API would find the best possible pset_id for the list of properties given in the request (input)
 * 3) For a propCollectionHandle, PCM will find out all the requested properties are mapped to one available pset_id or not.
 *   If not mapped, PCM will return an appropriate error.
 *
 *
 * @param[in]
 * tPropCollectionHandle - Handle which has the collection of  propIDList
 *
 * @param[out]
 * pPsetId - pset_id mapped to the list of the properties in the propCollectionHandle
 *
 *
 * @retval CMDC_API_STATUS_OK       sucess
 * @retval CMDC_API_STATUS_FAILED   failure         */


SYSTEM_STATUS CMDC_PCM_FindPsetStr(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                   uint8_t **pPsetStr,
                                   CMDC_API_Retrieval_Type_t retType)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_PropertyCollection_Handle lPropCollectionHdl = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    CMDC_FN_ENTRY("CMDC_PCM_FindPsetStr");

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {
        if((CMDC_PCM_MAX_COLLECTIONS >= tPropCollectionHandle) &&
           (CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE != tPropCollectionHandle))
        {
            lPropCollectionHdl = PROP_COLLECTION_HNDL_TO_ARRAY_INDX(tPropCollectionHandle);

            if(CMDC_API_STATUS_OK == IDM_FindPsetStr(gPCMList[lPropCollectionHdl].uBitMapIndx, pPsetStr, retType))
            {
                uiStatus = CMDC_API_STATUS_OK;
            }
        }

        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock()"));
        }
    }

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * This API finds out the given property belongs to the given propCollectionHandle
 *
 *
 * @param[in]
 * tPropCollectionHandle - Handle which has the collection of  propIDList
 * uiPropId - CMDC Property ID
 *
 * @param[out]
 * pMarked - set to #CMDC_API_BOOLEAN_TRUE - if the cmdc_prop_id belongs to the propCollectionHandle; otherwise, #CMDC_API_BOOLEAN_FALSE
 * CMDC Client will return a valid handle even if one property is found in the pre-defined property_set (group); But return an error.
 *
 *
 * @retval CMDC_API_STATUS_OK -    if tPropCollectionHandle is a valid Handle.
 * @retval CMDC_API_STATUS_FAILED - either tPropCollectionHandle is an invalid Handle or is_marked is NULL. */

SYSTEM_STATUS CMDC_PCM_IsPropertyMarked(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                        uint32_t uiPropId,
                                        CMDC_API_Boolean_Type_t *pMarked)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaElement_t pSchemaElement;
    CMDC_API_PropertyCollection_Handle lPropCollectionHdl = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    CMDC_FN_ENTRY("CMDC_PCM_IsPropertyMarked");

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {
        do
        {
            memset(&pSchemaElement,0,(size_t)sizeof(CMDC_IDMAN_SchemaElement_t));

            *pMarked = CMDC_API_BOOLEAN_FALSE;

            if((CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE == tPropCollectionHandle) ||
                (CMDC_PCM_MAX_COLLECTIONS < tPropCollectionHandle))
            {
                CMDC_LOG_ERROR(("property collection handle is not valid"));
                break;
            }

            lPropCollectionHdl = PROP_COLLECTION_HNDL_TO_ARRAY_INDX(tPropCollectionHandle);

            if(CMDC_API_STATUS_OK != IDM_GetInfoById(uiPropId,&pSchemaElement))
            {
                CMDC_LOG_ERROR((" CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                break;
            }

            if(CMDC_IDM_ELEMENT_TYPE_OBJECT == pSchemaElement.uiType)
            {
                if( 1 == PCM_GetBit( ((CMDC_IDMAN_SchemaObj_t *)(pSchemaElement.pElement))->aPCBitMap,
                                     gPCMList[lPropCollectionHdl].uBitMapIndx) )
                {
                    *pMarked = CMDC_API_BOOLEAN_TRUE;
                }

            }
            else if(CMDC_IDM_ELEMENT_TYPE_PROPERTY == pSchemaElement.uiType)
            {
                if( 1 == PCM_GetBit( ((CMDC_IDMAN_ObjProperty_t *)(pSchemaElement.pElement))->aPCBitMap,
                                      gPCMList[lPropCollectionHdl].uBitMapIndx) )
                {
                    *pMarked = CMDC_API_BOOLEAN_TRUE;
                }
            }
            else    /* This should not happen */
            {
                uiStatus = CMDC_API_STATUS_FAILED;
                break;
            }

            uiStatus = CMDC_API_STATUS_OK;


        }while(0);


        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}


/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * This API provides the number of properties marked within the object in the propCollectionHandle
 *
 *
 * @param[in]
 * tPropCollectionHandle - Handle which has the collection of  propIDList
 * uiObjId - CMDC Object ID
 *
 * @param[out]
 * uiNumProps - Number of properties marked within the object in the propCollectionHandle.
 *             #CMDC_PCM_PROPERTIES_MARKED_NONE - if none of the properties marked within the object in the propCollectionHandle
 *             #CMDC_PCM_PROPERTIES_MARKED_ALL - if all of the properties marked within the object in the propCollectionHandle
 *
 *
 * @retval CMDC_API_STATUS_OK -    if tPropCollectionHandle is a valid Handle and cmdc_prop_id is a valid object property id.
 * @retval CMDC_API_STATUS_FAILED - either tPropCollectionHandle is an invalid Handle or cmdc_prop_id is invalid object property id or num_of_props is NULL. */

SYSTEM_STATUS CMDC_PCM_NumOfPropertiesMarked(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                                            uint32_t uiObjId,
                                                            uint32_t *uiNumProps)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t i = 0U;
    uint32_t uiTemp = 0U;
    CMDC_IDMAN_SchemaElement_t pSchemaElement;
    CMDC_IDMAN_SchemaObj_t *pSchemaObj = NULL;
    CMDC_API_PropertyCollection_Handle lpropCollectionHdl = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    CMDC_FN_ENTRY("CMDC_PCM_NumOfPropertiesMarked");

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {
        do
        {
            memset( &pSchemaElement, 0, (size_t)sizeof(CMDC_IDMAN_SchemaElement_t) );

            if( (NULL == uiNumProps) ||
                (CMDC_IDM_INVALID_PROP_ID == CMDC_API_GET_OBJECT_ID(uiObjId)) ||
                (CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE == tPropCollectionHandle) ||
                (CMDC_PCM_MAX_COLLECTIONS < tPropCollectionHandle) )
            {
                CMDC_LOG_ERROR(("Invalid parameters"));
                break;
            }

            lpropCollectionHdl = PROP_COLLECTION_HNDL_TO_ARRAY_INDX(tPropCollectionHandle);

            *uiNumProps = CMDC_PCM_PROPERTIES_MARKED_NONE;

            if( (CMDC_API_STATUS_OK==IDM_GetObjInfoById(uiObjId,&pSchemaObj)) &&
                (NULL!=pSchemaObj) )
            {

                /* See if this object has been marked */
                if( PCM_GetBit(pSchemaObj->aPCBitMap,lpropCollectionHdl) )
                {
                    *uiNumProps = CMDC_PCM_PROPERTIES_MARKED_ALL;

                    /* See if any specific props in this object are marked */
                    for(i=0U; i<pSchemaObj->uiNumProps; i++)
                    {

                        if(PCM_GetBit(pSchemaObj->pPropertyList[i].aPCBitMap,lpropCollectionHdl))
                        {
                            uiTemp++;
                        }

                    }

                    /* If there are specific props marked, give their count     */
                    /* else CMDC_PCP_PROPERTIES_MARKED_ALL will be the count    */
                    if(uiTemp > 0U)
                    {
                        *uiNumProps = uiTemp;
                    }

                    uiStatus = CMDC_API_STATUS_OK;
                }

            }

        }while(0);


        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * This API destroys a property collection
 *
 *
 * @param[in]
 * tPropCollectionHandle - Handle which has the collection of  propIDList
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    If destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - either tPropCollectionHandle is an invalid or could not destroy the property collection. */

SYSTEM_STATUS CMDC_PCM_DestroyPropertyCollection(CMDC_API_PropertyCollection_Handle tPropCollectionHandle)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_PCM_DestroyPropertyCollection");

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {
        uiStatus = PCM_DestroyPropertyCollection(tPropCollectionHandle);

        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }



    CMDC_FN_EXIT(uiStatus);
    return (uiStatus);
}



/*!
 * @brief
 * Thisdestroys a property collection
 *
 *
 * @param[in]
 * tPropCollectionHandle - Handle which has the collection of  propIDList
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    If destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - either tPropCollectionHandle is an invalid or could not destroy the property collection. */

static SYSTEM_STATUS PCM_DestroyPropertyCollection(CMDC_API_PropertyCollection_Handle tPropCollectionHandle)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_PropertyCollection_Handle lPropCollectHdl = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    CMDC_FN_ENTRY("PCM_DestroyPropertyCollection");

    /* tPropCollectionHandle is nothing but the index in the gPCMList */
    if((tPropCollectionHandle <= (CMDC_API_PropertyCollection_Handle)CMDC_PCM_MAX_COLLECTIONS)
        && (tPropCollectionHandle != CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE))
    {
        lPropCollectHdl = PROP_COLLECTION_HNDL_TO_ARRAY_INDX(tPropCollectionHandle);

        /* First clear the bits at the above determined indx for all Id's */
        IDM_ClearPCBits(lPropCollectHdl);

        /* Clear the master bit map */
        PCM_ClrBit(gPcmMasterBitMap,lPropCollectHdl);

        /* Reset the node in the gPCMList */
        memset((CMDC_PCM_PropCollection_t *)(&(gPCMList[lPropCollectHdl])), 0, sizeof(CMDC_PCM_PropCollection_t));

        uiStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        CMDC_LOG_ERROR((" tPropCollectionHandle >= CMDC_PCM_MAX_COLLECTIONS"));
    }

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * This API destroys all property collections related to the given client
 *
 *
 * @param[in]
 * tClientHandle - Handle of the client.
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK     - If destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - either tClientHandle is an invalid or could not destroy the property collections. */

SYSTEM_STATUS CMDC_PCM_DestroyClientsPropertyCollection(CMDC_API_Client_Handle tClientHandle)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_OK;
    uint32_t i = 0U;

    CMDC_FN_ENTRY("CMDC_PCM_DestroyClientsPropertyCollection");

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex) )
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        for( i=0U; i<(uint32_t)CMDC_PCM_MAX_COLLECTIONS; i++ )
        {
            if( gPCMList[i].tClntHdl == tClientHandle )
            {
                if( CMDC_API_STATUS_OK != PCM_DestroyPropertyCollection(i) )
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != PCM_DestroyPropertyCollection\n"));
                }
            }

        }

        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }


    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/** @endcond */




