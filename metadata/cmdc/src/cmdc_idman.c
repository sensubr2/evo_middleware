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
#include <system_common.h>
#include <string.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_idman_internal.h"
#include "cmdc_idm_superset.h"


#define IDM_MAX_HASH_NODES      (1024U)       /* Max number of id's */
#define IDM_MAX_HASH_KEY_LEN    (200U)       /* Maximum length of the the id(Objname+PropName) */

#define HASH_TABLE_OWN_DATA_COPY (1U)

#define IDM_CREATE_HASHNODE_ERROR_HASHNODECREATE    (1U)
#define IDM_CREATE_HASHNODE_NO_UNDO                 (2U)
#define IDM_CREATE_HASHNODE_SUCCESS                 (3U)

extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

CMDC_IDMANAGER gCmdcIdmanager;

SYSTEMUTIL_THR_Mutex_t tIdmPcmMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;         /*!< @brief mutex to make thread safe data access. */

#if 0
void printSchemaEl(CMDC_IDMAN_SchemaElement_t *pSchemaEl,uint32_t *Id);
#endif
/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_Init
 *  Description   : Initialize the CMDC IDM Module.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK
 *
 *********************************************************************************************/
SYSTEM_STATUS CMDC_IDM_Init(void)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_ResponseSchema_t pCmdcIdmStaticSchema;

    CMDC_FN_ENTRY("CMDC_IDM_Init");

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
/* Run time initialization leads to multiple inits of this Mutex as this API can be called Multiple times */
/* So initialing them statically once using SYSTEMUTIL_THR_MUTEX_INITIALIZER at the time of declaration */
/* Note : This cannot be supported on HDI */
#if 0
    if(tIdmPcmMutex.os_event == 0U)
    {
        SYSTEMUTIL_THR_MutexInit(&tIdmPcmMutex, NULL, NULL);
    }
#endif
#endif

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {
        do
        {
            /* Do other Initializations here */
            if(CMDC_API_STATUS_OK != IDM_InitHashTable(&(gCmdcIdmanager.tSchema.tHashTable),
                                                      NULL,
                                                      NULL))
            {
                CMDC_LOG_ERROR(("IDM_InitHashTable  Failed\n"));
                break;
            }

            pCmdcIdmStaticSchema = CMDC_Idm_Get_StaticSchema();

            if(CMDC_API_STATUS_OK != IDM_PopulateSchema(&(gCmdcIdmanager.tSchema),&pCmdcIdmStaticSchema) )
            {
                CMDC_LOG_ERROR(("IDM_PopulateSchema  Failed\n"));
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


/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_Terminate
 *  Description   : Terminate the CMDC IDM Module.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK
 *
 *********************************************************************************************/
SYSTEM_STATUS CMDC_IDM_Terminate(void)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_IDM_Terminate");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        uiStatus = IDM_FreeSchema(&(gCmdcIdmanager.tSchema));
        if(CMDC_API_STATUS_OK != uiStatus)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != IDM_FreeSchema\n"));
        }

        uiStatus = IDM_TermHashTable(&(gCmdcIdmanager.tSchema.tHashTable));

        if(CMDC_API_STATUS_OK != uiStatus)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != IDM_TermHashTable\n"));
        }

        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }


    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_GetInfoById
 *  Description   : given either the object id or a property id, this willl return
 *                  pSchemaElement->pElement pointing to the object or property.
 *
 *  Parameters    : IN  : uiId
 *                  OUT : pSchemaElement
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK      : success
 *                  CMDC_API_STATUS_FAILED  : failure
 *
 *********************************************************************************************/

SYSTEM_STATUS CMDC_IDM_GetInfoById(CMDC_IDMAN_SchemaElement_t *pSchemaElement, uint32_t uiId)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_IDM_GetInfoById");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        if(NULL!=pSchemaElement)
        {

            uiStatus = ( (IDM_GetInfoById(uiId, pSchemaElement) == CMDC_API_STATUS_OK ) ? CMDC_API_STATUS_OK: CMDC_API_STATUS_FAILED );
        }


        if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tIdmPcmMutex) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock() \n"));
        }

    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}


/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_GetRespObjSchemaByRetType
 *  Description   : Given the request data info, based on the retrieval type,
 *                  return back the top level object.
 *
 *  Parameters    : IN : CMDC_Request_Data_Instance *pReqDataInfo
 *                  OUT: CMDC_IDMAN_SchemaElement_t *pSchemaElement
 *
 *                  TO DO:  extend this to not only see the RT, but also to
 *                          do this based on the filters that are being set.
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED  : ERROR case
 *                  CMDC_API_STATUS_OK      : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS CMDC_IDM_GetRespObjSchemaByRetType(const CMDC_Request_Data_Instance *pReqDataInfo,
                                                 CMDC_IDMAN_SchemaElement_t *pSchemaElement)
{
    uint32_t uiObjId = CMDC_IDM_INVALID_PROP_ID;
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_API_Retrieval_Type_t reqType = pReqDataInfo->req_config_params.reqId;

    CMDC_FN_ENTRY("CMDC_IDM_GetRespObjSchemaByRetType");

    switch( reqType )
    {
        case CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL:
        {
            uiObjId = CMDC_API_PROPERTY_OOB_CONFIG_RESPONSE_OBJECT;
            break;
        }

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT:
        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE:
        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT:
        {
            uiObjId = CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT;
            break;
        }

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
        {
            uiObjId = CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT;
            break;
        }
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION:
        {
            uiObjId = CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_RESPONSE_OBJECT;
            break;
        }
        default :
        {
            uiObjId = CMDC_IDM_INVALID_PROP_ID  ;
            break;
        }
    }

    uiStatus = CMDC_IDM_GetInfoById(pSchemaElement, uiObjId);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_GetInfoByName
 *  Description   : Given Object Name and Property Name, or just the Object Name,
 *                  , this will get their ID.
 *                  If either of them is not present in the schema/hashtable,
 *                  then an entry for the object and the property will be made
 *                  in the schema and the hash table and a pointer to the
 *                  object or to the property will be returned back.
 *
 *                  To Do:  modify such that a pointer to the object and the
 *                          property is returned instead of just the Id.
 *
 *  Parameters    : IN : pObjName, pPropName
 *                  OUT: pSchemaEl
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED  : ERROR case
 *                  CMDC_API_STATUS_OK      : Success
 *
 *********************************************************************************************/

SYSTEM_STATUS CMDC_IDM_GetInfoByName(const char *pObjName, const char *pPropName, CMDC_IDMAN_SchemaElement_t *pSchemaEl)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiId = 0U;
    CMDC_IDMAN_SchemaObj_t pObj = {0U};
    CMDC_IDMAN_ObjProperty_t pProp = {0U};


    CMDC_FN_ENTRY("CMDC_IDM_GetInfoByName");


    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        do
        {


            /* First try to get the Id */
            if( CMDC_API_STATUS_OK == IDM_GetIdFromHashTable( pObjName,
                                                            pPropName,
                                                            &uiId,
                                                            &(gCmdcIdmanager.tSchema.tHashTable)) )
            {
                /* Id is there so, get the Info */

                if( CMDC_API_STATUS_OK != IDM_GetInfoById(uiId, pSchemaEl) )
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                    break;
                }

                uiStatus = CMDC_API_STATUS_OK;

                break;
            }
            else
            {
                CMDC_LOG_INFO(("CMDC_API_STATUS_OK != IDM_GetIdFromHashTable(%s,%s)\n",pObjName,pPropName));
            }



    /* NOTE : Below will be executed only during addition to schema */
    /* If we have come here, it means Id not present, need to add it */

    /* First check if the Objet is there, if not add it */


            if(CMDC_API_STATUS_OK != IDM_GetIdFromHashTable(pObjName,
                                                            NULL,
                                                            &(pObj.uiObjId),
                                                            &(gCmdcIdmanager.tSchema.tHashTable)) )
            {
                CMDC_LOG_INFO(("Object is not present in the hash table %s\n",pObjName));
                break;
            }

            /* pObj.uiObjId would have been properly populated in either case */
            if( CMDC_API_STATUS_OK != IDM_GetInfoById(pObj.uiObjId, pSchemaEl) )
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                break;
            }


    /* Property also to be checked, if not present, need to add */
            if(NULL!=pPropName)
            {
                if(CMDC_API_STATUS_OK != IDM_GetIdFromHashTable( pObjName,
                                                               pPropName,
                                                               &(pProp.uiPropId),
                                                               &(gCmdcIdmanager.tSchema.tHashTable)))
                {
                    CMDC_LOG_INFO(("Property is not present in the hash table %s\n",pPropName));
                    break;
                }


                /* pObj.uiPropId would have been properly populated in either case */
                if(CMDC_API_STATUS_OK != IDM_GetInfoById(pProp.uiPropId, pSchemaEl))
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                    break;
                }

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

