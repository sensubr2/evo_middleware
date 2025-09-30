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
#ifndef _CMDC_RESPONSE_PB_H
#define _CMDC_RESPONSE_PB_H

#include <system_common.h>

#include "cmdc_api_pb.h"
#include "cmdc_response_pb_buffer.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define CMDC_RESPONSE_IS_ARR_ELEM_TRUE      1U
#define CMDC_RESPONSE_IS_ARR_ELEM_FALSE     0U

#define CMDC_RESPONSE_DEFAULT_PROPERTIES                    15U

#define CMDC_RESPONSE_MD_MEMORY_ERROR                       (CMDC_API_STATUS_MEMORY_UNAVAILABLE)
#define CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR              1U
#define CMDC_RESPONSE_MD_INTERNAL_STATUS_OK                 0U

#define CMDC_RESPONSE_IS_ARR_NOT_VALID  0U
#define CMDC_RESPONSE_IS_ARR_VALID      1U

typedef uint32_t cmdc_property_id_t;

typedef struct _CMDC_Prop_Data
{
    cmdc_property_id_t  uiPropId;       /*@brief looks redundant but safe to be there- if we are getting the prop_id and obj handle from application.And if we index the arr */
    uint16_t            usType;         /*@brief Type of the data - SYSTEMLOCATOR, SYSTEMSTRING, DEFAULT(int, char*,double)*/
    uint16_t            usNumOfElem;    /*@brief size of the buffer */
    void                *data;          /*@brief the property data */
}CMDC_Prop_Data_t;

typedef struct _CMDC_Prop_Arr
{
    uint32_t          iTotalElem; /*@brief Total number of array element */
    CMDC_Prop_Data_t *pPropBag;  /*@brief properties only for that object, If there are more properties could be hashed with index */
}CMDC_Prop_Arr_t;

/* Note: The structure contains three pointers to struct _CMDC_Response_Data. Here is an example to better explain the meaning of each.
Suppose: There is a content list repsonse. It contains two CONTENT objects followed by one FACET object.
Each CONTENT object contains and one CREDIT object followed by one array of MEDIA objects.

Then, if THIS is the first CONTENT object,
THIS.pNextObj points to the FACET object
THIS.pNextArrElmt points to the second CONTENT object
THIS.pChildObjList points to the first item in the list of objects within that content object, i.e. to the CREDIT object.

if THIS is the CREDIT object,
THIS.pNextObj points to the first MEDIA object
THIS.pNextArrElmt is NULL
THIS.pChildObjList points to the first item in the list of objects within that CREDIT object; if there are no objects, it is NULL.

if THIS is the first MEDIA object,
THIS.pNextObj is NULL (there are no more objects in the CONTENT; other media objects are in the media array only)
THIS.pNextArrElmt points to the next item in the array of media
THIS.pChildObjList points to the first item in the list of objects within that MEDIA object; if there are no objects, it is NULL.
THIS.pChildObjList points to the first item in the list of objects within that CREDIT object; if there are no objects, it is NULL.

if THIS is the second CONTENT object,
THIS.pNextObj points to the FACET object
THIS.pNextArrElmt points to the second CONTENT object
THIS.pChildObjList points to the first item in the list of objects within that content object, i.e. to the CREDIT object within this CONTENT.
*/

typedef struct _CMDC_Response_Data
{
    struct _CMDC_Response_Data      *pNextObj;              /*@brief pointer to next object in this list (that contains THIS obj) */
    struct _CMDC_Response_Data      *pNextArrElmt;          /*@brief valid only if THIS is one element of an Array of objects of same type (e.g. array of Media objects) */
    cmdc_property_id_t              propId;                 /*@brief the id to identify the object */
    cmdc_property_id_t              actualObjId;            /*@brief the id to identify the actual object */
    uint8_t                         isArr;                  /*@brief the id to identify the Arr */
    uint8_t                         *key;                   /*@brief testing */
    int32_t                         iTotalProps;            /*@brief testing */
    uint8_t                         iNumOfPropList;
    CMDC_Prop_Arr_t                 *pPropList;            /*@brief properties only for that object, If there are more properties could be hashed with index */
    struct _CMDC_Response_Data      *pChildObjList;        /*@brief linked list of objects that this object contains */
}CMDC_Response_Data_t;

typedef struct _CMDC_Response_Node
{
    CMDC_API_Object_Handle              responseHandle;          /*!< @brief Handle of the response */
    CMDC_API_Client_Handle              clientHdl;               /*!< @brief Client handle assoicated with the response */
    CMDC_Response_Buffer_Manager_Head_t *pResponseBufferHead;    /*!< @brief The response buffer head */
}CMDC_Response_Node_t;

typedef struct CMDC_Response_Json_Obj_Arr_Data_T
{
    void **object;
    int32_t iObjCount;
}CMDC_Response_Json_Obj_Arr_Data_t;


/*!
 * @brief
 *  Initialize CMDC Response Manager Module
 *  This should be called when CMDC client is initialized.
 *
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_ResponseMgr_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_ResponseMgr_Init() failed
 */

SYSTEM_STATUS CMDC_ResponseMgr_Init(void);

/*!
 * @brief
 *  Terminate CMDC Response module
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_ResponseMgr_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_ResponseMgr_Terminate() failed
 */

SYSTEM_STATUS CMDC_ResponseMgr_Terminate(void);

