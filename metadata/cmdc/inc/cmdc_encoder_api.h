/*
   Copyright (c) Cisco Video Technologies Limited 2014

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from Cisco Video Technologies Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_ENCODER_API_H
#define _CMDC_ENCODER_API_H


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "cmdc_api_common.h"
#include "cmdc_encode_property.h"


/*!
 * @brief
 * Function is used to create objects of properties required to be configured for particular request.
 * This function takes request handle as an argument for creating root object for the request,
 * and parentObj_handle for creating inner objects to the parent object.
 * @note
 *
 * @param[in]
 * request_handle   - request handle for the the request created using #CMDC_API_Create_RequestHandle
 * parentObj_handle - Object handle of the Parent Object;
 *                  - It should hold the value of CMDC_API_ROOT_OBJECT_HANDLE
 *                            -> if the objects need to be created under Root;
 * prop_id          - property id of an object mentioned in cmdc_encode_property.h - which needs to be created
 *                    if 'like' object within content rating parent object have to be created, then one should use
 *                    CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_LIKE not CMDC_API_ENCODE_PROPERTY_LIKE_OBJECT
 * num_objects      - number of objects to be created under parentObj_handle.
 *
 * @param[out]
 * object_handle    - Array or single object handle(s) created under parentObj_handle
 *                    based on the num_objects given by the client.
 *                    Memory to hold the list of object handles should be provided by the client.
 *
 * @retval CMDC_API_STATUS_OK -    if creating the object handle is successful.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - if num_objects is 0;
 *                                           - if object_handle is NULL;
 * @retval CMDC_API_STATUS_FAILED - if creating the object handle fails.
 *                                - if the prop_id is not a child property/object of parentObj_handle(not implemented yet)
 */

SYSTEM_STATUS CMDC_API_Create_Object(CMDC_API_Request_Handle       request_handle,
                                     CMDC_API_Encode_Object_Handle parentObj_handle,
                                     uint32_t                      prop_id,
                                     uint32_t                      num_objects,
                                     CMDC_API_Encode_Object_Handle *object_handle);
/*!
 * @brief
 * Function is used to set integer value (uint32_t) for the request which needs to be encoded.
 * The  parent object handle should be given for configuring the property in the requests.
 * For each object handle, we have to set the integer value(through *num_value).
 * For setting an array of integers to the property, we should pass the number of elements through
 * num_elmts. If the API is called twice with same parent handle and prop id with different value,
 * the old values are deleted and updated with the new values.
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC using #CMDC_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_encode_property.h - which needs to be created
 * num_elmts     - number of integer elements need to be created under parent_obj_handle
 * val           - Single or list of values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_API_STATUS_OK - if integer value has been set successfully.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                           - if val is NULL;
 * @retval CMDC_API_STATUS_FAILED - if failed to set integer value.
 *                                - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_API_Set_Integer(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                   uint32_t                      prop_id,
                                   uint32_t                      num_elmts,
                                   const uint32_t                *val);
/*!
 * @brief
 * Function is used to set 64-bit integer value (xuint64_t) for the request which needs to be encoded.
 * The  parent object handle should be given for configuring the property in the requests.
 * For each object handle, we have to set the integer value(through *num_value).
 * For setting an array of integers to the property, we should pass the number of elements through
 * num_elmts. If the API is called twice with same parent handle and prop id with different value,
 * the old values are deleted and updated with the new values.
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC using #CMDC_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_encode_property.h - which needs to be created
 * num_elmts     - number of integer elements need to be created under parent_obj_handle
 * val           - Single or list of values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_API_STATUS_OK - if integer value has been set successfully.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                           - if val is NULL;
 * @retval CMDC_API_STATUS_FAILED - if failed to set integer value.
 *                                - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_API_Set_Integer64(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                     uint32_t                      prop_id,
                                     uint32_t                      num_elmts,
                                     const xuint64_t               *val);
/*!
 * @brief
 * Function is used to set string property for the request which needs to be encoded.
 * The  parent object handle should be given for configuring property to the requests.
 * For each object handle we have to set string value(through *str_handle)
 * str_handle will be systemstring_handle which needs to be passed
 * For setting an array of strings to the property, we can pass number of elements through
 * num_elmts. If the API is called twice with same parent handle and prop id with different value,
 * the old values are deleted and updated with the new values.
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC using #CMDC_API_Create_Object
 * prop_id       - property id of an string property mentioned in cmdc_encode_property.h - which needs to be created
 * num_elmts     - number of string elements need to be created under parent_obj_handle
 * str_handle    - Single or list of strings added under parentObj_handle
 *                 based on the num_elmts given by the client;
 *                 Strings will be cloned by CMDC Client for further CMDC-C's internal use.
 *
 * @retval CMDC_API_STATUS_OK - if integer value has been set successfully.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                           - if str_handle is NULL;
 * @retval CMDC_API_STATUS_FAILED - if failed to set integer value.
 *                                - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_API_Set_String(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                  uint32_t                      prop_id,
                                  uint32_t                      num_elmts,
                                  const SYSTEMSTRING_Handle     *str_handle);

/*!
 * @brief
 * Function is used to set boolean property for the request which needs to be encoded.
 * The  parent object handle should be given for configuring property to the requests.
 * For each object handle, we have to set boolean value(through *bool_value)
 * For setting an array of boolean values to the property, we can pass number of elements through
 * num_elmts. If the API is called twice with same parent handle and prop id with different value,
 * the old values are deleted and updated with the new values.
 *
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC using #CMDC_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_encode_property.h - which needs to be created
 * num_elmts     - number of boolean elements need to be created under parent_obj_handle
 * val           - Single or list of boolean values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_API_STATUS_OK - if integer value has been set successfully.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                           - if val is NULL;
 * @retval CMDC_API_STATUS_FAILED - if failed to set integer value.
 *                                - if the prop_id is not a child property of parentObj_handle
 */
SYSTEM_STATUS CMDC_API_Set_Boolean(CMDC_API_Encode_Object_Handle parent_handle,
                                   uint32_t                      prop_id,
                                   uint32_t                      num_elmts,
                                   const CMDC_API_Boolean_Type_t *bool_value);

/** @endcond */
#ifdef __cplusplus
}
#endif

#endif/* _CMDC_ENCODING_API_H */