/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_GetDynamicPropertyListById
 *  Description   : Given uiId, which is a property ID and that property being of type DynamicObject,
 *                  return the pointer to the list of dynamic properties.
 *
 *  Parameters    : IN : uiId
 *                  OUT: pProps
 *                  OUT: numProps
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED  : ERROR case
 *                  CMDC_API_STATUS_OK      : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS CMDC_IDM_GetDynamicPropertyListById( uint32_t uiId, CMDC_IDMAN_ObjProperty_t **pProps, uint32_t *numProps)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaElement_t tSchemaElement;

    CMDC_FN_ENTRY("CMDC_IDM_GetDynamicPropertyListById");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        do
        {
            if( (pProps == NULL) || (numProps == NULL) )
            {
                CMDC_LOG_ERROR(("(pProps == NULL) || (numProps == NULL)\n"));
                break;
            }

            memset(&tSchemaElement, 0, (size_t)sizeof(CMDC_IDMAN_SchemaElement_t));

            if( CMDC_API_STATUS_OK != IDM_GetInfoById(uiId, &tSchemaElement) )
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                break;
            }

            /* Dynmaic properties will always be at the beginning of the object */
            *pProps = ((CMDC_IDMAN_SchemaObj_t *)(tSchemaElement.pElement))->pPropertyList;

            /* At present, number of dynamic properties is 2 */
            *numProps = 2U;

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

/*********************************************************************************************
 *
 *  Function Name : IDM_GetIdFromHashTable
 *  Description   : Given an ObjectName and a Property Name or just the Object Name,
 *                  It will return the Id from the Hash Table
 *
 *  Parameters    : IN : pObjName,pPropName,pHashTable
 *                  OUT: pId
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success

 *********************************************************************************************/
SYSTEM_STATUS IDM_GetIdFromHashTable(const char *pObjName,
                                     const char *pPropName,
                                     uint32_t *pId,
                                     const SYSTEMUTIL_HASH_Table_t *pHashTable)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_HASH_Node_t pHashNode = NULL;
    char hashKey[IDM_MAX_HASH_KEY_LEN] = {0};
    uint32_t templen = 0U;
    CMDC_IDMAN_HashTableNode_t *pNodeData = NULL;

    CMDC_FN_ENTRY("IDM_GetIdFromHashTable");

    do
    {
        /* At minimum, we need these. pPropName can be NULL when trying to look-up and object */
        if( (NULL == pObjName) || (NULL == pHashTable) || (NULL == pId) )
        {
            CMDC_LOG_ERROR(("NULL == pObjName || NULL == pHashTable || NULL == pId"));
            break;
        }

        if(strlen(pObjName) >= IDM_MAX_HASH_KEY_LEN)
        {
            CMDC_LOG_ERROR(("Object name length is more than %d", IDM_MAX_HASH_KEY_LEN));
            break;
        }

        strcpy(hashKey, pObjName);

        if(NULL != pPropName)
        {
            templen = strlen(hashKey);

            if((strlen(pPropName) + templen) >= IDM_MAX_HASH_KEY_LEN)
            {
                CMDC_LOG_ERROR(("(Object name  + prop name) length is more than %d", IDM_MAX_HASH_KEY_LEN));
                break;
            }

            strcat(hashKey, pPropName);
        }

        pHashNode = SYSTEMUTIL_HASH_Lookup( (*pHashTable), hashKey);

        if(NULL != pHashNode)
        {

            pNodeData = (CMDC_IDMAN_HashTableNode_t *)SYSTEMUTIL_HASH_NodeGet(pHashNode);

            if(pNodeData != NULL)
            {
                *pId = pNodeData->uiPropId;

                uiStatus = CMDC_API_STATUS_OK;
                break;
            }
            else
            {
                CMDC_LOG_ERROR(("NULL == pNodeData"));
            }
        }
        else
        {
            CMDC_LOG_INFO(("hashkey = %s in not present in the table", hashKey));
        }


    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : IDM_GetObjInfoById
 *  Description   : Same as IDM_GetObjInfoFromSchemaById, but uses the default schema.
 *                  Returns a pointer to the Object
 *  Parameters    : IN  : uiId
 *                  OUT : pSchemaObj
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_GetObjInfoById(uint32_t uiId, CMDC_IDMAN_SchemaObj_t **pSchemaObj)
{

    return (IDM_GetObjInfoFromSchemaById(&(gCmdcIdmanager.tSchema), uiId, pSchemaObj));

}


/*********************************************************************************************
 *
 *  Function Name : IDM_GetObjInfoFromSchemaById
 *  Description   : Given an ID, get the info from the schema if the object is present
 *                  returns a pointer to the object.
 *  Parameters    : IN  : pSchema, uiId
 *                  OUT : pSchemaObj
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success

 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_GetObjInfoFromSchemaById(const CMDC_IDMAN_ResponseSchema_t *pSchema,
                                           uint32_t uiId,
                                           CMDC_IDMAN_SchemaObj_t **pSchemaObj)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiObjIndx = 0U;
    #ifdef BSKYB_SUPPORT_HEP_WITH_OIG
    uint32_t actualObjectId = 0U;   
    #endif
    

    CMDC_FN_ENTRY("IDM_GetObjInfoFromSchemaById");

    do
    {
        *pSchemaObj = NULL;

       /* The following switch was required as there was direct index for object in IDman, and for projects which use subset of objects, 
                it needs to loop  in the schema as the index is not valid*/        
        #ifdef BSKYB_SUPPORT_HEP_WITH_OIG
        actualObjectId = uiId & 0xFFFFFC00; /* Mask to get actual object Id */
        for(uiObjIndx = 0U; uiObjIndx < gCmdcIdmanager.tSchema.uiNumOfObjs; uiObjIndx++)
        {
                
                if(gCmdcIdmanager.tSchema.pSchemaObjs[uiObjIndx].uiObjId == actualObjectId)
                {
                    *pSchemaObj = &(pSchema->pSchemaObjs[uiObjIndx]);
                    uiStatus = CMDC_API_STATUS_OK;
                    break;
                }
        }
        #else
        if( CMDC_API_GET_OBJECT_ID(uiId) > pSchema->uiNumOfObjs)
        {
                     break;
        }

        /* Index of an object will be one less compared to the id */
        /* ex if Object Id is 1, then its at 0 index in the list  */
        /* Object with id 0 cannot exist */
        uiObjIndx = ( CMDC_API_GET_OBJECT_ID(uiId) - 1U );
        *pSchemaObj = &(pSchema->pSchemaObjs[uiObjIndx]);
        uiStatus = CMDC_API_STATUS_OK;
        #endif

    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}

/*********************************************************************************************
 *
 *  Function Name : IDM_GetPropInfoFromObjectById
 *  Description   : Based on the Id, get the property info
 *                  returns a pointer to the property
 *  Parameters    : IN  : pSchemaObj, uiId
 *                  OUT : pObjProp
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED : Error
 *                  CMDC_API_STATUS_OK    : Success

 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_GetPropInfoFromObjectById(const CMDC_IDMAN_SchemaObj_t *pSchemaObj,
                                            uint32_t uiId,
                                            CMDC_IDMAN_ObjProperty_t **pObjProp)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiPropIndx = 0U;

    CMDC_FN_ENTRY("IDM_GetPropInfoFromObjectById");

    do
    {
        *pObjProp = NULL;

        if(CMDC_API_GET_PROPERTY_ID(uiId) > pSchemaObj->uiNumProps )
        {
            break;
        }

        /* Index of a property will be one less compared to the id */
        /* ex if Prop Id is 1, then its at 0 index in the list */
        uiPropIndx = (CMDC_API_GET_PROPERTY_ID(uiId) - 1U);

        *pObjProp = &(pSchemaObj->pPropertyList[uiPropIndx]);

         uiStatus = CMDC_API_STATUS_OK;
         break;


    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : IDM_GetInfoById
 *  Description   : same as IDM_GetInfoFromSchemaById,but uses the default schema.
 *
 *  Parameters    : IN  : uiId
 *                  OUT : pElement
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED : Error
 *                  CMDC_API_STATUS_OK     : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_GetInfoById(uint32_t uiId, CMDC_IDMAN_SchemaElement_t *pElement)
{

    return (IDM_GetInfoFromSchemaById(&(gCmdcIdmanager.tSchema),uiId,pElement));

}


