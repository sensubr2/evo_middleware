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

#ifndef _TEST_CMDC_BB_RESPONSE_H
#define _TEST_CMDC_BB_RESPONSE_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cmdc_api.h"
#include "cmdc_property.h"

#include "test_cmdc_bb_common.h"

/**
* @brief Open test resluts and obtain a handle for further test verifications.
*
* @param[in] filename             The file containing test resluts.
* @param[out] results_handle      The handle to the test results.
*
* @retval   0 if the test results were opened.
*           -1 Otherwise.
*/
SYSTEM_STATUS TEST_CMDC_OpenTestResults(uint8_t                 *filename,
                              TEST_CMDC_RESULT_HANDLE *results_handle);

/**
* @brief Verify number of expected objects of a type in the object list and retreive the handles.
*
* @note This function verifies and gets the number of objects of the given type
*       that are associated to the object list handle.
*       It retreives the handles irrespective of whether the verification passes or fails.
*
* @param[in] test_result             The handle to the test resluts.
* @param[in] object_list             The handle of the CMDC object list for which object count has to be verified.
* @param[in] parent_type             The type of the parent object.
* @param[in] object_type             The type of object for which object count has to be verified.
* @param[in] index                   The index of the expected test result in the file @filename.
* @param[in,out] num_objects         In - the max number of object handles that @object_handles can hold.
*                                    Out - The actual number of objects written into @object_handles.
* @param[out] object_handles         Pre-allocated array to hold the handles of individual objects in the list.
*
* @retval   0 if the object count is as expected.
*           -1 if the object count fails to match the expected value.
*/
SYSTEM_STATUS TEST_CMDC_VerifyNumObjects(TEST_CMDC_RESULT_HANDLE test_result,
                               CMDC_API_Object_Handle  object_list,
                               uint32_t   parent_type,
                               uint32_t                object_type,
                               uint32_t                index_expected,
                               uint32_t                *num_objects,
                               CMDC_API_Object_Handle  *object_handles);

/**
* @brief  Verify response object properties.
*
* @note   This function only verifies properties of one type of object.
*         Child object properties will not be verified in the same call.
*
* @param[in] test_result        The handle to the test resluts.
* @param[in] object_handle      The handle of the CMDC response object.
* @param[in] object_type        The type of object to be verified.
* @param[in] num_props          Number of properties in the @prop_ids array that follows.
* @param[in] p_prop_ids         The array of properties to be verified. All properties should belong to a single object.
* @param[in] index              The index of the expected test result in the file @filename.
*
* @retval   0 if all the properties retreived are as expected.
*           -1 if atleast one of the properties fail to match the expected value.
*/
SYSTEM_STATUS TEST_CMDC_VerifyResponseObject(TEST_CMDC_RESULT_HANDLE test_result,
                                   CMDC_API_Object_Handle  object,
                                   uint32_t                object_type,
                                   uint32_t                num_props,
                                   uint32_t               *prop_ids,
                                   uint32_t                index_expected);

/**
* @brief Close test resluts.
*
* @param[in] results_handle      The handle to the test results.
*
* @retval   0 if the test results were opened.
*           -1 Otherwise.
*/
SYSTEM_STATUS TEST_CMDC_CloseTestResults(TEST_CMDC_RESULT_HANDLE results_handle);

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _TEST_CMDC_BB_RESPONSE_H */

