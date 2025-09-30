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

#ifndef _CMDC_IDMANAGER_PCM_H
#define _CMDC_IDMANAGER_PCM_H

#define CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_COMPLETE              (0U)
#define CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_PARTIAL               (1U)
#define CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_FAILED                (2U)

#define CMDC_PCM_PROPERTIES_MARKED_NONE          (0U)
#define CMDC_PCM_PROPERTIES_MARKED_ALL           (0xFFFFFFFFU)

#define CMDC_PCM_MAX_COLLECTIONS        (64)
#define CMDC_PCM_BITMAP_SIZE            (CMDC_PCM_MAX_COLLECTIONS/8)
#define CMDC_PCM_MAX_BIT_LIMIT          ((CMDC_PCM_BITMAP_SIZE * 8)-1)

typedef uint32_t CMDC_PSET_ID;

typedef struct
{
    uint32_t    uiNumProps;
    uint32_t    uBitMapIndx;
    CMDC_API_Client_Handle  tClntHdl;
}CMDC_PCM_PropCollection_t;



#define CMDC_IDM_INVALID_PROP_ID    (0x00U)

/*!< @brief CJson Native Types */
#define CMDC_IDM_PROP_TYPE_BOOLEAN          (1U)
#define CMDC_IDM_PROP_TYPE_INT              (2U)
#define CMDC_IDM_PROP_TYPE_DOUBLE_INT       (3U)
#define CMDC_IDM_PROP_TYPE_STRING           (4U)
#define CMDC_IDM_PROP_TYPE_ARRAY            (5U)
#define CMDC_IDM_PROP_TYPE_OBJECT           (6U)
#define CMDC_IDM_PROP_TYPE_UNSIGNED_CHAR    (7U)
#define CMDC_IDM_PROP_TYPE_DYNAMIC_OBJECT   (8U)
#define CMDC_IDM_PROP_TYPE_DYNAMIC_STRING   (9U)
#define CMDC_IDM_PROP_TYPE_DYNAMIC_INT      (10U)





/*!< @brief Schema Element Types */
#define CMDC_IDM_ELEMENT_TYPE_PROPERTY  (1U)
#define CMDC_IDM_ELEMENT_TYPE_OBJECT    (2U)

#define CMDC_PROPERTY_COLLECTION_OFFSET     0x01U


typedef enum
{
    CMDC_IDM_BOOLEAN_UNDEF = -1,    /*!< @brief Undefined value */
    CMDC_IDM_BOOLEAN_FALSE,         /*!< @brief False Boolean value */
    CMDC_IDM_BOOLEAN_TRUE,          /*!< @brief True Boolean value */
}CMDC_IDM_Boolean_Type_t;


/*!< @brief structure representing a property field or an object in the cmdc server response */
typedef struct
{
    uint32_t    uiType;     /*!< @brief type indicating the element type. Schema Object or Object Property */
    void        *pElement;  /*!< @brief pointer to the object */

}CMDC_IDMAN_SchemaElement_t;

/*!< @brief to hold the value of a property */
typedef union
{
    uint32_t                uiIntVal;       /*!< @brief holds the integer val */
    char                    *pStringVal;    /*!< @brief holds the String  val */
    CMDC_IDM_Boolean_Type_t bBoolVal;       /*!< @brief holds the boolean val */
}CMDC_IDMAN_ObjPropValue;


/*!< @brief structure representing a property field in the cmdc server response */
typedef struct
{
    uint32_t    uiPropId;           /*!< @brief property Id as defined in the cmdc api file */
    char        *pPropName;         /*!< @brief property Name expected from the server */
    uint8_t     aPCBitMap[CMDC_PCM_BITMAP_SIZE]; /*!< @brief Bit map for prop collections. One bit per Prop Collection */
    uint32_t    uiPropType;         /*!< @brief property type ex:- int, string, boolean */
    uint32_t    uiPropStorageType;  /*!< @brief indicates the type in which this field should be stored */
    uint32_t    uiPset;             /*!< @brief indicates the min pset group */
    uint32_t    uiActualId;         /*!< @bried actual object Id if this prop is an object. This provides the indirection needed for aliasing */
    CMDC_IDMAN_ObjPropValue uDefaultVal;    /*!< @brief default value for this field */
    CMDC_IDMAN_ObjPropValue uMinVal;        /*!< @brief minimum value for this field */
    CMDC_IDMAN_ObjPropValue uMaxVal;        /*!< @brief maximum value for this field */
}CMDC_IDMAN_ObjProperty_t;


/*!< @brief structure representing the entire cmdc schema w.r.t the cmdc server response */
typedef struct
{
    uint32_t    uiObjId;        /*!< @brief Object Id as defined in the cmdc api file */
    char        *pObjName;      /*!< @brief Object Name expected from the server */
    uint8_t     aPCBitMap[CMDC_PCM_BITMAP_SIZE];    /*!< @brief Bit map for prop collections. One bit per Prop Collection */
    uint32_t    uiNumProps;    /*!< @brief numberof properties composing this object */
    CMDC_IDMAN_ObjProperty_t *pPropertyList;    /*!< @brief list of properties composing this object */
}CMDC_IDMAN_SchemaObj_t;


/*!
 * @brief
 *  Initialize CMDC ID Manager
 *  This should be called before any call to ID Manager is made.
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_IDM_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_IDM_Init() failed
 */
SYSTEM_STATUS CMDC_IDM_Init(void);