/*********************************************************************************************
 *
 *  Function Name : IDM_GetInfoFromSchemaById
 *  Description   : Based on the Id, get the info. If the Id is for an Object,
 *                  return the Object info, same for the property
 *
 *  Parameters    : IN  : pSchema, uiId
 *                  OUT : pElement
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_GetInfoFromSchemaById(const CMDC_IDMAN_ResponseSchema_t *pSchema,
                                        uint32_t uiId,
                                        CMDC_IDMAN_SchemaElement_t *pElement)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaObj_t *pSchemaObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pObjProp = NULL;

    CMDC_FN_ENTRY("IDM_GetInfoFromSchemaById");

    do
    {
        /* Object ID is invalid, property cannot exist */
        if(CMDC_API_GET_OBJECT_ID(uiId) == CMDC_IDM_INVALID_PROP_ID)
        {
            CMDC_LOG_WARN(("uiId == CMDC_IDM_INVALID_PROP_ID"));
            break;
        }

        /* Get the object */
        if(CMDC_API_STATUS_OK != IDM_GetObjInfoFromSchemaById(pSchema,uiId,&pSchemaObj) )
        {
            CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetObjInfoFromSchemaById"));
            break;
        }

        pElement->uiType = CMDC_IDM_ELEMENT_TYPE_OBJECT;
        pElement->pElement = (void *)pSchemaObj;

        /* Lets set the return status to OK. If the call is only for an object */
        /* then we have already found it. We see below if the call is made for */
        /* a property or not */
        uiStatus = CMDC_API_STATUS_OK;

        /* Now see if the id is for an individual property */

        if(CMDC_API_GET_PROPERTY_ID(uiId) == CMDC_IDM_INVALID_PROP_ID)
        {
            break;
        }

        /* Reset the return status to NOT OK. This call is for a property,  */
        /* so we need to find it and then set the return staus to OK        */
        uiStatus = CMDC_API_STATUS_OK;

        /* Get the Property from the above object */
        if(CMDC_API_STATUS_OK != IDM_GetPropInfoFromObjectById(pSchemaObj,uiId,&pObjProp) )
        {
            CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetPropInfoFromObjectById"));
            break;
        }


/* if we got to this place, it means that the query is for a property, so   */
/* over-write pElement appropriately                                        */
        pElement->uiType = CMDC_IDM_ELEMENT_TYPE_PROPERTY;
        pElement->pElement = (void *)pObjProp;

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}
/*********************************************************************************************
 *
 *  Function Name : IDM_InitHashTable
 *  Description   : Initialize the Hash table.
 *                  If NULL is provided for the compare and the compute functions,
 *                  then the default functions will be used.
 *
 *  Parameters    : IN  : pHashCompareFn, pHashComputeFn
 *                  OUT : pHashTable
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_InitHashTable(SYSTEMUTIL_HASH_Table_t *pHashTable,
                                SYSTEMUTIL_HASH_CompareFunc_t pHashCompareFn,
                                SYSTEMUTIL_HASH_KeyComputationFunc_t pHashComputeFn)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("IDM_InitHashTable");

    do
    {
        if(NULL == pHashTable)
        {
            CMDC_LOG_ERROR(("NULL == pHashTable"));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Init())
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Init"));
            break;
        }


        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Create(pHashTable,
                                                          cmdcSysUtilCtx,
                                                          IDM_MAX_HASH_NODES,
                                                          pHashCompareFn,
                                                          pHashComputeFn) )
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Create"));
            break;
        }


        uiStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(uiStatus);


    return uiStatus;
}

/*********************************************************************************************
 *
 *  Function Name : IDM_TermHashTable
 *  Description   : Terminate the Hash table.
 *
 *
 *  Parameters    : IN  :  pHashTable
 *
 *  Changes       : pHashTable  : Sets the value to NULL
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_TermHashTable(SYSTEMUTIL_HASH_Table_t *pHashTable)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("IDM_TermHashTable");

    do
    {
        if(NULL == pHashTable)
        {
            break;
        }

        /* Destroy the given hashtable */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Destroy(*pHashTable))
        {
            CMDC_LOG_ERROR(("ID MAN :SYSTEMUTIL_HASH_Destroy Failed"));
            break;
        }

        /* terminate the module */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Term())
        {
            CMDC_LOG_ERROR(("ID MAN :SYSTEMUTIL_HASH_Term Failed"));
            break;
        }

        /* Set the value to NULL */
        *pHashTable = NULL;
        uiStatus = CMDC_API_STATUS_OK;


    }while(0);


    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}


/*********************************************************************************************
 *
 *  Function Name : IDM_FreeSchema
 *  Description   : Deallocate he memory allocated to hold a schema
 *                  Does not free the memory allocated to hold the names
 *  Parameters    : IN  : pSchema
 *
 *  Changes       :
 *  Returns       :
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/

SYSTEM_STATUS IDM_FreeSchema(CMDC_IDMAN_ResponseSchema_t *pSchema)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t i =0U, j=0U;
    CMDC_IDMAN_SchemaObj_t *pObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pProp = NULL;
    uint8_t pTemp[1024] = {0U};

    CMDC_FN_ENTRY("IDM_FreeSchema");

    do
    {
        if(NULL == pSchema)
        {
            break;
        }

        for(i=0U;i<pSchema->uiNumOfObjs;i++)
        {
            pObj = (CMDC_IDMAN_SchemaObj_t *)(&(pSchema->pSchemaObjs[i]));



            if(CMDC_API_STATUS_OK != IDM_DestroyHashNode(pObj->pObjName))
            {
                CMDC_LOG_ERROR(("ID MAN :IDM_DestroyHashNode Failed : i = %d",i));
                break;
            }

            for(j=0U;j<pObj->uiNumProps;j++)
            {
                pProp = (CMDC_IDMAN_ObjProperty_t *)(&(pObj->pPropertyList[j]));

                memset(pTemp,0,(size_t)1024);
                strcat((char *)pTemp,pObj->pObjName);
                strcat((char *)pTemp,pProp->pPropName);

                if(CMDC_API_STATUS_OK != IDM_DestroyHashNode((const char *)pTemp))
                {
                    CMDC_LOG_ERROR(("ID MAN :IDM_DestroyHashNode Failed"));
                    break;
                }

                /* Free the property Name here */
                if(NULL != pProp->pPropName)
                {
                    CMDC_FREE(pProp->pPropName);
                    pProp->pPropName = NULL;
                }
            }

            /* Now free the property list */
            if(NULL != pObj->pPropertyList)
            {
                CMDC_FREE(pObj->pPropertyList);
                pObj->pPropertyList = NULL;
            }

            /* Free the object name */
            if(NULL != pObj->pObjName)
            {
                CMDC_FREE(pObj->pObjName);
                pObj->pObjName = NULL;
            }
        }

        pSchema->uiNumOfObjs = 0U;

        if(NULL != pSchema->pSchemaObjs)
        {
            CMDC_FREE(pSchema->pSchemaObjs);
            pSchema->pSchemaObjs = NULL;
        }

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);


    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}


