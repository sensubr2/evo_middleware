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

#ifndef _TEST_CMDC_CFG_H
#define _TEST_CMDC_CFG_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "systemconfig.h"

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
SYSTEM_STATUS test_cmdc_cfg_OpenConfigFile(uint8_t                 *filename,
                              TEST_CMDC_RESULT_HANDLE *results_handle);

/**
* @brief  Get the number of child objects of a type belonging to the parent object.
*
* @param[in] xml_handle        The handle to the xml file of the object type.
* @param[in] prop_value        The string equivalent of the property value to be matched.
* @param[out] xml_object       The handle of the XML object that matches the property value.
*
* @retval   0 if a matching object was found in the xml file.
*           -1 otherwise.
*/

SYSTEM_STATUS test_cmdc_cfg_GetNumChildObjects(SYSTEMCONFIG_HANDLE   cfg_handle,
                                     uint32_t              parent_obj_type,
                                     uint32_t              obj_type,
                                     uint32_t 			   obj_index,
                                     uint32_t             *num_child);



/**
* @brief  Retreives the property value which is unique for that object.
*
* @param[in] cfg_handle
* @param[in] object_type
* @param[in] indx
* @param[out] unique_prop
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*
*/
SYSTEM_STATUS test_cmdc_cfg_GetObjectUniquePropString(SYSTEMCONFIG_HANDLE   cfg_handle,
                                            uint32_t              obj_type,
                                            uint32_t              obj_index,
                                            uint8_t               *unique_prop);

/**
* @brief Close test resluts.
*
* @param[in] results_handle      The handle to the test results.
*
* @retval   0 if the test results were opened.
*           -1 Otherwise.
*/
SYSTEM_STATUS test_cmdc_cfg_CloseConfigFile(TEST_CMDC_RESULT_HANDLE *results_handle);


#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _TEST_CMDC_CFG_H */