/*!
 * @brief Destroys response handle
 *
 * @param[in]
 * response_handle - response handle to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_ResponseMgr_Response_Destroy(CMDC_API_Object_Handle response_handle);

/*!
 * @brief Destroys response handles related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose response list need to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_ResponseMgr_ClientResponseList_Destroy(CMDC_API_Client_Handle clientHdl);

/* void *CMDC_Response_Data_Update(void *data, int32_t iBaseArray,CMDC_Response_Data_t *pNodeData); */
SYSTEM_STATUS CMDC_Response_Data_Update(void *data,
                                        int32_t iBaseArray,
                                        CMDC_Response_Data_t *pNodeData,
                                        void **respDataNode);


SYSTEM_STATUS CMDC_Response_Object_Update(CMDC_Response_Data_t *pDataNode, void *data, int iType, uint8_t * pParentKey);

SYSTEM_STATUS CMDC_AddDynObjToParent(const void *data, uint8_t *pKey, uint32_t propId, CMDC_Response_Data_t *pDataNode, CMDC_Response_Data_t *pObjDataNode);

SYSTEM_STATUS CMDC_Response_Array_Update(CMDC_Response_Data_t *pDataNode, void *data, uint8_t *key);

int32_t CMDC_Response_ChildObject_Update(CMDC_Response_Data_t *pDataNode);

CMDC_Response_Data_t * CMDC_Response_Get_List_Insert_Position(CMDC_Response_Data_t *pNode, int iListType);

CMDC_Response_Data_t * CMDC_Response_Data_Allocate_Init_Node(void);

void CMDC_Response_Print_Element(CMDC_Response_Data_t *pObject);

SYSTEM_STATUS CMDC_Response_Property_Update(const void *parentNode,
                                            CMDC_Response_Data_t *pDataNode,
                                            const void *pData,
                                            int32_t iType,
                                            const uint8_t *pArrKey);

SYSTEM_STATUS CMDC_Response_Decode_Property_And_Store(const void *parentNode,
                                                      CMDC_Response_Data_t *pDataNode,
                                                      const void *pData,
                                                      int32_t iType,
                                                      const uint8_t *pArrKey);

SYSTEM_STATUS CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type(const void *parentNode,
                                                                         cmdc_property_id_t pPropId,
                                                                         uint32_t uiPropStorageType,
                                                                         uint8_t *pPropertyStr,
                                                                         const CMDC_Response_Data_t *pDataNode);


SYSTEM_STATUS   CMDC_Response_Handle_Multiple_Data_type( cmdc_property_id_t pPropId, const uint8_t *pPropertyStr, const CMDC_Response_Data_t *pDataNode);

/* Aliasing : Changes */
uint32_t CMDC_Response_Get_Total_Obj_Props(uint32_t uiActualObjId, uint32_t *uiTotalPropsInSchema);

/* Aliasing : Changes */
uint32_t CMDC_Response_Get_PropInfo_From_ActualObj(uint32_t uiActualObjId, const uint8_t *pPropName, uint32_t *uiPropStorageType);

/* Aliasing : Changes */
SYSTEM_STATUS CMDC_Response_GetID(uint32_t uiParentObjActualId, const uint8_t *pPropName, CMDC_Response_Data_t *pObjDataNode);

SYSTEM_STATUS CMDC_Response_Populate_Property(cmdc_property_id_t  uiPropId,
                                              uint32_t uiPropStorageType,
                                              void *data,
                                              const CMDC_Prop_Arr_t *pPropList);

void * CMDC_Response_Convert_String_To_Locator(const void *parentNode, cmdc_property_id_t pPropId, uint8_t *pPropertyStr);

SYSTEM_STATUS  CMDC_Reponse_Allocate_Property_Data(CMDC_Response_Data_t *pDataNode);

CMDC_Response_Data_t * CMDC_Response_Get_List_Insert_Position(CMDC_Response_Data_t *pNode, int iListType);

CMDC_Response_Data_t * CMDC_Response_Data_Allocate_Init_Node(void);

void  CMDC_Response_Free_Element(CMDC_Response_Data_t **pFreeNode);

void CMDC_Response_Free_Objects(CMDC_Response_Data_t *pObject, unsigned int uiIsArrElem);

void CMDC_Response_Print_Element(CMDC_Response_Data_t *pObject);

void CMDC_Response_Print_Objects(CMDC_Response_Data_t *pObject, unsigned int uiIsArrElem);

/*!
 * @brief Clones response handle
 *
 * @param[in]
 * object_handle - object handle to be cloned
 *@param[out]
 * cloned_object_handle - cloned object handle
 *
 * @retval CMDC_API_STATUS_OK - if object is cloned successfully.
 * @retval CMDC_API_STATUS_FAILED - if clone is failed
 */

SYSTEM_STATUS CMDC_ResponseMgr_Clone_Object(CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle *cloned_object_handle);

/*!
 * @brief Destroys object handle
 *
 * @param[in]
 * clientHdl - client handle to which this object is belonged
 * @param[in]
 * object_handle - object handle to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if object is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the object is already destroyed
 *                                or if a object handle is invalid.
 */

SYSTEM_STATUS CMDC_ResponseMgr_Destroy_Object(CMDC_API_Client_Handle clientHdl, CMDC_API_Object_Handle object_handle);


SYSTEM_STATUS Cmdc_HandleResponseV2(CMDC_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    CMDC_API_Notify_Response_t *pNotifyResponse,
                                    uint32_t                   http_code);

#ifdef __cplusplus
}
#endif

#endif