/*********************************************************************************************
 *
 *  Function Name : IDM_PopulateSchema
 *  Description   : Given a pointer to a schema, allocate the memory needed
 *                  for it and create a dynamic copy of it.
 *                  To begin with, a static non-modifiable version of it is
 *                  hardcoded in a header file. This function reads this data
 *                  and creates a copy of it; this copy can then be modified
 *                  by adding new schem objets and object properties.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_PopulateSchema(CMDC_IDMAN_ResponseSchema_t *pNewSchema,
                                 const CMDC_IDMAN_ResponseSchema_t *pOldSchema)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_ResponseSchema_t *pTmpSchema = NULL;
    CMDC_IDMAN_SchemaObj_t *pNewSchemaObj = NULL;
    CMDC_IDMAN_SchemaObj_t *pOldSchemaObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pNewProp = NULL;
    CMDC_IDMAN_ObjProperty_t *pOldProp = NULL;
    uint32_t i=0U, j=0U;

    CMDC_FN_ENTRY("IDM_PopulateSchema");

    do
    {
        if(NULL==pOldSchema)
        {
            CMDC_LOG_ERROR(("NULL==pOldSchema\n"));
            break;
        }

        /* Allocate mem for the schema */
        pTmpSchema = (CMDC_IDMAN_ResponseSchema_t *)CMDC_MALLOC(sizeof(CMDC_IDMAN_ResponseSchema_t));
        if(NULL == pTmpSchema)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            break;
        }

        memset(pTmpSchema,0,sizeof(CMDC_IDMAN_ResponseSchema_t));

        /* The hash table would already have been initialized */
        pTmpSchema->tHashTable = pNewSchema->tHashTable;

        /* Allocate mem to hold all the objects */
        pTmpSchema->pSchemaObjs = (CMDC_IDMAN_SchemaObj_t *)CMDC_MALLOC(((pOldSchema->uiNumOfObjs)*sizeof(CMDC_IDMAN_SchemaObj_t)));

        if(NULL == pTmpSchema->pSchemaObjs)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_FreeSchema()\n"));
            }
            break;
        }

        memset(pTmpSchema->pSchemaObjs,
               0,
               (size_t)(pOldSchema->uiNumOfObjs)*sizeof(CMDC_IDMAN_SchemaObj_t) );

        pTmpSchema->uiNumOfObjs = (pOldSchema->uiNumOfObjs);

        uiStatus = CMDC_API_STATUS_OK;

        /* For each Object */
        for(i=0U; i < pOldSchema->uiNumOfObjs; i++)
        {
            pNewSchemaObj = &(pTmpSchema->pSchemaObjs[i]);
            pOldSchemaObj = &(pOldSchema->pSchemaObjs[i]);

/* Copy Object Name Start */
            if(NULL == pOldSchemaObj->pObjName)
            {
                CMDC_LOG_ERROR(("NULL==pOldSchemaObj->pObjName"));
                if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                {
                    CMDC_LOG_INFO(("IDM_FreeSchema failed"));
                }
                uiStatus = CMDC_API_STATUS_FAILED;
                break;
            }

            pNewSchemaObj->pObjName = (char *)CMDC_MALLOC((strlen(pOldSchemaObj->pObjName) + 1U));

            if(NULL==pNewSchemaObj->pObjName)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                {
                    CMDC_LOG_INFO(("IDM_FreeSchema failed"));
                }
                uiStatus = CMDC_API_STATUS_FAILED;
                break;
            }

            strcpy(pNewSchemaObj->pObjName, pOldSchemaObj->pObjName);
/* Copy Object Name End */


            pNewSchemaObj->pPropertyList =
            (CMDC_IDMAN_ObjProperty_t *)CMDC_MALLOC(((pOldSchemaObj->uiNumProps)*sizeof(CMDC_IDMAN_ObjProperty_t)));

            if(NULL == pNewSchemaObj->pPropertyList)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                {
                    CMDC_LOG_ERROR(("IDM_FreeSchema failed"));
                }
                uiStatus = CMDC_API_STATUS_FAILED;
                break;
            }

            memset(pNewSchemaObj->pPropertyList,
                   0,
                   (size_t)(pOldSchemaObj->uiNumProps)*sizeof(CMDC_IDMAN_ObjProperty_t));

            pNewSchemaObj->uiNumProps = pOldSchemaObj->uiNumProps;

            /* For each Prop in the object */
            for(j=0U; j<pOldSchemaObj->uiNumProps;j++)
            {
                pOldProp = &(pOldSchemaObj->pPropertyList[j]);
                pNewProp = &(pNewSchemaObj->pPropertyList[j]);

/* Copy Property Name Start */
                if(NULL == pOldProp->pPropName)
                {
                    CMDC_LOG_ERROR(("NULL == pOldProp->pPropName\n"));
                    if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                    {
                        CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_FreeSchema()\n"));
                    }
                    uiStatus = CMDC_API_STATUS_FAILED;
                    break;
                }

                memcpy((pNewProp),
                       (pOldProp),
                       (size_t)sizeof(CMDC_IDMAN_ObjProperty_t));

                pNewProp->pPropName = (char *)CMDC_MALLOC((strlen(pOldProp->pPropName) + 1U));

                if(NULL == pNewProp->pPropName)
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                    if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                    {
                        CMDC_LOG_ERROR(("IDM_FreeSchema failed"));
                    }
                    uiStatus = CMDC_API_STATUS_FAILED;
                    break;
                }

                memset(pNewProp->pPropName, 0, strlen(pOldProp->pPropName) + 1U);

                strcpy(pNewProp->pPropName,
                       pOldProp->pPropName);
/* Copy Property Name End */

/* Add property to hash table */
                if(CMDC_API_STATUS_OK != IDM_AddToHash(pNewSchemaObj->pObjName,
                                                     pNewProp->pPropName,
                                                     pNewProp->uiPropId,
                                                     &(pNewSchema->tHashTable) ))
                {
                    CMDC_LOG_ERROR(("IDM_AddToHash failed for objname = %s propname = %s", pNewSchemaObj->pObjName, pNewProp->pPropName));
                    if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                    {
                        CMDC_LOG_ERROR(("IDM_FreeSchema failed"));
                    }
                    uiStatus = CMDC_API_STATUS_FAILED;
                    break;
                }

            }

            if(CMDC_API_STATUS_OK != uiStatus)
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != uiStatus\n"));
                break;
            }

            pNewSchemaObj->uiObjId = pOldSchemaObj->uiObjId;

/* Add Object to hash table */
            if(CMDC_API_STATUS_OK != IDM_AddToHash(pNewSchemaObj->pObjName,
                                                 NULL,
                                                 pNewSchemaObj->uiObjId,
                                                 &(pNewSchema->tHashTable)) )
            {
                CMDC_LOG_ERROR(("IDM_AddToHash failed for objname = %s", pNewSchemaObj->pObjName));
                if(CMDC_API_STATUS_OK != IDM_FreeSchema(pTmpSchema))
                {
                    CMDC_LOG_ERROR(("IDM_FreeSchema failed"));
                }
                uiStatus = CMDC_API_STATUS_FAILED;
                break;
            }


        }

        if(CMDC_API_STATUS_OK != uiStatus)
        {
            CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != uiStatus\n"));
            break;
        }

/* Update the given schema */
        memcpy(pNewSchema,pTmpSchema, (size_t)sizeof(CMDC_IDMAN_ResponseSchema_t));

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);


    if(NULL != pTmpSchema)
    {
        CMDC_FREE(pTmpSchema);
        pTmpSchema = NULL;
    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}

/*********************************************************************************************
 *
 *  Function Name : IDM_AddToHash
 *  Description   : Add a given combination of Obj Name and Prop Name to the
 *                  Hash Table.
 *                  NOTE: caller should have verified that the given combination
 *                  is already not present in the table before calling.
 *
 *  Parameters    : IN : pObjName, pPorpName, uiPropId, pHashTable.
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_AddToHash(const char *pObjName,
                            const char *pPropName,
                            uint32_t uiPropId,
                            const SYSTEMUTIL_HASH_Table_t *pHashTable)
{

    uint32_t uiTemp = 0U;
    char *pHashKey = NULL;
    SYSTEMUTIL_HASH_Node_t tHashNode;
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("IDM_AddToHash");

    do
    {

        if(CMDC_API_STATUS_OK != IDM_CreateHashNode(pObjName, pPropName, uiPropId, &tHashNode))
        {
            CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_CreateHashNode\n"));
            uiStatus = CMDC_API_STATUS_FAILED;
            break;
        }


        uiTemp = (uint32_t)strlen(pObjName) + 1U;

        if(NULL != pPropName)
        {
            uiTemp += (uint32_t)strlen(pPropName) + 1U;
        }

        pHashKey = (char *)CMDC_MALLOC(uiTemp);
        if(NULL==pHashKey)
        {
           CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
           break;
        }
        memset(pHashKey,0,(size_t)uiTemp);
        strcpy(pHashKey, pObjName);

        if(NULL != pPropName)
        {
            strcat(pHashKey,pPropName);
        }

        uiStatus = SYSTEMUTIL_HASH_Insert(*pHashTable, tHashNode, pHashKey);


        /* Node Created Successfully, insert the node into the hash table */
        if( (SYSTEMUTIL_STATUS_OK != uiStatus) && (SYSTEMUTIL_STATUS_ALREADY_DONE != uiStatus) )
        {
            /* If we failed, first de-alloc the mem allocated within this node */
            CMDC_LOG_ERROR(("SYSTEMUTIL_HASH_Insert Failed  status - %u\n",uiStatus));

            if(CMDC_API_STATUS_OK != IDM_DeleteHashNode(tHashNode))
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_DeleteHashNode\n"));
            }

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_NodeDestroy(tHashNode))
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_NodeDestroy\n"));
            }

            uiStatus = CMDC_API_STATUS_FAILED;
            break;
        }

        uiStatus = CMDC_API_STATUS_OK;


    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;


}
/*********************************************************************************************
 *
 *  Function Name : IDM_DeleteHashNode
 *  Description   : Delete a particular hash node
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_MOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_DeleteHashNode(SYSTEMUTIL_HASH_Node_t pHashNode)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_HashTableNode_t *pNodeData = NULL;
    char *pHashKey = NULL;

    CMDC_FN_ENTRY("IDM_DeleteHashNode");

    /* Get the pointer to the Hash key */
    pHashKey = (char *)SYSTEMUTIL_HASH_NodeGetKey(pHashNode);

    pNodeData = (CMDC_IDMAN_HashTableNode_t *)SYSTEMUTIL_HASH_NodeGet(pHashNode);

    if(NULL != pNodeData)
    {

        CMDC_FREE(pNodeData);
        pNodeData = NULL;

        uiStatus = CMDC_API_STATUS_OK;
    }

    /* Key was allocated using CMDC_MALLOC, freeing it here */
    if(NULL != pHashKey)
    {
        CMDC_FREE(pHashKey);
        pHashKey= NULL;
    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}


