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

#ifndef _CMDC_IDMAN_INTERNAL_H
#define _CMDC_IDMAN_INTERNAL_H


/*!< @brief structure representing the entire cmdc schema w.r.t the cmdc server response */
typedef struct _CMDC_IDMAN_ResponseSchema_t
{
    uint32_t    uiSchemaOffset;         /*!< @brief the first Object Id in this schema */
    uint32_t    uiNumOfObjs;            /*!< @brief total number of objects in the schema */
    CMDC_IDMAN_SchemaObj_t *pSchemaObjs; /*!< @brief list of objects in the schema */
    SYSTEMUTIL_HASH_Table_t     tHashTable; /*!< @brief hash table related to this instance of the schema */
}CMDC_IDMAN_ResponseSchema_t;


/*!< @brief the node that will go into the hash table. */
/*!< @brief {ObjectName, PropertyName} to ID mapping is searched using a hash table. */
typedef struct _CMDC_IDMAN_HashTableNode_t
{
    uint32_t    uiPropId;       /*!< @brief holds the Property ID as defubed ub tge cmdc api file */
}CMDC_IDMAN_HashTableNode_t;

/*!< @brief master structure to control idmanager module - singleton pattern   */
typedef struct cmdc_idmanager
{
    CMDC_IDMAN_ResponseSchema_t             tSchema;       /*!< @brief schema instance to hold obj and prop additions */
    SYSTEMUTIL_HASH_CompareFunc_t           pHashCompareFn; /*!< @brief Funtion to compare two nodes */
    SYSTEMUTIL_HASH_KeyComputationFunc_t    pHashComputeFn; /*!< @brief Funtion to compute the hash value */
}CMDC_IDMANAGER;


SYSTEM_STATUS IDM_AddToHash(const char *pObjName,
                            const char *pPropName,
                            uint32_t uiPropId,
                            const SYSTEMUTIL_HASH_Table_t *pHashTable);

SYSTEM_STATUS IDM_DeleteHashNode(SYSTEMUTIL_HASH_Node_t pHashNode);

SYSTEM_STATUS IDM_CreateHashNode(const char *pObjName,
                                 const char *pPropName,
                                 uint32_t uiPropId,
                                 SYSTEMUTIL_HASH_Node_t *pHashNode);

SYSTEM_STATUS IDM_GetIdFromHashTable(const char *pObjName,
                                     const char *pPropName,
                                     uint32_t *pId,
                                     const SYSTEMUTIL_HASH_Table_t *pHashTable);

SYSTEM_STATUS IDM_InitHashTable(SYSTEMUTIL_HASH_Table_t *pHashTable,
                                SYSTEMUTIL_HASH_CompareFunc_t pHashCompareFn,
                                SYSTEMUTIL_HASH_KeyComputationFunc_t pHashComputeFn);

SYSTEM_STATUS IDM_TermHashTable(SYSTEMUTIL_HASH_Table_t *pHashTable);

SYSTEM_STATUS IDM_PopulateSchema(CMDC_IDMAN_ResponseSchema_t *pNewSchema,
                                 const CMDC_IDMAN_ResponseSchema_t *pOldSchema);

SYSTEM_STATUS IDM_AddToSchema(CMDC_IDMAN_SchemaObj_t *pObj,
                              CMDC_IDMAN_ObjProperty_t *pProp,
                              CMDC_IDMAN_ResponseSchema_t *pSchema);

SYSTEM_STATUS IDM_GetObjInfoById(uint32_t uiId, CMDC_IDMAN_SchemaObj_t **pSchemaObj);

SYSTEM_STATUS IDM_GetObjInfoFromSchemaById(const CMDC_IDMAN_ResponseSchema_t *pSchema,
                                           uint32_t uiId,
                                           CMDC_IDMAN_SchemaObj_t **pSchemaObj);


SYSTEM_STATUS IDM_GetPropInfoFromObjectById(const CMDC_IDMAN_SchemaObj_t *pSchemaObj,
                                            uint32_t uiId,
                                            CMDC_IDMAN_ObjProperty_t **pObjProp);


SYSTEM_STATUS IDM_GetInfoById(uint32_t uiId, CMDC_IDMAN_SchemaElement_t *pElement);

SYSTEM_STATUS IDM_GetInfoFromSchemaById(const CMDC_IDMAN_ResponseSchema_t *pSchema,
                                        uint32_t uiId,
                                        CMDC_IDMAN_SchemaElement_t *pElement);

void IDM_ClearPCBits(uint32_t uiIndx);

SYSTEM_STATUS IDM_FindPsetStr(uint32_t uiIndx, uint8_t **pPsetStr, CMDC_API_Retrieval_Type_t retType);

SYSTEM_STATUS IDM_LookupPsetStrFromPsetId(uint32_t uiPsetId,uint8_t **pPsetStr);

SYSTEM_STATUS IDM_LookupPsetStrFromSrvPsetId(uint32_t uiPsetId,uint8_t **pPsetStr);

SYSTEM_STATUS IDM_FreeSchema(CMDC_IDMAN_ResponseSchema_t *pSchema);

SYSTEM_STATUS IDM_DestroyHashNode(const char *pHashKey);

void IDM_FindPsetId(uint32_t uiIndx, uint32_t *uiPsetId, uint32_t uiRangeStart, uint32_t uiRangeEnd);

#if 0
SYSTEM_STATUS IDM_GetSchemaObjByObjPropId(CMDC_IDMAN_ObjProperty_t *pProp, CMDC_IDMAN_SchemaObj_t **pObj);

SYSTEM_STATUS IDM_AddPropToObject(CMDC_IDMAN_SchemaObj_t *pObj, CMDC_IDMAN_ObjProperty_t *pProp);

SYSTEM_STATUS IDM_AddObjToSchema(CMDC_IDMAN_ResponseSchema_t *pSchema,
                                 CMDC_IDMAN_SchemaObj_t *pObj);
#endif

#endif
