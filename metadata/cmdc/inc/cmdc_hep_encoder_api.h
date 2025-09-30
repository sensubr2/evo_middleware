/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_ENCODING_API_H
#define _CMDC_HEP_ENCODING_API_H




/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif



/*!
 * @brief
 * Function is used to create objects of properties required to be configured for particular request.
 * This function takes request handle as an argument for creating root object for the request,
 * and parentObj_handle for creating inner objects to the parent object.
 * @note
 * eg.
 * parentObj_handle is the handle for "purchase" and prop_id passed with this parent object is
 * for offer and purchaseOptions, which are created as inner objects.
 * [{
 *       "purchase": [
 *                   {
 *               "offer": {
 *                           ...,
 *                        },
 *               "purchaseOption": {
 *                          ...,
 *                          }
 *                   }
 *                   ]
 *   }]
 *
 * @param[in]
 * request_handle   - request handle for the the request created using #CMDC_HEP_API_Create_RequestHandle
 * parentObj_handle - Object handle of the Parent Object;
 *                  - It should hold the value of CMDC_HEP_API_ROOT_OBJECT_HANDLE
 *                            -> if the objects need to be created under Root;
 * prop_id          - property id of an object mentioned in cmdc_hep_property.h - which needs to be created
 * num_objects      - number of objects to be created under parentObj_handle.
 *
 * @param[out]
 * object_handle    - Array or single object handle(s) created under parentObj_handle
 *                    based on the num_objects given by the client.
 *                    Memory to hold the list of object handles should be provided by the client.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if creating the object handle is successful.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_objects is 0;
 *                                               - if object_handle is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if creating the object handle fails.
 *                                    - if the prop_id is not a child property/object of parentObj_handle
 */

SYSTEM_STATUS CMDC_HEP_API_Create_Object(CMDC_HEP_API_RequestHandle_t   request_handle,
                                         CMDC_HEP_API_ObjectHandle_t      parentObj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_objects,
                                         CMDC_HEP_API_ObjectHandle_t    *object_handle);
/*!
 * @brief
 * Function is used to set integer value (uint32_t) for the request which needs to be encoded.
 * The  parent object handle should be given for configuring the property in the requests.
 * For each object handle, we have to set the integer value(through *num_value).
 * For setting an array of integers to the property, we should pass the number of elements through
 * num_elmts.
 *
 * @note
 * parent object handle for "monetary" property id for promotion with num_elmts as 4 will be as follows:
 *  "monetary": [
 *                {
 *                  "promotion": [
 *                                  1,
 *                                  3,
 *                                  4,
 *                                  5
 *                               ]
 *               },
 *               ...
 *             ]
 * or
 * parent object handle for "monetary" property id for promotion with num_elmts as 1 will be as follows:
 *  "monetary": [
 *               {
 *                  "promotion":1234974
 *               },
 *               ...
 *              ]
 *
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC_HEP using #CMDC_HEP_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_hep_property.h - which needs to be created
 * num_elmts     - number of integer elements need to be created under parent_obj_handle
 * val           - Single or list of values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if integer value has been set successfully.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                               - if val is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if failed to set integer value.
 *                                    - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_HEP_API_Set_Integer( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const uint32_t                 *val);
/*!
 * @brief
 * Function is used to set decimal value (decimal) for the request which needs to be encoded.
 * The  parent object handle should be given for configuring the property in the requests.
 * For each object handle, we have to set the decimal value(through *num_value).
 * For setting an array of double to the property, we should pass the number of elements through
 * num_elmts.
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC_HEP using #CMDC_HEP_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_hep_property.h - which needs to be created
 * num_elmts     - number of double elements need to be created under parent_obj_handle
 * val           - Single or list of values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if double value has been set successfully.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                               - if val is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if failed to set decimal value.
 *                                    - if the prop_id is not a child property of parentObj_handle
*/

SYSTEM_STATUS CMDC_HEP_API_Set_Decimal( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const uint8_t                   *val);

