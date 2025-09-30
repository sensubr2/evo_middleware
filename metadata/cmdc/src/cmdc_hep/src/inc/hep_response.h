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
#ifndef _HEP_RESPONSE_H
#define _HEP_RESPONSE_H

#include <system_common.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_api_common.h"
#include "hep_response_pb_buffer.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define CMDC_HEP_RESPONSE_DEFAULT_PROPERTIES                    15U

#define CMDC_HEP_RESPONSE_IS_ARR_VALID                          1U
#define CMDC_HEP_RESPONSE_IS_ARR_NOT_VALID                      0U

#define CMDC_HEP_RESPONSE_IS_ARR_ELEM_TRUE      1U
#define CMDC_HEP_RESPONSE_IS_ARR_ELEM_FALSE     0U

#define CMDC_HEP_INVALID_PROP_ID                                (0x00U)

#define CMDC_HEP_MAX_ENUM_VALUE                  (5)

typedef uint32_t CMDC_HEP_property_id_t;

typedef struct _CMDC_HEP_Prop_Data
{
    CMDC_HEP_property_id_t  uiPropId;       /*@brief looks redundant but safe to be there- if we are getting the prop_id and obj handle from application.And if we index the arr */
    uint16_t            usType;         /*@brief Type of the data - SYSTEMLOCATOR, SYSTEMSTRING, DEFAULT(int, char*,double)*/
    uint16_t            usNumOfElem;    /*@brief size of the buffer */
    void                *data;          /*@brief the property data */
}CMDC_HEP_Prop_Data_t;

typedef struct _CMDC_HEP_Prop_Arr
{
    uint32_t          iTotalElem; /*@brief Total number of array element */
    CMDC_HEP_Prop_Data_t *pPropBag;  /*@brief properties only for that object, If there are more properties could be hashed with index */
}CMDC_HEP_Prop_Arr_t;

/* CMDC_HEP_Response_Data_t structure contains three pointers to struct _HEP_Response_Data.
An example to explain role of each.

Sample purchase option response : 

    {
        "purchaseInfo" : [
                            {
                                properties
                                "purchaseOption": {
                                                      properties
                                                  }
                            },

                            {
                                properties
                            },

                            {
                                properties
                            }
                         ]
    }

Then, if THIS(CMDC_HEP_Response_Data_t structure) is root object(Top level response object),
THIS.pSubLevelObj points to purchaseInfo object
THIS.pNextArrElmt points to NULL;since it is not an array
THIS.pSingleObject points to NULL(Since this does not have properties).

if THIS the purchaseInfo object,
THIS.pSubLevelObj points to NULL;since purchaseInfo does not have peer object
THIS.pNextArrElmt is pointer to purchaseInfo object 1(first object in array of 3)
THIS.pSingleObject points to NULL since it is an array.
Above THIS is like a holder.

if THIS is purchaseInfo object 1,
THIS.pSubLevelObj points to purchaseOption object
THIS.pNextArrElmt points to the next object in array of purchaseInfo
THIS.pSingleObject points to NULL since it is an array.

if THIS is purchaseInfo object 3,
THIS.pSubLevelObj points to NULL,since no child objects within this array object.
THIS.pNextArrElmt points to NULL,as it is last array object
THIS.pSingleObject points to NULL since it is an array.

if THIS is the purchaseOption object,
THIS.pSubLevelObj points to NULL;since purchaseInfo does not have peer object
THIS.pNextArrElmt points NULL;since it is not an array
THIS.pSingleObject points to purchaseOption object that contains property bag.
Above THIS is like a holder

*/

typedef struct _CMDC_HEP_Response_Data
{
    struct _CMDC_HEP_Response_Data      *pSubLevelObj;
    struct _CMDC_HEP_Response_Data      *pNextArrElmt;
    CMDC_HEP_property_id_t               propId;                     /*@brief the id to identify the object */
    CMDC_HEP_property_id_t               actualObjId;                /*@brief the id to identify the actual object */
    uint8_t                         isArr;                      /*@brief the id to identify the Arr */
    CMDC_HEP_Prop_Arr_t                 *pPropList;                 /*@brief properties only for that object, If there are more properties could be hashed with index */
    struct _CMDC_HEP_Response_Data      *pSingleObject;             
}CMDC_HEP_Response_Data_t;