/*********************************************************************************************
 *
 *  Function Name : IDM_CreateHashNode
 *  Description   : Creates a hash node with the objNam+PropName and the PropId.PropId
 *                  This node will then be inserted into the hash table
 *
 *  Parameters    : IN : pObjName, pPropName, uiPropId
 *                  OUT: pHashNode
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_CreateHashNode(const char *pObjName,
                                 const char *pPropName,
                                 uint32_t uiPropId,
                                 SYSTEMUTIL_HASH_Node_t *pHashNode)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_HashTableNode_t *pNodeData = NULL;
    uint32_t uiErrCode = IDM_CREATE_HASHNODE_NO_UNDO;

    CMDC_FN_ENTRY("IDM_CreateHashNode");

    do
    {
        if( (NULL == pObjName) || (NULL == pHashNode) )
        {
            CMDC_LOG_ERROR(("NULL == pObjName || NULL == pHashNode\n"));
            uiErrCode = IDM_CREATE_HASHNODE_NO_UNDO;
            break;
        }

        pNodeData = (CMDC_IDMAN_HashTableNode_t *)CMDC_MALLOC(sizeof(CMDC_IDMAN_HashTableNode_t));

        if(NULL == pNodeData)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            uiErrCode = IDM_CREATE_HASHNODE_NO_UNDO;
            break;
        }

        memset(pNodeData, 0, (size_t)sizeof(CMDC_IDMAN_HashTableNode_t));

        pNodeData->uiPropId = uiPropId;


    /* Create the node that goes into the hash table */
        uiStatus = SYSTEMUTIL_HASH_NodeCreate(pHashNode, cmdcSysUtilCtx, (void *)pNodeData);

        if( SYSTEMUTIL_STATUS_OK != uiStatus)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != uiStatus\n"));
            uiStatus = CMDC_API_STATUS_FAILED;
            uiErrCode =  IDM_CREATE_HASHNODE_ERROR_HASHNODECREATE;
            break;
        }
        else
        {
            uiStatus = CMDC_API_STATUS_OK;
            uiErrCode =  IDM_CREATE_HASHNODE_SUCCESS;
            break;
        }


    }while(0);


    /* ERROR CASE HANDLING */
    if((IDM_CREATE_HASHNODE_ERROR_HASHNODECREATE== uiErrCode) && (pNodeData))
    {
        CMDC_FREE(pNodeData);
        pNodeData = NULL;
    }

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : IDM_DestroyHashNode
 *  Description   : Destroy a hash node, free the memory allocated to hold the
 *                  objName, propName, and the pNodeData.
 *
 *  Parameters    : IN : pHashKey
 *
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED  : Error
 *                  CMDC_API_STATUS_OK      : Success
 *
 *********************************************************************************************/

SYSTEM_STATUS IDM_DestroyHashNode(const char *pHashKey)

{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_HASH_Node_t    pHashNode = NULL;
    CMDC_IDMAN_HashTableNode_t *pNodeData = NULL;
    uint8_t *pTempHashKey = NULL;

    CMDC_FN_ENTRY("IDM_DestroyHashNode");

    do
    {


        pHashNode = SYSTEMUTIL_HASH_Lookup( (gCmdcIdmanager.tSchema.tHashTable), pHashKey);


        if(NULL == pHashNode)
        {
            CMDC_LOG_ERROR(("IDM_DestroyHashNode : SYSTEMUTIL_HASH_Lookup Failed\n"));
            break;
        }

        pNodeData = (CMDC_IDMAN_HashTableNode_t *)SYSTEMUTIL_HASH_NodeGet(pHashNode);

        if(pNodeData == NULL)
        {
            CMDC_LOG_ERROR(("IDM_DestroyHashNode : SYSTEMUTIL_HASH_NodeGet Failed\n"));
            break;
        }

        /* Get the pointer to the Hash key */
        pTempHashKey = (uint8_t *)SYSTEMUTIL_HASH_NodeGetKey(pHashNode);

        /* Remove the node */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_Remove(gCmdcIdmanager.tSchema.tHashTable, pHashNode))
        {
            break;
        }


        if(NULL != pTempHashKey)
        {
            CMDC_FREE(pTempHashKey);
            pTempHashKey = NULL;
        }

        /* Now free what ever was assigned inside the node data */
        /* note : need to check if this needs to be done before node removal and detroy */
        if(NULL != pNodeData)
        {
            CMDC_FREE(pNodeData);
            pNodeData = NULL;
        }

        /* Destroy the node */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HASH_NodeDestroy(pHashNode))
        {
            CMDC_LOG_ERROR(("IDM_DestroyHashNode : SYSTEMUTIL_HASH_NodeDestroy Failed\n"));
            break;
        }

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;


}

/*********************************************************************************************
 *
 *  Function Name : IDM_ClearPCBits
 *  Description   : Clears Property collection bits
 *
 *  Parameters    : IN : uiIndx
 *
 *  Changes       :
 *  Returns       : void
 *
 *********************************************************************************************/
void IDM_ClearPCBits(uint32_t uiIndx)
{
    uint32_t i=0U,j=0U;

    CMDC_FN_ENTRY("IDM_ClearPCBits");

/* First clear the bits at the above determined indx for all Id's */
        for(i=0U; i<gCmdcIdmanager.tSchema.uiNumOfObjs; i++)
        {
            /* For the bit map in the object */
            PCM_ClrBit(gCmdcIdmanager.tSchema.pSchemaObjs[i].aPCBitMap,
                       uiIndx);

            for(j=0U; j<gCmdcIdmanager.tSchema.pSchemaObjs[i].uiNumProps; j++)
            {
                /* For the bit map in the property */
                PCM_ClrBit(gCmdcIdmanager.tSchema.pSchemaObjs[i].pPropertyList[j].aPCBitMap,
                           uiIndx);
            }

        }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);

}
/*********************************************************************************************
 *
 *  Function Name : IDM_FindPsetStr
 *  Description   : Finds the Pset String
 *
 *  Parameters    : IN : uiIndx , retType
 *                  OUT: pPsetId
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK        : SUCCESS
 *                  CMDC_API_STATUS_FAILED    : FAILURE
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_FindPsetStr(uint32_t uiIndx, uint8_t **pPsetStr, CMDC_API_Retrieval_Type_t retType)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiPsetIdSrv = CMDC_IDM_PSET_SRV_NOT_SUPPORTED;
    uint32_t uiPsetIdCnt = CMDC_IDM_PSET_NOT_SUPPORTED;

    CMDC_FN_ENTRY("IDM_FindPsetStr");

    switch(retType)
    {
        case CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST :
        {
            IDM_FindPsetId(uiIndx, &uiPsetIdSrv, CMDC_IDM_PSET_SRV_NOT_SUPPORTED, CMDC_IDM_PSET_SRV_VAL_END);
            IDM_FindPsetId(uiIndx, &uiPsetIdCnt, CMDC_IDM_PSET_NOT_SUPPORTED, CMDC_IDM_PSET_VAL_END);

            if(   (CMDC_IDM_PSET_SRV_NOT_SUPPORTED == uiPsetIdSrv)
               && (CMDC_IDM_PSET_NOT_SUPPORTED == uiPsetIdCnt))
            {
                CMDC_LOG_INFO(("No pset String to be appended"));
            }
            else if(uiPsetIdSrv > CMDC_IDM_PSET_SRV_NOT_SUPPORTED)
            {
                lStatus = IDM_LookupPsetStrFromSrvPsetId(uiPsetIdSrv,pPsetStr);
            }
            else
            {
                lStatus = IDM_LookupPsetStrFromPsetId(uiPsetIdCnt,pPsetStr);
            }
            break;
        }
        default :
        {
            IDM_FindPsetId(uiIndx, &uiPsetIdCnt, CMDC_IDM_PSET_NOT_SUPPORTED, CMDC_IDM_PSET_VAL_END);

            if(   (uiPsetIdCnt > CMDC_IDM_PSET_NOT_SUPPORTED)
               && (uiPsetIdCnt < CMDC_IDM_PSET_VAL_END) )
            {
                lStatus = IDM_LookupPsetStrFromPsetId(uiPsetIdCnt,pPsetStr);
            }
            else
            {
                CMDC_LOG_INFO(("No pset String to be appended"));
            }

            break;
        }

    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

/*********************************************************************************************
 *
 *  Function Name : IDM_FindPsetId
 *  Description   : Finds the Pset Id
 *
 *  Parameters    : IN : uiIndx
 *                  OUT: uiPsetIdSrv, uiPsetIdCnt
*
 *********************************************************************************************/

