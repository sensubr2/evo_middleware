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


#ifndef _TEST_CMDC_BB_MAPPINGS_H
#define _TEST_CMDC_BB_MAPPINGS_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cmdc_api.h"
#include "cmdc_property.h"

#include "test_cmdc_bb_common.h"


/** @brief Structure holding attributes of a CMDC property id. To be used by the test framework. */
typedef struct test_cmdc_property_mapping_t
{
    uint32_t                 id;                /**< The CMDC property ID. */
	uint8_t                  *prop_name;        /**< The property name. */
    TEST_CMDC_PROPERTY_TYPE  type;              /**< The property type. */
    uint8_t                 *tag;           /**< The tag in XML for prperty retreival.
                                                 Only in case of the @unique_prop member in #TEST_CMDC_OBJECT_MAP it is the CFG key. */
} TEST_CMDC_PROPERTY_MAP;


/** @brief Structure holding properties of a CMDC object type.To be used by the test framework. */
typedef struct test_cmdc_object_mapping_t
{
    uint32_t               object_type;       /**< The Object type. */
    uint8_t                *cfg_section;       /**< The string used to construct the CFG section for this object type .*/
	uint8_t                *xml_file;          /**< The XML file name for a particular object. */
	uint8_t                *obj_tag;           /**< Tag to identify object in XML file. */
    TEST_CMDC_PROPERTY_MAP unique_prop;        /**< Used for getting the unique property for the object from the cfg file. */
    uint32_t                num_props;         /**< The number of entried in the following @prop array. */
    TEST_CMDC_PROPERTY_MAP *prop;              /**< The list properties that can be obtained for this object type and its attributes. */
} TEST_CMDC_OBJECT_MAP;

/** @Structure to tell actual child property which is used to pass CMDC API. */
typedef struct test_cmdc_sub_object_mapping_t
{
    uint32_t parent_obj_type;    /**< Parent Property. */
    uint32_t child_obj_type;     /**< Child Property. */
    uint32_t act_child_obj_type; /**< Actual Child Property. */
}TEST_CMDC_SUB_OBJECT_MAP;

/** @Structure to hold string to enum map for validating the properties which are coming as string from server but exposed as integer. */
typedef struct test_cmdc_string_enum_mapping_t
{
    uint32_t property_id;           /**< Property id which is coming as string from server. */
    uint8_t *xml_string;            /**< String got from xml. */
    uint32_t property_in_integer;   /**< Corresponding enum value to validate with cmdc output*/
}TEST_CMDC_STRING_ENUM_MAP;
typedef struct test_cmdc_sysloc_prop_type_mapping_t
{
    uint32_t sysloc_property;
    TEST_CMDC_PROPERTY_TYPE property_type;
    uint32_t sysloc_protocal;
}TEST_CMDC_SYSLOC_PROP_TYPE_MAP;
typedef struct test_cmdc_sysloc_type_mapping_t
{
    uint32_t sysloc_property_id;
    uint32_t num_sysloc_property;
    TEST_CMDC_SYSLOC_PROP_TYPE_MAP *sysloc_prop;
}TEST_CMDC_SYSLOC_TYPE_MAP;
typedef struct test_cmdc_sysloc_mapping_t
{
    uint32_t num_sysloc_maps;
    TEST_CMDC_SYSLOC_TYPE_MAP *sysloc_map;
}TEST_CMDC_SYSLOC_MAP;
/**********************************************************************************
                             FUNCTIONS PROTOTYPES
**********************************************************************************/

/**
* @brief Get the object map structure for object type
*
* @param[in] object_type
* @param[out] object_map
*
* @retval
*
*/
SYSTEM_STATUS test_cmdc_map_GetObjectMap(uint32_t   object_type,
                           TEST_CMDC_OBJECT_MAP   **object_map);

/**
* @brief Get the property map structure for object type and property id
*
* @param[in] object_type
* @param[in] prop_id
* @param[] prop_map
*
* @retval
*
*/
SYSTEM_STATUS test_cmdc_map_GetPropertyMap(uint32_t    object_type,
                             uint32_t                prop_id,
                             TEST_CMDC_PROPERTY_MAP **prop_map);

/**
* @brief Get the exact sub object type for given parent and child object types
*
* @param[in] parent_object_type
* @param[in] child_object_type
* @param[out] act_child_object_type
*
* @retval
*
*/
SYSTEM_STATUS test_cmdc_map_GetSubObjectType(uint32_t	parent_object_type,
                            uint32_t  child_object_type,
                        	uint32_t  **act_child_object_type);

/**
* @brief Get the the enum value for given xml_string
*
* @param[in] property_id
* @param[in] xml_string
* @param[out] property_in_integer
*
* @retval
*
*/
    SYSTEM_STATUS test_cmdc_map_GetStringEnumMap(uint32_t   property_id,
                                                        uint8_t *xml_string,uint32_t *enum_value);

/**
* @brief Get the sysloc properties and their types for given sysloc property
*
* @param[in] sysloc_property_id
* @param[out] sysloc_map
*
* @retval
*
*/
SYSTEM_STATUS test_cmdc_map_GetSyslocMap(uint32_t	sysloc_property_id,
                        	TEST_CMDC_SYSLOC_TYPE_MAP   **sysloc_map);

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _TEST_CMDC_BB_MAPPINGS_H */