/*!
* @brief
*  Terminate the CMDC ID Manager
*  This should be called to terminate the IDMan
*
* @retval  CMDC_API_STATUS_OK   if successful
* @retval  CMDC_API_STATUS_FAILED if failed
*/
SYSTEM_STATUS CMDC_IDM_Terminate(void);


 /*!
 * @brief
 * Based on the uiId, either the Object or the Property will be returned
 * within the pElement.
 * @param[in]
 * uiId
 * @param[out]
 * pSchemaElement
 *
 *
 * @retval CMDC_API_STATUS_OK
 */

 SYSTEM_STATUS CMDC_IDM_GetInfoById(CMDC_IDMAN_SchemaElement_t *pSchemaElement, uint32_t uiId);


/*!
 * @brief
 * Incase the object or the property within this object is present,
 * this will return their ID's. If only pObjName is given will
 * return the details of the object.
 * If both pObjName and pPropName are present, then will return
 * the details of that property.
 *
 *
 * @param[in]
 * pObjName     - Object name.
 * pPropName    - Property name.
 *
 * @param[out]
 * pSchemaEl     - Object/Property info.
 *
 *
 * @retval CMDC_API_STATUS_OK.
 * @retval CMDC_API_STATUS_FAILED */

SYSTEM_STATUS CMDC_IDM_GetInfoByName(const char *pObjName, const char *pPropName, CMDC_IDMAN_SchemaElement_t *pSchemaEl);



 /** @cond PUBLIC_API */
 /*!
 * @brief
 * Given uiId, which is a property ID and that property being of type DynamicObject,
 * return the pointer to the list of dynamic properties.
 *
 * @param[in]
 * uiId     - Property Id.
 *
 * @param[out]
 * pProps     - array of Dynamic Properties.
 * numProps   - number of properties in the array
 *
 *
 * @retval CMDC_API_STATUS_OK.
 * @retval CMDC_API_STATUS_FAILED */

SYSTEM_STATUS CMDC_IDM_GetDynamicPropertyListById( uint32_t uiId, CMDC_IDMAN_ObjProperty_t **pProps, uint32_t *numProps);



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
                                                CMDC_API_PropertyCollection_Handle *pPropCollectionHandle );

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
 * retType - Retrieval Type
 *
 * @param[out]
 * pPsetId - pset_id mapped to the list of the properties in the propCollectionHandle
 *
 *
 * @retval CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_COMPLETE -    if mapping of all of the properties in tPropCollectionHandle  to CMDC Property Set is successful.
 * @retval CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_PARTIAL -    if mapping of few of the properties in tPropCollectionHandle  to CMDC Property Set is successful.
 * @retval CMDC_PCM_STATUS_PROPERTIES_FOUND_IN_PSET_FAILED - if none of the properties in tPropCollectionHandle is mapped to CMDC Property Set. */

SYSTEM_STATUS CMDC_PCM_FindPsetStr(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                   uint8_t **pPsetStr,
                                   CMDC_API_Retrieval_Type_t retType);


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
                                        CMDC_API_Boolean_Type_t *pMarked);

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
                                             uint32_t *uiNumProps);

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

SYSTEM_STATUS CMDC_PCM_DestroyPropertyCollection(CMDC_API_PropertyCollection_Handle tPropCollectionHandle);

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

SYSTEM_STATUS CMDC_PCM_DestroyClientsPropertyCollection(CMDC_API_Client_Handle tClientHandle);

/** @endcond */



/*!
 * @brief
 * Gets the Pset id for the property.
 *
 * @param[in]
 * uiPropId - the property Id for which the query is being made.
 *
 * @param[out]
 *
 *
 * @retval uint32_t - the pset id to be used to get this property */
uint32_t CMDC_IDM_GetPSet(uint32_t uiPropId);


SYSTEM_STATUS CMDC_IDM_GetRespObjSchemaByRetType(const CMDC_Request_Data_Instance *pReqDataInfo, CMDC_IDMAN_SchemaElement_t *pSchemaElement);

/*!
 * @brief
 * Set bit number indx in the char array ptr
 *
 *
 * @param[in]
 * ptr - pointer to char array
 * indx - bit position
 *
 * @param[out]
 *
 *
 * @retval void */

void PCM_SetBit(uint8_t *ptr, uint32_t indx);


/*!
 * @brief
 * Clear bit number indx in the char array ptr
 *
 *
 * @param[in]
 * ptr - pointer to char array
 * indx - bit position
 *
 * @param[out]
 *
 *
 * @retval void */
void PCM_ClrBit(uint8_t *ptr, uint32_t indx);

/*!
 * @brief
 * Get bit number indx in the char array ptr
 *
 *
 * @param[in]
 * ptr - pointer to char array
 * indx - bit position
 *
 * @param[out]
 *
 *
 * @retval char 1 if bit is set, 0 if its cleared */

char PCM_GetBit(const uint8_t *ptr, uint32_t indx);

#if 0

/*!
 * @brief
 * Incase the object or the property within this object is present,
 * this will return their ID's
 * OR
 * If not present, this can add an object or a property to the schema.
 *
 * Will update the ID in the respective structures in both the cases.
 * If omly pObj is given, then the above (get or add) will be done
 * only for that object based on whether the object is present in the
 * schema or not.
 * If pObj and pProp are given and if pObj is present, then pProp is
 * added to the schema.
 * If both pObj and pProp are not present, then only the pObj is added.
 * If both are present, then their info is returned.
 *
 * @param[in]
 * pObjName     - Object name.
 * pPropName    - Property name.
 *
 * @param[out]
 * pInOutSchemaEl     - Object/Property info.
 *
 *
 * @retval CMDC_API_STATUS_OK.
 * @retval CMDC_API_STATUS_FAILED */

SYSTEM_STATUS CMDC_IDM_AddToSchema(char *pObjName, char *pPropName, CMDC_IDMAN_SchemaElement_t *pInOutSchemaEl);

#endif

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_IDMANAGER_H */

