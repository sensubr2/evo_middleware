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

#ifndef _CMDC_RESPONSE_PB_STORAGE_H
#define _CMDC_RESPONSE_PB_STORAGE_H

#include "cmdc_response_pb.h"
/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM         100U

/*!
* @brief
*   Create Property strorage List  . Each CMDC response - and in each response with each each object the properties will be created.
* @param[in]
*   iTotalNumProperties - Total number of Properties for that Object.
* @param[in]
* cbCMDCPropertyNumList_t - Callback given the toatl number of properties will tell how many arrays to create. If Null default formaula will be used :).
*
*  This will be called for each oject having atleast one property or many properties once.
*
* @retval    CMDC_Prop_Arr_t * CMDC_PROPERTY_STORAGE_Create_List() is successful
* @retval  NULL   CMDC_PROPERTY_STORAGE_Create_List() failed
*/

CMDC_Prop_Arr_t * CMDC_PROPERTY_STORAGE_Create_List(uint32_t iTotalNumProperties, uint8_t *iNumofPropList);


#ifdef CMDC_SUPPORT_NEW_PROP_OR_OBJECT

/*!
* @brief
*   Grows Property strorage List.
* @param[in]
*   pPropList - property list
* @param[in]
* iTotalNumProperties - toatl number of properties.
* @param[in]
* propId - proprty whose values to be set.
*
*  This will be called for each oject having atleast one property or many properties once.
*
* @retval    CMDC_Prop_Arr_t * CMDC_PROPERTY_STORAGE_Grow_List() is successful
* @retval  NULL   CMDC_PROPERTY_STORAGE_Grow_List() failed
*/
uint32_t CMDC_PROPERTY_STORAGE_Grow_List(CMDC_Prop_Arr_t *pPropList, uint8_t iTotalNumProperties, cmdc_property_id_t propId);

#endif


/*!
* @brief
*   Destroy Property strorage List  . Each CMDC response - and in each response with each each object the properties will be Destroyed
* @param[in]
*   iTotalPropList - Total number of Properties list.
* @param[in]
* CMDC_Prop_Arr_t - PropeArr root index
*
*  This will be called for each oject having atleast one property or many properties once.
*
*@retval   CMDC_STATUS_OK CMDC_PROPERTY_STORAGE_Destroy_List() is successful
* @retval  CMDC_STATUS_FAIL   CMDC_PROPERTY_STORAGE_Destroy_List() failed
*/
uint32_t CMDC_PROPERTY_STORAGE_Destroy_List(CMDC_Prop_Arr_t *pPropList, uint8_t *iTotalPropList);



/*
 * given a property ID and the number of arrays and max property ID, this function returns the index of hte array
 * in which the property should be inserted.
 */

#if 0
 int32_t ( *cbCMDCPropertyStorageIndexToList_t)(property_id propId, uint32_t numArrays );
#endif

 /*!
  * @brief
 *   Set  Property in strorage List  . Each CMDC response  object properties storage and value updation will call this API .
 * @param[in]
 *   pPropList - Root pointer of proplist.t.
 * @param[in]
 *   propId - ProppertyID.
 * @param[in]
 * cbCMDCPropertyStorageIndexToList_t - Callback given the propertyID will tell which array index to use.
 *
  *  This will be called for each property in the object and is responsible for storage of propArr and Updation. Updation will happen from Buffermanager.
  *
  * @retval   CMDC_STATUS_OK CMDC_PROPERTY_STORAGE_Set_Property_In_List() is successful
  * @retval  CMDC_STATUS_FAIL   CMDC_PROPERTY_STORAGE_Set_Property_In_List() failed
  */


CMDC_Prop_Data_t * CMDC_PROPERTY_STORAGE_Get_Property_In_List(uint8_t iNumOfPropList, const CMDC_Prop_Arr_t *pPropList, cmdc_property_id_t propId);



#if 0
uint32_t CMDC_PROPERTY_STORAGE_Set_Property_In_List(int32_t iNumOfPropList,CMDC_Prop_Arr_t *pPropList, property_id propId);
#endif


#ifdef __cplusplus
}
#endif

#endif