void IDM_FindPsetId(uint32_t uiIndx, uint32_t *pPsetId, uint32_t uiRangeStart, uint32_t uiRangeEnd)
{
    uint32_t i=0U,j=0U;
    uint32_t uiPsetId = uiRangeStart; /* Set to Default */

    CMDC_FN_ENTRY("IDM_FindPsetId");

    do
    {
/* Instead of iterating over all objects, we could optimize to */
/* only inspect the object needed since Prop Collection is always */
/* set w.r.t a particular top level object */

        for(i=0U; i<gCmdcIdmanager.tSchema.uiNumOfObjs; i++)
        {
            /* First see if the this prop collection deals with the object */
            /* If it doesnot, then no point going over the propeties, skip to next object */
            if(PCM_GetBit(gCmdcIdmanager.tSchema.pSchemaObjs[i].aPCBitMap,uiIndx) )
            {
                for(j=0U; j<gCmdcIdmanager.tSchema.pSchemaObjs[i].uiNumProps; j++)
                {
                    /* For the bit map in the property */
                    if( PCM_GetBit(gCmdcIdmanager.tSchema.pSchemaObjs[i].pPropertyList[j].aPCBitMap,uiIndx) )
                    {
                            uiPsetId = gCmdcIdmanager.tSchema.pSchemaObjs[i].pPropertyList[j].uiPset;

                        if( (uiPsetId <= uiRangeEnd) && (uiPsetId >= uiRangeStart) )
                        {
                            if(*pPsetId < uiPsetId)
                            {
                                *pPsetId = uiPsetId;
                            }
                        }

                    }
                }
            }
        }

    }while(0);

    CMDC_FN_EXIT(0);

}

/*********************************************************************************************
 *
 *  Function Name : IDM_LookupPsetStrFromPsetId
 *  Description   : Returns the pset string related to a pset id
 *
 *  Parameters    : IN : pPsetId
 *                  OUT: pPsetStr
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK        : SUCCESS
 *                  CMDC_API_STATUS_FAILED    : FAILURE
 *
 *********************************************************************************************/

SYSTEM_STATUS IDM_LookupPsetStrFromPsetId(uint32_t uiPsetId,uint8_t **pPsetStr)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    char **pCmdcIdmPsetStr;

    CMDC_FN_ENTRY("IDM_LookupPsetStrFromPsetId");

    *pPsetStr = NULL;

    if((uiPsetId > CMDC_IDM_PSET_NOT_SUPPORTED) && (uiPsetId < CMDC_IDM_PSET_VAL_END))
    {
        pCmdcIdmPsetStr = CMDC_Idm_Get_PsetStr();
        *pPsetStr =(uint8_t *)pCmdcIdmPsetStr[uiPsetId];
        uiStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : IDM_LookupPsetStrFromSrvPsetId
 *  Description   : Returns the pset string related to a pset id
 *
 *  Parameters    : IN : pPsetId
 *                  OUT: pPsetStr
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_OK        : SUCCESS
 *                  CMDC_API_STATUS_FAILED    : FAILURE
 *
 *********************************************************************************************/

SYSTEM_STATUS IDM_LookupPsetStrFromSrvPsetId(uint32_t uiPsetId,uint8_t **pPsetStr)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    char **pCmdcIdmPsetStr;

    CMDC_FN_ENTRY("IDM_LookupPsetStrFromSrvPsetId");

    *pPsetStr = NULL;

    if((uiPsetId > CMDC_IDM_PSET_SRV_NOT_SUPPORTED) && (uiPsetId < CMDC_IDM_PSET_SRV_VAL_END))
    {
        uiPsetId = uiPsetId - CMDC_IDM_PSET_SRV_NOT_SUPPORTED;
        pCmdcIdmPsetStr = CMDC_Idm_Get_PsetSrvStr();
        *pPsetStr =(uint8_t *)pCmdcIdmPsetStr[uiPsetId];
        uiStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_GetPSet
 *  Description   : Returns the pset group id to which a particular property belongs to
 *
 *  Parameters    : IN : pPsetId
 *
 *  Changes       :
 *  Returns       : uiRet
 *
 *********************************************************************************************/
uint32_t CMDC_IDM_GetPSet(uint32_t uiPropId)
{
    CMDC_IDMAN_SchemaElement_t tElement = {0U};
    uint32_t uiRet = CMDC_IDM_PSET_VAL_CONTENT_DEFAULT;

    CMDC_FN_ENTRY("CMDC_IDM_GetPSet");

    if(CMDC_API_STATUS_OK == IDM_GetInfoById(uiPropId, &tElement))
    {
        /* We do not care for the pset for an top level object by itsef */
        /* That top level object will only have a meaningful pset when  */
        /* within another object */
        /* For Ex: Media Obj by itself doesnot have a pset, but when    */
        /* within content, the same Media will have a pset              */
        if(tElement.uiType == CMDC_IDM_ELEMENT_TYPE_PROPERTY)
        {
            uiRet = ((CMDC_IDMAN_ObjProperty_t *)(tElement.pElement))->uiPset;
        }
    }

    CMDC_FN_EXIT(uiRet);

    return uiRet;

}

#if 0

/*********************************************************************************************
 *
 *  Function Name : CMDC_IDM_AddToSchema
 *  Description   : Given Object Name and Property Name, or just the Object Name,
 *                  , this will get their ID.
 *                  If either of them is not present in the schema/hashtable,
 *                  then an entry for the object and the property will be made
 *                  in the schema and the hash table and a pointer to the
 *                  object or to the property will be returned back.
 *
 *                  To Do:  modify such that a pointer to the object and the
 *                          property is returned instead of just the Id.
 *
 *  Parameters    : IN : pObjName, pPropName
 *                  OUT: pSchemaEl
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED  : ERROR case
 *                  CMDC_API_STATUS_OK      : Success
 *
 *********************************************************************************************/

SYSTEM_STATUS CMDC_IDM_AddToSchema(char *pObjName, char *pPropName, CMDC_IDMAN_SchemaElement_t *pInOutSchemaEl)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiId = 0U;
    CMDC_IDMAN_SchemaObj_t pObj = {0U};
    CMDC_IDMAN_ObjProperty_t pProp = {0U};
    CMDC_IDMAN_SchemaElement_t tSchemaEl = {0U};
    CMDC_IDMAN_SchemaElement_t *pSchemaEl = &tSchemaEl;
    CMDC_IDMAN_ObjProperty_t *pTmpProp = NULL;
    CMDC_API_Boolean_Type_t objAdded = CMDC_API_BOOLEAN_FALSE;
    CMDC_API_Boolean_Type_t propAdded = CMDC_API_BOOLEAN_FALSE;

    CMDC_FN_ENTRY("CMDC_IDM_GetInfoByName");


    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tIdmPcmMutex))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock\n"));
    }
    else
    {

        do
        {

            /* First try to get the Id */
            if( CMDC_API_STATUS_OK == IDM_GetIdFromHashTable( pObjName,
                                                            pPropName,
                                                            &uiId,
                                                            &(gCmdcIdmanager.tSchema.tHashTable)) )
            {
                /* Id is there so, get the Info */
                CMDC_LOG_INFO(("CMDC_API_STATUS_OK == IDM_GetIdFromHashTable(%s,%s)    uiId = %x\n",pObjName,pPropName,uiId));

                if( CMDC_API_STATUS_OK != IDM_GetInfoById(uiId, pSchemaEl) )
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                    break;
                }

                uiStatus = CMDC_API_STATUS_OK;

                break;
            }
            else
            {
                CMDC_LOG_INFO(("CMDC_API_STATUS_OK != IDM_GetIdFromHashTable(%s,%s)\n",pObjName,pPropName));
            }



    /* NOTE : Below will be executed only during addition to schema */
    /* If we have come here, it means Id not present, need to add it */

    /* First check if the Objet is there, if not add it */

            CMDC_LOG_INFO(("%s, %s  Not Present  NEED TO ADD \n",pObjName,pPropName));

            if( CMDC_API_STATUS_OK != IDM_GetIdFromHashTable( pObjName,
                                                             NULL,
                                                            &(pObj.uiObjId),
                                                            &(gCmdcIdmanager.tSchema.tHashTable)) )
            {
                CMDC_LOG_INFO(("Object is not present in the hash table %s\n",pObjName));

#if 1   /* Object is being added in this #if block */
                /* Fill the Object Details needed */
                pObj.pObjName = pObjName;

                /* First add to schema, this will return the Id */
                if(CMDC_API_STATUS_OK != IDM_AddObjToSchema(&(gCmdcIdmanager.tSchema), &pObj))
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_AddObjToSchema\n"));
                    break;
                }

                /* Obj name and Id now to be added to the hash table */
                if(CMDC_API_STATUS_OK != IDM_AddToHash(pObjName,NULL, pObj.uiObjId, &(gCmdcIdmanager.tSchema.tHashTable)) )
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_AddToHash\n"));
                    break;
                }

                objAdded = CMDC_API_BOOLEAN_TRUE;


