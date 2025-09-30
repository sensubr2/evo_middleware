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

#include <stdint.h>

#include "cmdc_api.h"
#include "cmdc_property.h"

#include "systemconfig.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_cfg.h"
#include "test_cmdc_bb_mappings.h"
//#include "cmdc_test.h"

#define TEST_CMDC_MAX_SECTION_LENGTH    50


/**********************************************************************************
                                FUNCTIONS
**********************************************************************************/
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
                              TEST_CMDC_RESULT_HANDLE *results_handle)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_cfg_OpenConfigFile\n"));

    do
    {
        if(NULL == filename)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : Invalid filename"));
            break;
        }
        status = SYSTEMCONFIG_OpenFile((char*)filename,(TEST_CMDC_RESULT_HANDLE *)results_handle);
        CU_ASSERT_EQUAL(status,SYSTEMCONFIG_STATUS_OK);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : SYSTEMCONFIG_OpenFile Failed"));
            break;
        }
        CMDC_TEST_DEBUG(("TEST_CMDC_BB_CFG : SYSTEMCONFIG_OpenFile Passed"));
        status = TEST_CMDC_STATUS_OK;
    }while(0);

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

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
                                     uint32_t                obj_index,
                                     uint32_t             *num_child)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
	TEST_CMDC_OBJECT_MAP *obj_map_parent = NULL, *obj_map_child = NULL;
	uint8_t cfg_section[TEST_CMDC_MAX_SECTION_LENGTH]={0};
	uint8_t cfg_key[TEST_CMDC_MAX_KEY_LENGTH]={0};
	uint32_t res = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_cfg_GetNumChildObjects\n"));
    
    do
    {
        if(NULL == num_child)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : INVALID PARAM\n"));
            break;
        }
        status = test_cmdc_map_GetObjectMap(parent_obj_type,&obj_map_parent);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : test_cmdc_GetObjectMap Failed\n"));    
            break;
        }
        /*Format the section thats needs to be looked into config file*/
        res= sprintf((char *)cfg_section,"%s_%d",obj_map_parent->cfg_section,obj_index);
        if(res < 0)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG :Formation fo section failed"));
            break;
        }
        #if 0
        /*Retrieve key thats needs to be looked into config file*/
        cfg_key = obj_map->unique_prop->tag;
        #endif
        status = test_cmdc_map_GetObjectMap(obj_type,&obj_map_child);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : test_cmdc_GetObjectMap Failed\n"));
            break;
        }        
        /*Format the key thats needs to be looked into config file*/
        res = sprintf((char *)cfg_key,"NUM_%s_OBJECTS",obj_map_child->cfg_section);
        if(res < 0)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG :Formation fo key failed"));            
            break;
        }
        /*Retrieve the Key Value*/
        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,(char*)cfg_section,(char*)cfg_key,num_child);
        CU_ASSERT_EQUAL(status,SYSTEMCONFIG_STATUS_OK);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG :SYSTEMCONFIG_GetIntegerValue failed"));
            break;
        }
        status = TEST_CMDC_STATUS_OK;
    }while(0);
    CMDC_TEST_FUNC_EXIT (status);
    return status;
}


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
                                            uint8_t               *unique_prop)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_OBJECT_MAP *obj_map = NULL;
    uint8_t cfg_section[TEST_CMDC_MAX_SECTION_LENGTH]={0};
    uint8_t* cfg_key = NULL;
    uint32_t cfg_key_len = TEST_CMDC_MAX_KEY_LENGTH;
    uint32_t res = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_cfg_GetObjectUniquePropString\n"));

    do
    {
        if(NULL == unique_prop)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : INVALID PARAM\n"));
            break;
        }
        status = test_cmdc_map_GetObjectMap(obj_type,&obj_map);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : test_cmdc_GetObjectMap Failed\n"));
            break;
        }
        /*Format the section thats needs to be looked into config file*/
        res = sprintf((char *)cfg_section,"%s_%d",obj_map->cfg_section,obj_index);
        if(res < 0)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG :Formation fo section failed"));
            break;
        }

        /*Retrieve key thats needs to be looked into config file*/
        cfg_key = obj_map->unique_prop.tag;
        /*Retrieve the Key Value*/
        status = SYSTEMCONFIG_GetStringValue(cfg_handle,(char*)cfg_section,(char*)cfg_key,(uint32_t*)&cfg_key_len,(char*)unique_prop);
        CU_ASSERT_EQUAL(status,SYSTEMCONFIG_STATUS_OK);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG :SYSTEMCONFIG_GetStringValue failed"));
            break;
        }
        status = TEST_CMDC_STATUS_OK;
    }while(0);

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

/**
* @brief Close test resluts.
*
* @param[in] results_handle      The handle to the test results.
*
* @retval   0 if the test results were opened.
*           -1 Otherwise.
*/
SYSTEM_STATUS test_cmdc_cfg_CloseConfigFile(TEST_CMDC_RESULT_HANDLE *results_handle)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_cfg_CloseConfigFile\n"));

    do
    {
        if(NULL == results_handle)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : Invalid filename"));
            break;
        }
        status = SYSTEMCONFIG_CloseFile((SYSTEMCONFIG_HANDLE)results_handle);
        CU_ASSERT_EQUAL(status,SYSTEMCONFIG_STATUS_OK);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_CFG : SYSTEMCONFIG_CloseFile Failed"));
            break;
        }
        CMDC_TEST_DEBUG(("TEST_CMDC_BB_CFG : SYSTEMCONFIG_CloseFile Passed"));
        status = TEST_CMDC_STATUS_OK;
    }while(0);

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