typedef struct _CMDC_HEP_Response_Node
{
    CMDC_HEP_API_ObjectHandle_t              responseHandle;          /*!< @brief Handle of the response */
    CMDC_HEP_API_ClientHandle_t              clientHdl;               /*!< @brief Client handle assoicated with the response */
    bool                                     isParamBag;              /*!< @brief indicates if response is decoded as param bag based or use case based */
    CMDC_HEP_Response_Buffer_Manager_Head_t  *pResponseBufferHead;    /*!< @brief The response buffer head */
}CMDC_HEP_Response_Node_t;

typedef CMDC_HEP_Response_Data_t* (*CMDC_HEP_DECODEOBJECT)(const void                       *jsonObject,
                                                           CMDC_HEP_property_id_t          objId,
                                                           CMDC_HEP_property_id_t          actualObjId);

typedef struct _CMDC_HEP_Object_Num_Props
{
    CMDC_HEP_property_id_t   uiObjectId;
    uint16_t            usNumOfProps;
}CMDC_HEP_Object_Num_Props_t;

typedef struct _CMDC_HEP_Param_Enum_Value_Mapping
{
    uint32_t uiPropId;                      /*!< @brief Property Id*/
    uint32_t uiNumPropStr;                 /*!< @brief uiNumPropStr, num of valid props strings in the array below */
    struct
    {
        uint32_t uiEnumValue;               /*!< @brief the Enum value for the propert stringvalue */
        uint8_t  *pStr;                     /*!< @brief the string assoicated with the bit map value */
    }mapping[CMDC_HEP_MAX_ENUM_VALUE];
}CMDC_HEP_Param_Enum_Value_Mapping_t;


SYSTEM_STATUS   CMDC_HEP_decode_authorisation_Response(const void *jsonObject,
                                              CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                              CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse);

SYSTEM_STATUS   CMDC_HEP_decode_purchaseTransaction_Response(const void *jsonObject,
                                                    CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                    CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse);

SYSTEM_STATUS   CMDC_HEP_decode_purchaseHistory_Response(const void *jsonObject,
                                                    const CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                                    CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse);

SYSTEM_STATUS   CMDC_HEP_decode_viewedEvent_Response(const void *jsonObject,
                                              CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                              CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse);