#endif
            }
            else
            {
                CMDC_LOG_INFO(("%s Object is Present  Id -  \n",pObjName, pObj.uiObjId));
            }


            /* pObj.uiObjId would have been properly populated in either case */
            if( CMDC_API_STATUS_OK != IDM_GetInfoById(pObj.uiObjId, pSchemaEl) )
            {
                CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                break;
            }

            if(CMDC_API_BOOLEAN_TRUE == objAdded)
            {
                pInOutSchemaEl->pElement  = (CMDC_IDMAN_SchemaObj_t *)pSchemaEl->pElement;
                pInOutSchemaEl->uiType    = CMDC_IDM_ELEMENT_TYPE_OBJECT;

/* PLEASE NOTE: In this case when an object has been added, no neet to proceed further with the property */
                uiStatus = CMDC_API_STATUS_OK;
                break;
            }


            CMDC_LOG_INFO(("Calling IDM_GetInfoById %s Object  with pObj.uiObjId - %x\n",pObjName, pObj.uiObjId));


            /* Property also to be checked, if not present, need to add */

            if(NULL!=pPropName)
            {
                if(CMDC_API_STATUS_OK != IDM_GetIdFromHashTable( pObjName,
                                                               pPropName,
                                                               &(pProp.uiPropId),
                                                               &(gCmdcIdmanager.tSchema.tHashTable)))
                {
                    CMDC_LOG_INFO(("Property is not present in the hash table %s\n",pPropName));

#if 1   /* Property is being added in this #if block */
                    /* Fill the prop details needed */
                    pProp.pPropName = pPropName;


                    if(CMDC_API_STATUS_OK != IDM_AddPropToObject((CMDC_IDMAN_SchemaObj_t *)pSchemaEl->pElement, &pProp))
                    {
                        CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_AddPropToObject\n"));
                        break;
                    }

                    if(CMDC_API_STATUS_OK != IDM_AddToHash(pObjName, pPropName, pProp.uiPropId,&(gCmdcIdmanager.tSchema.tHashTable)))
                    {
                        CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_AddToHash\n"));
                        break;
                    }

                    propAdded = CMDC_API_BOOLEAN_TRUE;

#endif
                }


                /* pObj.uiPropId would have been properly populated in either case */
                if(CMDC_API_STATUS_OK != IDM_GetInfoById(pProp.uiPropId, pSchemaEl))
                {
                    CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != IDM_GetInfoById\n"));
                    break;
                }

                /* If the property has been added, we need to get the details from the caller */
                if( CMDC_API_BOOLEAN_TRUE == propAdded )
                {

                    pTmpProp = (CMDC_IDMAN_ObjProperty_t *)(pSchemaEl->pElement);

                    if( NULL != pInOutSchemaEl->pElement )
                    {
                        pTmpProp->uiActualId = ((CMDC_IDMAN_ObjProperty_t *)pInOutSchemaEl->pElement)->uiActualId;
                        pTmpProp->uiPset     = ((CMDC_IDMAN_ObjProperty_t *)pInOutSchemaEl->pElement)->uiPset;
                        pTmpProp->uiPropType = ((CMDC_IDMAN_ObjProperty_t *)pInOutSchemaEl->pElement)->uiPropType;
                        pTmpProp->uiPropStorageType = ((CMDC_IDMAN_ObjProperty_t *)pInOutSchemaEl->pElement)->uiPropStorageType;

                    }
                }

                /* Give back the pointer to the property */
                pInOutSchemaEl->pElement = pTmpProp;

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


/*********************************************************************************************
 *
 *  Function Name : IDM_GetSchemaObjByObjPropId
 *  Description   : Given a Property, if its of Object, return the pointer to
 *                  that object.
 *
 *  Parameters    : IN : pProp
 *                  OUT: pObj
 *
 *  Changes       :
 *  Returns       : CMDC_API_STATUS_FAILED : Error
 *                  CMDC_API_STATUS_OK     : Success

 *********************************************************************************************/
SYSTEM_STATUS IDM_GetSchemaObjByObjPropId(CMDC_IDMAN_ObjProperty_t *pProp, CMDC_IDMAN_SchemaObj_t **pObj)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiObjId = CMDC_IDM_INVALID_PROP_ID;

    pProp = pProp; /* MISRA */

    do
    {
        if( pProp->uiPropStorageType != CMDC_PARAM_DATATYPE_OBJECT )
        {
            /* Property is not an object */
            break;
        }

        /* Take the property name and see if there is also an object in the hash table by that name */
        if(CMDC_API_STATUS_OK != IDM_GetIdFromHashTable(pProp->pPropName,
                                                        NULL,
                                                        &uiObjId,
                                                        &(gCmdcIdmanager.tSchema.tHashTable)))
        {
            /* This prop is not an object */
            break;
        }


        /* This property is an object. So get that. */
        if(CMDC_API_STATUS_OK != IDM_GetObjInfoById(uiObjId, pObj))
        {

            break;

        }

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);


    return uiStatus;
}