/*!
 * @brief
 * Function is used to set 64-bit integer value (xuint64_t) for the request which needs to be encoded.
 * The  parent object handle should be given for configuring the property in the requests.
 * For each object handle, we have to set the integer value(through *num_value).
 * For setting an array of integers to the property, we should pass the number of elements through
 * num_elmts.
 *
 * @note
 * parent object handle for "monetary" property id for promotion with num_elmts as 4 will be as follows:
 *  "monetary": [
 *                {
 *                  "promotion": [
 *                                  1,
 *                                  3,
 *                                  4,
 *                                  5
 *                               ]
 *               },
 *               ...
 *             ]
 * or
 * parent object handle for "monetary" property id for promotion with num_elmts as 1 will be as follows:
 *  "monetary": [
 *               {
 *                  "promotion":1234974
 *               },
 *               ...
 *              ]
 *
 *
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC_HEP using #CMDC_HEP_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_hep_property.h - which needs to be created
 * num_elmts     - number of integer elements need to be created under parent_obj_handle
 * val           - Single or list of values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if integer value has been set successfully.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                               - if val is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if failed to set integer value.
 *                                    - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_HEP_API_Set_Integer64( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const xuint64_t                *val);
/*!
 * @brief
 * Function is used to set string property for the request which needs to be encoded.
 * The  parent object handle should be given for configuring property to the requests.
 * For each object handle we have to set string value(through *str_handle)
 * str_handle will be systemstring_handle which needs to be passed
 * For setting an array of strings to the property, we can pass number of elements through
 * num_elmts.
 *@note
 * parent object handle for "monetary" property id for type with num_elmts as 1 will be as follows:
 * prop_id is for property "type" with str_handle for "123456"
 * "monetary": [
 *                       {
 *                            "type": "123456",
 *                       },
 *                       ....
 *             ]
 * or
 *
 * parent object handle for "monetary" property id for type with num_elmts as 2 will be as follows:
 * prop_id is for property "type" with str_handle[] for "123456" and "Abcdef"
 * "monetary": [
 *                       {
 *                            "type": [
 *                                      "123456",
 *                                      "Abcdef"
 *                           ]
 *                       },
 *                       ....
 *             ]
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC_HEP using #CMDC_HEP_API_Create_Object
 * prop_id       - property id of an string property mentioned in cmdc_hep_property.h - which needs to be created
 * num_elmts     - number of string elements need to be created under parent_obj_handle
 * str_handle    - Single or list of strings added under parentObj_handle
 *                 based on the num_elmts given by the client;
 *                 Strings will be cloned by HEP Client for further HEP internal use.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if integer value has been set successfully.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                               - if str_handle is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if failed to set integer value.
 *                                    - if the prop_id is not a child property of parentObj_handle
 */

SYSTEM_STATUS CMDC_HEP_API_Set_String( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const SYSTEMSTRING_Handle      *str_handle);

/*!
 * @brief
 * Function is used to set boolean property for the request which needs to be encoded.
 * The  parent object handle should be given for configuring property to the requests.
 * For each object handle, we have to set boolean value(through *bool_value)
 * For setting an array of boolean values to the property, we can pass number of elements through
 * num_elmts.
 *
 *@note
 * parent object handle for "monetary" property id for type with num_elmts as 1 will be as follows:
 * prop_id is for property "type" with boolean value as "TRUE"
 * "XYZ": [
 *              {
 *                  "isBool": true,
 *              },
 *              ....
 *        ]
 * @param[in]
 * parent_obj_handle - Parent object handle registered with CMDC_HEP using #CMDC_HEP_API_Create_Object
 * prop_id       - property id of an integer property mentioned in cmdc_hep_property.h - which needs to be created
 * num_elmts     - number of boolean elements need to be created under parent_obj_handle
 * val           - Single or list of boolean values added under parentObj_handle
 *                 based on the num_elmts given by the client.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if integer value has been set successfully.
 * @retval CMDC_HEP_API_STATUS_INVALID_PARAMETER - if num_elmts is 0;
 *                                               - if val is NULL;
 * @retval CMDC_HEP_API_STATUS_FAILED - if failed to set integer value.
 *                                    - if the prop_id is not a child property of parentObj_handle
 */
SYSTEM_STATUS CMDC_HEP_API_Set_Boolean( CMDC_HEP_API_ObjectHandle_t   parent_handle,
                                          uint32_t                      prop_id,
                                          uint32_t                      num_elmts,
                                          const CMDC_HEP_API_BooleanType_t       *bool_value);

/** @endcond */
#ifdef __cplusplus
}
#endif

#endif/* _CMDC_HEP_ENCODING_API_H */