/*
* This function allocates memory for CMDC_HEP_Response_Data_t structure
* It also intializes its corresponsding structure members
*/
CMDC_HEP_Response_Data_t *CMDC_HEP_Response_Data_Allocate_Init_Node(void);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseInfo_object(const void *jsonObject,
                                           CMDC_HEP_property_id_t          objId,
                                           CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_item_object(const void *jsonObject,
                                           CMDC_HEP_property_id_t          objId,
                                           CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseOptions_object(const void *jsonObject,
                                                      CMDC_HEP_property_id_t          objId,
                                                      CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_bundleReselect_object(const void *jsonObject,
                                                     CMDC_HEP_property_id_t          objId,
                                                     CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_swapOffer_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_newBundle_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_monetary_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_offerToReselect(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_offerToSwap(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_childOffer(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchase_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

SYSTEM_STATUS   CMDC_HEP_decode_purchaceOption_Response(const void *jsonObject,
                                               CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                               CMDC_HEP_API_NotifyResponse_t  *pNotifyResponse);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseHistory_recordObject(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseDeviceInfo_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

											   
CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseBundleOffer_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadata_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadataExtended_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchaseMetadataExtendedProperty_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

CMDC_HEP_Response_Data_t *   CMDC_HEP_decode_purchasePaymentInfo_object(const void *jsonObject,
                                               CMDC_HEP_property_id_t          objId,
                                               CMDC_HEP_property_id_t          actualObjId);

SYSTEM_STATUS CMDC_HEP_Response_pb_AddResponse(CMDC_HEP_API_ObjectHandle_t              responseHandle,
                                          CMDC_HEP_API_ClientHandle_t              clientHdl,
                                          CMDC_HEP_Response_Buffer_Manager_Head_t       *pResponseBufferHead);

void CMDC_HEP_Response_Free_Objects(CMDC_HEP_Response_Data_t *pObject, unsigned int uiIsArrElem);

void  CMDC_HEP_Response_Free_Element(CMDC_HEP_Response_Data_t **pFreeNode);

SYSTEM_STATUS CMDC_HEP_store_string_property(uint8_t *pPropertyStr,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId);


SYSTEM_STATUS CMDC_HEP_store_systime_property(uint8_t *pPropertyStr,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId);

SYSTEM_STATUS CMDC_HEP_store_integer_property(uint32_t                intValue,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId);

void CMDC_HEP_extractStringAndStoreAsInteger(const void *jsonObject,
                                       CMDC_HEP_Response_Data_t  *pDataNode,
                                       const char *key,
                                       CMDC_HEP_property_id_t propId);

/*
* This function returns number of properties present in object
*/
void CMDC_HEP_Response_Get_Total_Obj_Props(uint32_t uiActualObjId, uint32_t *uiTotalPropsInSchema);

/*!
 * @brief
 * this function stores the property
 *
 * @param[in]
 * uiPropId - HEP property ID
 * uiPropStorageType - property storage type
 * data - property value
 * pPropList - pointer to the property array list
 *
 * @retval CMDC_HEP_API_STATUS_OK                   if populate property is success.
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in HEP memory pool
 */
SYSTEM_STATUS CMDC_HEP_Response_Populate_Property( CMDC_HEP_property_id_t uiPropId,
                                              uint32_t uiPropStorageType,
                                              void *data,
                                              const CMDC_HEP_Prop_Arr_t *pPropList);

/*
 * CMDC_HEP_decode_array() function extracts object  given its key string value 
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
                                                    CMDC_HEP_DECODEOBJECT           decodeFn);

void    CMDC_HEP_extractStringAndStore(const void *jsonObject,
                                      CMDC_HEP_Response_Data_t *pDataNode,
                                      const char *key,
                                      CMDC_HEP_property_id_t propId);

void    CMDC_HEP_extractIntegerAndStore(const void *jsonObject,
                                   CMDC_HEP_Response_Data_t *pDataNode,
                                   const char *key,
                                   CMDC_HEP_property_id_t propId);

void    CMDC_HEP_extractDecimalAndStoreAsString(const void *jsonObject,
                                       CMDC_HEP_Response_Data_t *pDataNode,
                                       const char *key,
                                       CMDC_HEP_property_id_t propId);


/*
* This function converts string of the form yyyy-mm-ddThh:mm:ssZ into SYSTEMTIME_CLOCK_CALENDAR structure
*/
SYSTEM_STATUS CMDC_HEP_ParseTimeStNPopulateTimeStruct(const uint8_t *str, SYSTEMTIME_CLOCK_CALENDAR *clockCal);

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
CMDC_HEP_Response_Buffer_Manager_Head_t *CMDC_HEP_Get_Buff_Head(void);

SYSTEM_STATUS CMDC_HEP_decode_Error_object(const void *object, CMDC_HEP_API_ErrorResponse_t *errorResponse, SYSTEMLANG_ISO639 lang);

void    CMDC_HEP_extractBooleanAndStore(const void *jsonObject, CMDC_HEP_Response_Data_t *pDataNode, const char *key, CMDC_HEP_property_id_t propId);

/*
* extract systime and store.
* This function extracts string and converts date string into corresponding
* seconds since epoch and stores as systemtime.
* format of date string is yyyy-mm-ddThh:mm:ssZ
*/
void    CMDC_HEP_extractSystimeAndStore(const void *jsonObject, CMDC_HEP_Response_Data_t *pDataNode, const char *key, CMDC_HEP_property_id_t propId);

/*!
 * @brief
 * this function  allocates the memory in the property bag needed to store the actual value
 *
 * @param[in]
 * pDataNode - pointer to the response data node
 *
 * @retval CMDC_HEP_API_STATUS_OK                       if sysloc stored success
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in HEP memory pool
 */

SYSTEM_STATUS CMDC_HEP_Reponse_Allocate_Property_Data(CMDC_HEP_Response_Data_t *pDataNode);


#ifdef __cplusplus
}
#endif

#endif