/*********************************************************************************************
 *
 *  Function Name : IDM_AddPropToObject
 *  Description   : Adds a given prop to the object in the schema and returns the
 *                  appropriate propId.
 *                  Note : Its assumed in the function that the object and the
 *                  schema exist and that the given proerpty does not exist.
 *
 *  Parameters    : IN/OUT  : pProp
 *                  IN      : pObj
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/

SYSTEM_STATUS IDM_AddPropToObject(CMDC_IDMAN_SchemaObj_t *pObj, CMDC_IDMAN_ObjProperty_t *pProp)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_ObjProperty_t *pNewPropList = NULL;
    uint32_t uiNewIndx = 0U;

    CMDC_FN_ENTRY("IDM_AddPropToObject");

    do
    {
        /* If we got here, it means that the property was not present, so add it */
        /* Form the new List */
        uiNewIndx = pObj->uiNumProps;
        pNewPropList = (CMDC_IDMAN_ObjProperty_t *)CMDC_MALLOC( ((pObj->uiNumProps + 1U)*sizeof(CMDC_IDMAN_ObjProperty_t)));

        if(NULL==pNewPropList)
        {
            break;
        }

        /* Copy the property list to the new property List */
        /* Note: Each property name allocated earlier would be used here */
        /* without anu fresh allocations. */
        memcpy(pNewPropList,
               pObj->pPropertyList,
               (size_t)((pObj->uiNumProps)*(sizeof(CMDC_IDMAN_ObjProperty_t))) );


        /* Add the new property to the new List at the very end */
        /* Alloc mem for the Name */
        pNewPropList[uiNewIndx].pPropName = (char *)CMDC_MALLOC((strlen(pProp->pPropName) + 1U));

        if( NULL == pNewPropList[uiNewIndx].pPropName)
        {
            /* pNewPropList can be NULL at this point, so not checking */
            CMDC_FREE(pNewPropList);
            break;
        }
        strcpy(pNewPropList[uiNewIndx].pPropName, pProp->pPropName);


        pProp->uiPropId = CMDC_API_CREATE_ID(CMDC_API_GET_OBJECT_ID(pObj->uiObjId), (uiNewIndx + 1U));
        pNewPropList[uiNewIndx].uiPropId = pProp->uiPropId;

        CMDC_LOG_INFO(("IMPORTANT   ---->>>   pProp->uiPropId = %x\n",pProp->uiPropId));

        pNewPropList[uiNewIndx].uiPropType = pProp->uiPropType;
        pNewPropList[uiNewIndx].uiPropStorageType =pProp->uiPropStorageType;
        pNewPropList[uiNewIndx].uiPset = pProp->uiPset;
        pNewPropList[uiNewIndx].uDefaultVal = pProp->uDefaultVal;
        pNewPropList[uiNewIndx].uMaxVal = pProp->uMaxVal;
        pNewPropList[uiNewIndx].uMinVal = pProp->uMinVal;

        /* Free the old Prop List */
        /* Note : Donot free the pPropName for each property as that same */
        /* memory is now being referenced from the new property list properties*/
        /* just freeing the old property list is enough */
        if( NULL != pObj->pPropertyList )
        {
            /* Free the list itself */
            CMDC_FREE(pObj->pPropertyList);
        }

        /* Update the object with the new property list */
        pObj->pPropertyList = pNewPropList;

        /* Update the num props for the object */
        pObj->uiNumProps++;

        uiStatus = CMDC_API_STATUS_OK;

    }while(0);


    CMDC_FN_EXIT(uiStatus);

    return uiStatus;
}

/*********************************************************************************************
 *
 *  Function Name : IDM_AddObjToSchema
 *  Description   : Adds a given object to the schema and returns the Id
 *                  Should have confirmed if the object is already present or not
 *                  before calling this.
 *
 *  Parameters    : IN/OUT  : pObj
 *                  IN      : pschema
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATU_NOT_OK : Error
 *                  CMDC_API_STATUS_OK    : Success
 *
 *********************************************************************************************/
SYSTEM_STATUS IDM_AddObjToSchema(CMDC_IDMAN_ResponseSchema_t *pSchema,
                                 CMDC_IDMAN_SchemaObj_t *pObj)
{

    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaObj_t *newObjectList = NULL;
    uint32_t uiNewIndx = 0U;

    CMDC_FN_ENTRY("IDM_AddObjToSchema");

    do
    {

        /* make a copy of the old object list into the new obj list */
        newObjectList = (CMDC_IDMAN_SchemaObj_t *)CMDC_MALLOC((pSchema->uiNumOfObjs+1U)*sizeof(CMDC_IDMAN_SchemaObj_t));

        uiNewIndx = pSchema->uiNumOfObjs;

        if(NULL==newObjectList)
        {
            break;
        }

        memcpy( newObjectList,
                pSchema->pSchemaObjs,
                (size_t)(pSchema->uiNumOfObjs)*sizeof(CMDC_IDMAN_SchemaObj_t));


        /* In the new object, allocate memory to hold the object name */
        newObjectList[uiNewIndx].pObjName  = (char *)CMDC_MALLOC(strlen(pObj->pObjName) + 1U);
        if(NULL== newObjectList[uiNewIndx].pObjName )
        {
            /* newObjectList cant be NULL as weve done that check above */
            CMDC_FREE(newObjectList);
            break;
        }
        strcpy(newObjectList[uiNewIndx].pObjName, pObj->pObjName);

        pObj->uiObjId = CMDC_API_CREATE_ID( (uiNewIndx + 1U), 0U);
        newObjectList[uiNewIndx].uiObjId = pObj->uiObjId;

        CMDC_LOG_INFO(("IMPORTANT   ---->>>   pObj->uiObjId = %x\n",pObj->uiObjId));

        newObjectList[pSchema->uiNumOfObjs].pPropertyList = pObj->pPropertyList;
        newObjectList[pSchema->uiNumOfObjs].uiNumProps = pObj->uiNumProps;


        /* Freeing the old Object List of this schema if any */
        if(NULL != pSchema->pSchemaObjs)
        {
            CMDC_FREE(pSchema->pSchemaObjs);
        }

        pSchema->pSchemaObjs = newObjectList;
        pSchema->uiNumOfObjs++;

        uiStatus = CMDC_API_STATUS_OK;


    }while(0);

    CMDC_FN_EXIT(uiStatus);

    return uiStatus;

}

#endif

#if 0
void printSchemaEl(CMDC_IDMAN_SchemaElement_t *pSchemaEl,uint32_t *Id)
{

    CMDC_IDMAN_SchemaObj_t *pObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pProp = NULL;


    if(NULL == pSchemaEl)
    {
        printf("ERROR -- %s,%d :: NULL == pSchemaEl\n",__FUNCTION__,__LINE__);
        return;
    }

    if(pSchemaEl->uiType == CMDC_IDM_ELEMENT_TYPE_OBJECT)
    {

        pObj = (CMDC_IDMAN_SchemaObj_t *)pSchemaEl->pElement;
        *Id = pObj->uiObjId;
        printf("Object Id = %x\n",pObj->uiObjId);
    }
    else if(pSchemaEl->uiType == CMDC_IDM_ELEMENT_TYPE_PROPERTY)
    {
        pProp = (CMDC_IDMAN_ObjProperty_t *)pSchemaEl->pElement;
        *Id = pProp->uiPropId;
        printf("Property Id = %x\n",pProp->uiPropId);
    }
    else
    {
        printf("ERROR -- %s,%d  \n",__FUNCTION__,__LINE__);
    }

    return;

}

void test_v2_cmdc_idman(void)
{

#define CMDC_IDM_TEST_NUM_OBJS      (5)
#define CMDC_IDM_TEST_NUM_PROPS     (5)

    SYSTEM_STATUS  status;
    uint32_t i = 0, j = 0, k = 0;
    char *pObjName[CMDC_IDM_TEST_NUM_OBJS]      = { "NewObj1", "NewObj2","NewObj3","NewObj4","NewObj5"};
    char *pPropName[CMDC_IDM_TEST_NUM_PROPS]    = { "NewProp1","NewProp2","NewProp3","NewProp4","NewProp5"};
    uint32_t pID[CMDC_IDM_TEST_NUM_OBJS*(CMDC_IDM_TEST_NUM_PROPS+1)] = {0};
    CMDC_IDMAN_SchemaElement_t pSchemaEl = {0};

    status = CMDC_API_Init();

    for(i=0;i<CMDC_IDM_TEST_NUM_OBJS;i++,k++)
    {
        printf("Adding Object  - %s\n",pObjName[i]);

        CMDC_IDM_GetInfoByName(pObjName[i], NULL, &pSchemaEl);
        printSchemaEl(&pSchemaEl,&pID[k]);

        memset(&pSchemaEl, 0 , sizeof(CMDC_IDMAN_SchemaElement_t));

        for(j=0;j<CMDC_IDM_TEST_NUM_PROPS;j++,k++)
        {
            CMDC_IDM_GetInfoByName(pObjName[i], pPropName[j], &pSchemaEl);
            printSchemaEl(&pSchemaEl,&pID[k]);
            memset(&pSchemaEl, 0 , sizeof(CMDC_IDMAN_SchemaElement_t));
        }
    }




    for(i=0;i<k;i++)
    {

    printf("%x\n",pID[i]);
#if 0
        CMDC_IDM_GetInfoById(&pSchemaEl, pID[i] );
        printSchemaEl(&pSchemaEl,&pID[i]);
        memset(&pSchemaEl, 0 , sizeof(CMDC_IDMAN_SchemaElement_t));
#endif

    }

    /*Test this after after IDM testing is done */
    /*status = CMDC_API_Create_PropertyId("content","parentalRating",&propID[7]);*/

    /*status = CMDC_API_Create_PropertyId("content","episodeTitle",&propIDs[7]);*/
}

#endif

