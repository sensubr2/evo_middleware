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

#ifndef _TEST_CMDC_XML_H
#define _TEST_CMDC_XML_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "systemutil_common.h"
#include "systemutil_xml.h"

#include "cmdc_api.h"
#include "cmdc_property.h"

#include "test_cmdc_bb_common.h"


typedef struct test_cmdc_xml_struct_t
{
	uint32_t object_type;
	SYSTEMUTIL_XML_NodeList_t obj_list;
	SYSTEMUTIL_XML_Document_t doc;
}TEST_CMDC_XML_HANDLE_STRUCT;

typedef TEST_CMDC_XML_HANDLE_STRUCT* TEST_CMDC_XML_HANDLE;

/**
* @brief Open XML file of the object type and obtain a handle for property retreivals.
*
* @param[in] object_type        The object type.
* @param[out] xml_handle        The handle to the xml file.
*
* @retval   0 if the xml file was opened.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_OpenXML(uint32_t	object_type,
						  TEST_CMDC_XML_HANDLE  *xml_handle);

/**
* @brief  Get a handle to the XML object which matches the unique property.
*
* @param[in] xml_handle        The handle to the xml file of the object type.
* @param[in] prop_value        The string equivalent of the property value to be matched.
* @param[out] xml_object       The handle of the XML obejct that matches the property value.
*
* @retval   0 if a matching object was found in the xml file.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetXMLObject(TEST_CMDC_XML_HANDLE     xml_handle,
                               uint8_t                  *prop_value,
                               TEST_CMDC_OBJECT_HANDLE    **xml_object);
/**
* @brief  Get an integer property of the XML object.
*
* @param[in] xml_object        The handle of the XML obejct.
* @param[in] prop_id           The property to be retreived.
* @param[out] property         The property thus retreived.
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetInteger(TEST_CMDC_OBJECT_HANDLE    xml_object_int,
                             uint32_t    object_type,
                             uint32_t    numOfValues,
                             uint32_t                 prop_id_int,
                             uint32_t                *propertyArr);

/**
* @brief  Get an integer property of the XML object.
*
* @param[in] xml_object        The handle of the XML obejct.
* @param[in] prop_id           The property to be retreived.
* @param[out] property         The property thus retreived.
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetInteger64(TEST_CMDC_OBJECT_HANDLE    xml_object_int,
                             uint32_t                 object_type,
                             uint32_t                 prop_id_int,
                             xuint64_t                *property);

/**
* @brief  Get a string property of the XML object.
*
* @param[in] xml_object        The handle of the XML obejct.
* @param[in] prop_id           The property to be retreived.
* @param[out] property         The property thus retreived.
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetString(TEST_CMDC_OBJECT_HANDLE    xml_object_string,
                            uint32_t    object_type,
                            uint32_t                 prop_id_string,
                            uint8_t     **property);

/**
* @brief  Get a boolean property of the XML object.
*
* @param[in] xml_object        The handle of the XML obejct.
* @param[in] prop_id           The property to be retreived.
* @param[out] property         The property thus retreived.
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetBool(TEST_CMDC_OBJECT_HANDLE        xml_object_bool,
                          uint32_t object_type,
                          uint32_t                     prop_id_bool,
                          CMDC_API_Boolean_Type_t      *property);
/**
* @brief  Get a Sysloc property of the XML object.
*
* @param[in] xml_object        The handle of the XML obejct.
* @param[in] prop_id           The property to be retreived.
* @param[out] property         The property thus retreived.
*
* @retval   0 if property retreival was succesful.
*           -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_GetSysLoc(TEST_CMDC_OBJECT_HANDLE    xml_object_sysloc,
                             uint32_t                 object_type,
                             uint32_t                 prop_id_sysloc,
                             uint8_t                **property);

/**
* @brief Close XML file.
*
* @param[in] results_handle      The handle to the xml file.
*
*/
void test_cmdc_xml_CloseXML(TEST_CMDC_XML_HANDLE    xml_handle);


#ifdef __cplusplus
}
#endif
/* @} */


SYSTEM_STATUS test_cmdc_GetXMLDoc(uint32_t object_type,SYSTEMUTIL_XML_Document_t *cmdc_doc);

SYSTEM_STATUS test_cmdc_GetXMLTag(uint32_t object_type,uint8_t **tag);

SYSTEM_STATUS test_cmdc_xml_toBool(DOMString                  prop_tobool,
                                   CMDC_API_Boolean_Type_t    *out_bool);


SYSTEM_STATUS test_cmdc_xml_toInteger(DOMString    prop_toint,
                                      uint32_t     *int_out);


SYSTEM_STATUS test_cmdc_GetXMLTag_Unique_property(uint32_t    object_type,
                                                  uint8_t                  **tag);


SYSTEM_STATUS test_cmdc_Get_property_propID(TEST_CMDC_OBJECT_HANDLE    xml_object,
                        uint32_t                 object_type,
                        uint32_t                 prop_id,
                        DOMString                *prop);


uint8_t ** test_cmdc_StrTok(uint8_t *str,   uint8_t delim ,  uint32_t *num_values);


#endif/* _TEST_CMDC_XML_H */


