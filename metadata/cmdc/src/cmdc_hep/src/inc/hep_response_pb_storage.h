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

#ifndef _HEP_RESPONSE_PB_STORAGE_H
#define _HEP_RESPONSE_PB_STORAGE_H

#include "hep_response.h"
/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HEP_RESPONSE_PROPERTY_STORAGE_MAX_ELEM         100U

/*!
* @brief
* Create Property strorage List  . Each HEP response - and in each response with each each object the properties will be created.
* @param[in]
* iTotalNumProperties - Total number of Properties for that Object.
* @param[in]
*
* This will be called for each oject having atleast one property or many properties once.
*
* @retval  CMDC_HEP_Prop_Arr_t * HEP_PROPERTY_STORAGE_Create_List() is successful
* @retval  NULL   HEP_PROPERTY_STORAGE_Create_List() failed
*/

CMDC_HEP_Prop_Arr_t *HEP_PROPERTY_STORAGE_Create_List(uint32_t iTotalNumProperties);

/*!
* @brief
* Destroy Property strorage List  . Each HEP response - and in each response with each each object the properties will be Destroyed
* @param[in]
* iTotalPropList - Total number of Properties list.
* @param[in]
* CMDC_HEP_Prop_Arr_t - PropeArr root index
*
* This will be called for each oject having atleast one property or many properties once.
*
* @retval  CMDC_HEP_STATUS_OK     HEP_PROPERTY_STORAGE_Destroy_List() is successful
* @retval  CMDC_HEP_STATUS_FAIL   HEP_PROPERTY_STORAGE_Destroy_List() failed
*/
uint32_t HEP_PROPERTY_STORAGE_Destroy_List(CMDC_HEP_Prop_Arr_t *pPropList, uint8_t *iTotalPropList);

CMDC_HEP_Prop_Data_t *HEP_PROPERTY_STORAGE_Get_Property_In_List(uint8_t iNumOfPropList, const CMDC_HEP_Prop_Arr_t *pPropList, CMDC_HEP_property_id_t propId);

#ifdef __cplusplus
}
#endif

#endif

