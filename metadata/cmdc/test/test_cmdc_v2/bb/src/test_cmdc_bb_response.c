#include <stdlib.h>
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "diag_log.h"


#include "systemconfig.h"
#include "systemutil_xml.h"

#include "test_cmdc_bb_response.h"

#include "test_cmdc_bb_common.h"

#include "test_cmdc_bb_cfg.h"

#include "test_cmdc_bb_xml.h"

#include "test_cmdc_bb_mappings.h"




typedef SYSTEM_STATUS(*TEST_CMDC_VERIFY_PROPERTY_HANDLER)(uint32_t prop_id,
                                                 uint32_t num_elmts,
                                                 CMDC_API_Object_Handle  object,
                                                 TEST_CMDC_OBJECT_HANDLE expected_object,
                                                 uint32_t object_type);




static SYSTEM_STATUS test_cmdc_VerifyPropertyByType(uint32_t object_type,
                                        CMDC_API_Object_Handle  object,
                                        TEST_CMDC_OBJECT_HANDLE expected_object,
                                        uint32_t                num_props,
                                        uint32_t                *prop_ids);
static TEST_CMDC_PROPERTY_TYPE test_cmdc_GetPropertyType(uint32_t object_type,uint32_t prop_id);
static void test_cmdc_PrintPropertyName(uint32_t object_type,uint32_t prop_id);
static SYSTEM_STATUS test_cmdc_VerifyInteger(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifyInteger64(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifyString(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifyBoolean(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifySystemTime(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifySysLoc(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);
static SYSTEM_STATUS test_cmdc_VerifySysLang(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type);

SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE hdl, uint8_t **string);


void test_cmdc_StrTok_Free(uint8_t **str,uint32_t num_elmts);

TEST_CMDC_VERIFY_PROPERTY_HANDLER f_test_cmdc_VerifyPropertyHandler[] =
{
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifyInteger,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifyString,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifyBoolean,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifySystemTime,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifySysLoc,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifyInteger64,
    (TEST_CMDC_VERIFY_PROPERTY_HANDLER)test_cmdc_VerifySysLang
};



/**********************************************************************************
                                PUBLIC FUNCTIONS DEFINITIONS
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
SYSTEM_STATUS TEST_CMDC_OpenTestResults(uint8_t                 *filename,
                              TEST_CMDC_RESULT_HANDLE *results_handle)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC("TEST_CMDC_OpenTestResults");

    do
    {
        CMDC_TEST_ERROR(("filename = %s", filename));
        if(NULL == filename)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : Invalid file name"));
            break;
        }
        status =  test_cmdc_cfg_OpenConfigFile(filename,results_handle);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : test_cmdc_cfg_OpenConfigFile Failed\n"));
            break;
        }
        status = TEST_CMDC_STATUS_OK;
       }while(0);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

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
                               CMDC_API_Object_Handle  parent_obj_hdl,
                               uint32_t   parent_type,
                               uint32_t                object_type,
                               uint32_t                index_expected,
                               uint32_t                *num_objects,
                               CMDC_API_Object_Handle  *child_obj_hdls)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t num_exp_objs = 0;
    uint32_t num_act_objs = 0;
    uint32_t *act_obj_type = NULL;

    CMDC_TEST_DECLARE_FUNC("TEST_CMDC_VerifyNumObjects");

    do
    {
        /*Get the expected num of objects from config file*/
        status = test_cmdc_cfg_GetNumChildObjects(test_result,parent_type,object_type,index_expected,&num_exp_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : test_cmdc_cfg_GetNumChildObjects Failed"));
            break;
        }
        status = test_cmdc_map_GetSubObjectType(parent_type,object_type,&act_obj_type);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : test_cmdc_map_GetSubObjectType Failed"));
            break;
        }
        /*Get the actual num of objects using CMDC API*/
        status = CMDC_API_Get_PropertyCount(parent_obj_hdl,(uint32_t)act_obj_type,&num_act_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(CMDC_API_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : CMDC_API_Get_PropertyCount Failed"));
            break;
        }
        CU_ASSERT_EQUAL(num_act_objs,num_exp_objs);
        *num_objects = num_act_objs;
        if(num_exp_objs != num_act_objs)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : Expected Num Of Objs and Actual Num Of Objs are not equal: num_act_objs:%d \t|\t num_exp_objs:%d",num_act_objs,num_exp_objs));
        }
        /*Get the object handles*/
        if((status = CMDC_API_Get_PropertyObject(parent_obj_hdl,(uint32_t)act_obj_type,0,num_objects,child_obj_hdls)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB : CMDC_API_Get_PropertyObject Failed"));
            break;
        }
        status = TEST_CMDC_STATUS_OK;
    }while(0);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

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
                                   uint32_t                index_expected)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint8_t unique_prop[TEST_CMDC_MAX_KEY_LENGTH] = {0};
    TEST_CMDC_OBJECT_HANDLE *expected_object = NULL;
    TEST_CMDC_XML_HANDLE  xml_handle = NULL;

    CMDC_TEST_DECLARE_FUNC("TEST_CMDC_VerifyResponseObject");

    do
       {
        status = test_cmdc_cfg_GetObjectUniquePropString(test_result,object_type,index_expected,unique_prop);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_cfg_GetObjectUniquePropString Failed"));
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_cfg_GetObjectUniquePropString Passed"));
        status = test_cmdc_xml_OpenXML((uint32_t)object_type,&xml_handle);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_OpenXML Failed"));
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_OpenXML Passed"));
        status = test_cmdc_xml_GetXMLObject(xml_handle,unique_prop,&expected_object);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetXMLObject Failed"));
            test_cmdc_xml_CloseXML(xml_handle);
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetXMLObject Passed"));
        status = test_cmdc_VerifyPropertyByType(object_type,object,(TEST_CMDC_OBJECT_HANDLE)expected_object,num_props,prop_ids);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_VerifyPropertyByType Failed : Closing XML File"));
        }
        else
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_VerifyPropertyByType Passed : Closing XML File"));
        }
        test_cmdc_xml_CloseXML(xml_handle);
        }while(0);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}
#if 0
#ifdef TEST_CMDC_DISABLE_VALIDATION
SYSTEM_STATUS TEST_CMDC_VerifyResponseObject(TEST_CMDC_RESULT_HANDLE test_result,
                                   CMDC_API_Object_Handle  object,
                                   uint32_t                object_type,
                                   uint32_t                num_props,
                                   uint32_t               *prop_ids,
                                   uint32_t                index_expected)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_PROPERTY_TYPE prop_type;
    uint32_t num_elmts = 0;
    uint32_t ii;

    CMDC_TEST_DECLARE_FUNC("TEST_CMDC_VerifyResponseObject");

    do
    {
        for(ii = 0;ii < num_props;ii++)
        {
            status = CMDC_API_Get_PropertyCount(object,prop_ids[ii],&num_elmts);
            if(TEST_CMDC_STATUS_OK != status)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyCount Failed"));
                break;
            }
            prop_type = test_cmdc_GetPropertyType(object_type,prop_ids[ii]);
            if(TEST_CMDC_PROPERTY_TYPE_UNKNOWN != prop_type)
            {
                switch(prop_type)
                {
                    case TEST_CMDC_PROPERTY_TYPE_INTEGER:
                        {
                            uint32_t int_prop_value = 0;

                            status = CMDC_API_Get_PropertyInt(object,prop_ids[ii],0,&num_elmts,&int_prop_value);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
                                break;
                            }

                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                            CMDC_TEST_DEBUG(("Actual Integer Value : %d\n",int_prop_value));
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        }
                        break;

                    case TEST_CMDC_PROPERTY_TYPE_STRING:
                        {
                            SYSTEMSTRING_Handle string_prop_value = NULL;
                            uint8_t *string_prop_string = NULL;

                            status = CMDC_API_Create_PropertyString(object,prop_ids[ii],0,&num_elmts,&string_prop_value);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
                                break;
                            }
                            /*Convert SYSTEMSTRING_Handle to uint8_t * */
                            status = test_cmdc_GetStringFromHandle(string_prop_value, &string_prop_string);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Cmdc_GetStringFromHandle Failed"));
                                break;
                            }
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                            CMDC_TEST_DEBUG(("Actual String Value : %s\n",string_prop_string));
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        }
                        break;

                    case TEST_CMDC_PROPERTY_TYPE_BOOLEAN:
                        {
                            CMDC_API_Boolean_Type_t bool_prop_value;

                            status = CMDC_API_Get_PropertyBool(object,prop_ids[ii],0,&num_elmts,&bool_prop_value);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyBool Failed"));
                                break;
                            }
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                            CMDC_TEST_DEBUG(("Actual Bool Property Value : %d\n",bool_prop_value));
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        }
                        break;

                    case TEST_CMDC_PROPERTY_TYPE_SYSTIME:
                        {
                            SYSTEMTIME_TIMEDATE time_prop_value = 0;

                            status = CMDC_API_Create_PropertyTime(object,prop_ids[ii],0,&num_elmts,&time_prop_value);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
                                break;
                            }
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                            CMDC_TEST_DEBUG(("Actual SystemTime Value : %d\n",time_prop_value));
                            CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        }
                        break;

                    case TEST_CMDC_PROPERTY_TYPE_SYSLOC:
                        {
                            SYSTEMLOCATOR_Handle sysloc_prop_value = 0;
                            TEST_CMDC_SYSLOC_TYPE_MAP *sysloc_map = NULL;
                            uint8_t act_prop_string[TEST_CMDC_MAX_SYSLOC_STRING_SIZE] = {0};
                            uint32_t act_prop_int = 0;
                            int i;

                            /*Retrieve actual value of Sysloc property from CMDC*/
                            status = CMDC_API_Create_PropertyLocator(object,prop_ids[ii],0,&num_elmts,&sysloc_prop_value);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Create_PropertyLocator Failed"));
                                break;
                            }
                            /*Retrieve Actual sysloc value from SYSTEMLOCATOR_Handle*/
                            status = test_cmdc_map_GetSyslocMap(prop_ids[ii],&sysloc_map);
                            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
                            if(TEST_CMDC_STATUS_OK != status)
                            {
                                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_map_GetSyslocMap Failed"));
                                break;
                            }
                            for(i = 0;i < sysloc_map->num_sysloc_property;i++)
                            {
                                if(TEST_CMDC_PROPERTY_TYPE_STRING == sysloc_map->sysloc_prop[i].property_type)
                                {
                                    status = SYSTEMLOCATOR_GetStringProperty(sysloc_prop_value,sysloc_map->sysloc_prop[i].sysloc_property,TEST_CMDC_MAX_SYSLOC_STRING_SIZE,act_prop_string);
                                    CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
                                    if(SYSTEMLOCATOR_STATUS_OK != status)
                                    {
                                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMLOCATOR_GetStringProperty Failed"));
                                        break;
                                    }
                                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                                    CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                                    CMDC_TEST_DEBUG(("Actual Sysloc String Value : %s\n",act_prop_string));
                                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                                }
                                else if(TEST_CMDC_PROPERTY_TYPE_INTEGER == sysloc_map->sysloc_prop[i].property_type)
                                {
                                    status = SYSTEMLOCATOR_GetIntegerProperty(sysloc_prop_value,sysloc_map->sysloc_prop[i].sysloc_property,&act_prop_int);
                                    CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
                                    if(SYSTEMLOCATOR_STATUS_OK != status)
                                    {
                                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMLOCATOR_GetIntegerProperty Failed"));
                                        break;
                                    }
                                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                                    CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC Output"));
                                    CMDC_TEST_DEBUG(("Actual Sysloc Integer Value : %d\n",act_prop_int));
                                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                                }
                            }
                        }
                        break;
                    default:
                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Invalid Property Type"));
                        break;
                }
            }
            /*Print the property name*/
            test_cmdc_PrintPropertyName(object_type,prop_ids[ii]);
        }
    }while(0);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}
#endif
#endif
/**
* @brief Close test resluts.
*
* @param[in] results_handle      The handle to the test results.
*
* @retval   0 if the test results were opened.
*           -1 Otherwise.
*/
SYSTEM_STATUS TEST_CMDC_CloseTestResults(TEST_CMDC_RESULT_HANDLE results_handle)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC("TEST_CMDC_CloseTestResults");

    status = test_cmdc_cfg_CloseConfigFile((TEST_CMDC_RESULT_HANDLE *)results_handle);
    CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB : test_cmdc_cfg_CloseConfigFile Failed\n"));
    }
    else
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB : test_cmdc_cfg_CloseConfigFile Passed\n"));
        status = TEST_CMDC_STATUS_OK;
    }
    CMDC_TEST_FUNC_EXIT(status);
    return status;
}
/**********************************************************************************
                                STATIC FUNCTIONS DEFINITIONS
**********************************************************************************/
static SYSTEM_STATUS test_cmdc_VerifyPropertyByType(uint32_t object_type,
                                            CMDC_API_Object_Handle  object,
                                            TEST_CMDC_OBJECT_HANDLE expected_object,
                                            uint32_t                num_props,
                                            uint32_t                *prop_ids)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_PROPERTY_TYPE prop_type;
    uint32_t num_elmts = 0;
    uint32_t ii;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifyPropertyByType");

    do
    {
        for(ii = 0;ii < num_props;ii++)
        {
            status = CMDC_API_Get_PropertyCount(object,prop_ids[ii],&num_elmts);
            CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
            if(CMDC_API_STATUS_OK != status)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyCount Failed"));
                break;
            }
            prop_type = test_cmdc_GetPropertyType(object_type,prop_ids[ii]);
            if(TEST_CMDC_PROPERTY_TYPE_UNKNOWN != prop_type)
            {
                status = f_test_cmdc_VerifyPropertyHandler[prop_type](prop_ids[ii],num_elmts,object,expected_object,object_type);
                if(TEST_CMDC_STATUS_OK != status)
                {
                    CMDC_TEST_ERROR(("TEST_CMDC_BB : f_test_cmdc_VerifyPropertyHandler Failed\n"));
                }
            }
        }
    }while(0);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

static TEST_CMDC_PROPERTY_TYPE test_cmdc_GetPropertyType(uint32_t object_type,uint32_t prop_id)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_PROPERTY_TYPE prop_type = TEST_CMDC_PROPERTY_TYPE_UNKNOWN;
    TEST_CMDC_OBJECT_MAP *obj_map = NULL;
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetPropertyType");

    do
    {
        status = test_cmdc_map_GetObjectMap(object_type,&obj_map);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_map_GetObjectMap Failed"));
            break;
        }
        for(i = 0;i < obj_map->num_props;i++)
        {
            if(prop_id == obj_map->prop[i].id)
            {
                prop_type = obj_map->prop[i].type;
                break;
            }
        }
        if(TEST_CMDC_PROPERTY_TYPE_UNKNOWN == prop_type)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_GetPropertyType : Property doesn't exist"));
            break;
        }
    }while(0);

    CMDC_TEST_FUNC_EXIT(prop_type);
    return prop_type;
}

static void test_cmdc_PrintPropertyName(uint32_t object_type,uint32_t prop_id)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_OBJECT_MAP *obj_map = NULL;
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_PrintPropertyName");

    do
    {
        status = test_cmdc_map_GetObjectMap(object_type,&obj_map);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_map_GetObjectMap Failed"));
            break;
        }
        for(i = 0;i < obj_map->num_props;i++)
        {
            if(prop_id == obj_map->prop[i].id)
            {
                CMDC_TEST_ERROR(("*********************************************************************************************\n"));
                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : PROPERTY : %s\n",obj_map->prop[i].prop_name));
                CMDC_TEST_ERROR(("*********************************************************************************************\n"));
                break;
            }
        }
    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static SYSTEM_STATUS test_cmdc_VerifyInteger(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t *exp_prop_value;
    uint32_t *act_prop_value;
    uint32_t l_index = 0U;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifyInteger");

    do
    {
        /*Retrieve Expected value of Integer property from XML file*/
        exp_prop_value = malloc((num_elmts * sizeof(uint32_t)));
        status = test_cmdc_xml_GetInteger((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type, num_elmts, prop_id, exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
           CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetInteger Failed"));
           break;
        }
        act_prop_value = malloc((num_elmts * sizeof(uint32_t)));
        /*Retrieve actual value of Integer property from CMDC*/
        status = CMDC_API_Get_PropertyInt(object,prop_id,0,&num_elmts,&act_prop_value[0]);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
           CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
           break;
        }

        /*Validate the response*/
        for(l_index = 0U; l_index < num_elmts; l_index++)
        {
            CU_ASSERT_EQUAL(act_prop_value[l_index],exp_prop_value[l_index]);
            if(act_prop_value[l_index] != exp_prop_value[l_index])
            {
               CMDC_TEST_ERROR(("*************************************************************************************\n"));
               CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : Not an Expeccted Value"));
               CMDC_TEST_ERROR(("Expected Integer Value : %d\n",exp_prop_value[l_index]));
               CMDC_TEST_ERROR(("Actual Integer Value : %d\n",act_prop_value[l_index]));
               CMDC_TEST_ERROR(("*************************************************************************************\n"));
               break;
            }
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
            CMDC_TEST_ERROR(("Expected Integer Value : %d\n",exp_prop_value[l_index]));
            CMDC_TEST_ERROR(("Actual Integer Value : %d\n",act_prop_value[l_index]));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
        }
    }while(0);
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);
    free(exp_prop_value);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}


static SYSTEM_STATUS test_cmdc_VerifyInteger64(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    xuint64_t exp_prop_value = 0;
    xuint64_t act_prop_value = 0;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifyInteger64");

    do
    {
        /*Retrieve Expected value of Integer property from XML file*/
        status = test_cmdc_xml_GetInteger64((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type,prop_id,(xuint64_t*)&exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetInteger64 Failed"));
            break;
        }

        /*Retrieve actual value of Integer property from CMDC*/
        status = CMDC_API_Get_PropertyInt64(object,prop_id,0,&num_elmts,&act_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
            break;
        }

        /*Validate the response*/
        CU_ASSERT_EQUAL(act_prop_value,exp_prop_value);
        if(act_prop_value != exp_prop_value)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : Not an Expeccted Value"));
            CMDC_TEST_ERROR(("Expected Integer Value : %lld\n",exp_prop_value));
            CMDC_TEST_ERROR(("Actual Integer Value : %lld\n",act_prop_value));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
        CMDC_TEST_ERROR(("Expected Integer Value : %lldd\n",exp_prop_value));
        CMDC_TEST_ERROR(("Actual Integer Value : %lld\n",act_prop_value));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
    }while(0);
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

static SYSTEM_STATUS test_cmdc_VerifyString(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint8_t *exp_prop_value = NULL;
    uint8_t **exp_prop_string = NULL;
    uint8_t *act_prop_string = NULL;
    SYSTEMSTRING_Handle *act_prop_value = NULL;
    uint32_t i,val;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifyString");

    do
    {
        /*Retrieve Expected value of Integer property from XML file*/
        status = test_cmdc_xml_GetString((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type,prop_id,&exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetString Failed"));
            break;
        }
        act_prop_value = (SYSTEMSTRING_Handle *)malloc(num_elmts*sizeof(SYSTEMSTRING_Handle));
        if(NULL == act_prop_value)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : malloc Failed"));
            break;
        }
        /*Retrieve actual value of Integer property from CMDC*/
        status = CMDC_API_Create_PropertyString(object,prop_id,0,&num_elmts,act_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Create_PropertyString Failed"));
            break;
        }
        if(NULL == act_prop_value)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_PRINT(("TEST_CMDC_BB_RESP : Data Validation :"));
            CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_value));
            CMDC_TEST_ERROR(("Actual String Value : %s\n",act_prop_string));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }

        exp_prop_string = test_cmdc_StrTok(exp_prop_value,',',&num_elmts);

        for(i = 0;i < num_elmts;i++)
        {
            status = test_cmdc_GetStringFromHandle(act_prop_value[i], &act_prop_string);
            CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
            if(TEST_CMDC_STATUS_OK != status)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Cmdc_GetStringFromHandle Failed"));
                break;
            }
            if(NULL == act_prop_string)
            {
                CMDC_TEST_ERROR(("*************************************************************************************\n"));
                CMDC_TEST_PRINT(("TEST_CMDC_BB_RESP : Data Validation :"));
                CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_value));
                CMDC_TEST_ERROR(("Actual String Value(SYSTEMSTRING_Handle is not NULL but But String Lenght is 0) : %s\n",act_prop_string));
                CMDC_TEST_ERROR(("*************************************************************************************\n"));
                break;
            }
            /*Validate the response*/
            val = strcmp((char *)act_prop_string,(char *)exp_prop_string[i]);
            CU_ASSERT_EQUAL(val,0);
            if(0 != val)
            {
                CMDC_TEST_ERROR(("*************************************************************************************\n"));
                CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation: Not an Expeccted Value"));
                CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_string[i]));
                CMDC_TEST_ERROR(("Actual String Value : %s\n",act_prop_string));
                CMDC_TEST_ERROR(("*************************************************************************************\n"));
                break;
            }
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_PRINT(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
            CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_string[i]));
            CMDC_TEST_ERROR(("Actual String Value : %s\n",act_prop_string));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));

       }
        status = TEST_CMDC_STATUS_OK;
    }while(0);
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);
    /*Free Memory*/
    if(NULL != exp_prop_value)
    {
        free(exp_prop_value);
    }

    if(exp_prop_string != NULL)
    {
        test_cmdc_StrTok_Free(exp_prop_string,num_elmts);
    }

    if(NULL != act_prop_value)
    {
        for(i = 0; i < num_elmts; i++)
        {
            status = SYSTEMSTRING_Destroy(act_prop_value[i]);
            CU_ASSERT_EQUAL(status, SYSTEMSTRING_STATUS_OK);
        }
        if(SYSTEMSTRING_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMSTRING_Destroy Failed"));
        }
        else
        {
            status = TEST_CMDC_STATUS_OK;
        }
    }
    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

static SYSTEM_STATUS test_cmdc_VerifyBoolean(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    CMDC_API_Boolean_Type_t exp_prop_value;
    CMDC_API_Boolean_Type_t act_prop_value;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifyBoolean");

    do
    {
        /*Retrieve Expected value of Integer property from XML file*/
        status = test_cmdc_xml_GetBool(expected_object,object_type,prop_id,&exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetBool Failed"));
            break;
        }
        /*Retrieve actual value of Integer property from CMDC*/
        status = CMDC_API_Get_PropertyBool(object,prop_id,0,&num_elmts,&act_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyBool Failed"));
            break;
        }
        /*Validate the response*/
        CU_ASSERT_EQUAL(act_prop_value,exp_prop_value);
        if(act_prop_value != exp_prop_value)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : Not an Expeccted Value"));
            CMDC_TEST_ERROR(("Expected Bool Property Value : %d\n",exp_prop_value));
            CMDC_TEST_ERROR(("Actual Bool Property Value : %d\n",act_prop_value));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_PRINT(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
        CMDC_TEST_ERROR(("Expected Bool Property Value : %d\n",exp_prop_value));
        CMDC_TEST_ERROR(("Actual Bool Property Value : %d\n",act_prop_value));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
    }while(0);
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}
static SYSTEM_STATUS test_cmdc_VerifySystemTime(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE exp_value = 0;
    xuint64_t exp_prop_value = 0;
    SYSTEMTIME_TIMEDATE act_prop_value = 0;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifySystemTime");

    do
    {
        /*Retrieve Expected value of Integer property from XML file*/
        status = test_cmdc_xml_GetInteger64((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type,prop_id,(xuint64_t*)&exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetInteger64 Failed"));
            break;
        }

        exp_prop_value = exp_prop_value + 500U;

        exp_value = (SYSTEMTIME_TIMEDATE)(exp_prop_value/1000);

        /*Retrieve actual value of Integer property from CMDC*/
        status = CMDC_API_Create_PropertyTime(object,prop_id,0,&num_elmts,&act_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Get_PropertyInt Failed"));
            break;
        }
        /*Validate the response*/
        CU_ASSERT_EQUAL(act_prop_value,exp_value);
        if(act_prop_value != exp_value)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : Not an Expeccted Value"));
            CMDC_TEST_ERROR(("Expected SystemTime Value : %d\n",exp_value));
            CMDC_TEST_ERROR(("Actual SystemTime Value : %d\n",act_prop_value));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
        CMDC_TEST_ERROR(("Expected SystemTime Property Value : %d\n",exp_value));
        CMDC_TEST_ERROR(("Actual SystemTime Property Value : %d\n",act_prop_value));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
    }while(0);
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}
static SYSTEM_STATUS test_cmdc_VerifySysLoc(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint8_t *exp_prop_value = NULL;
    SYSTEMLOCATOR_Handle act_prop_value = 0;
    SYSTEMLOCATOR_Protocol protocol = 0;
    TEST_CMDC_SYSLOC_TYPE_MAP *sysloc_map = NULL;
    uint32_t i;
    uint8_t act_prop_string[TEST_CMDC_MAX_SYSLOC_STRING_SIZE] = {0};
    uint32_t act_prop_int = 0;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifySysLoc");

    do
    {
        /*Retrieve Expected value of Sysloc property from XML file*/
        status = test_cmdc_xml_GetSysLoc((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type,prop_id,&exp_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetSysLoc Failed"));
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetSysLoc Passed"));
        /*Retrieve actual value of Sysloc property from CMDC*/
        status = CMDC_API_Create_PropertyLocator(object,prop_id,0,&num_elmts,&act_prop_value);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Create_PropertyLocator Failed"));
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Create_PropertyLocator Passed : %d\n",act_prop_value));
        status = SYSTEMLOCATOR_GetProtocol(act_prop_value, &protocol);
        if(SYSTEMLOCATOR_STATUS_OK != status)
        {
           CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMLOCATOR_GetProtocol Failed"));
            break;
        }
        CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

        /*Retrieve Actual sysloc value from SYSTEMLOCATOR_Handle*/
        status = test_cmdc_map_GetSyslocMap(prop_id,&sysloc_map);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_map_GetSyslocMap Failed"));
            break;
        }

        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_map_GetSyslocMap Passed"));
        for(i = 0;i < sysloc_map->num_sysloc_property;i++)
        {
            if(protocol == sysloc_map->sysloc_prop[i].sysloc_protocal)
            {
                if(TEST_CMDC_PROPERTY_TYPE_STRING == sysloc_map->sysloc_prop[i].property_type)
                {
                    status = SYSTEMLOCATOR_GetStringProperty(act_prop_value,sysloc_map->sysloc_prop[i].sysloc_property,TEST_CMDC_MAX_SYSLOC_STRING_SIZE,act_prop_string);
                    CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
                    if(SYSTEMLOCATOR_STATUS_OK != status)
                    {
                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMLOCATOR_GetStringProperty Failed"));
                        break;
                    }

                    if(0 != strcmp((char *)act_prop_string,(char *)exp_prop_value))
                    {
                        CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation: Not an Expeccted Value"));
                        CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_value));
                        CMDC_TEST_ERROR(("Actual String Value : %s\n",act_prop_string));
                        CMDC_TEST_ERROR(("*************************************************************************************\n"));
                        break;
                    }
                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                    CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
                    CMDC_TEST_ERROR(("Expected Sysloc String Value : %s\n",exp_prop_value));
                    CMDC_TEST_ERROR(("Actual Sysloc String Value : %s\n",act_prop_string));
                    CMDC_TEST_ERROR(("*************************************************************************************\n"));

                    status = TEST_CMDC_STATUS_OK;
                }
                else if(TEST_CMDC_PROPERTY_TYPE_INTEGER == sysloc_map->sysloc_prop[i].property_type)
                {
                    status = SYSTEMLOCATOR_GetIntegerProperty(act_prop_value,sysloc_map->sysloc_prop[i].sysloc_property,&act_prop_int);
                    CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
                    if(SYSTEMLOCATOR_STATUS_OK != status)
                    {
                        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMLOCATOR_GetIntegerProperty Failed"));
                        break;
                    }
                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                    CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation"));
                    CMDC_TEST_ERROR(("Expected Sysloc Integer Value : %s\n",exp_prop_value));
                    CMDC_TEST_ERROR(("Actual Sysloc Integer Value : %d\n",act_prop_int));
                    CMDC_TEST_ERROR(("*************************************************************************************\n"));
                     status = TEST_CMDC_STATUS_OK;
                }
                else
                {
                    /*MISRA*/
                }
            }
        }
        SYSTEMLOCATOR_Delete(act_prop_value);
        #if 0
        /*Validate the response*/
        CU_ASSERT_EQUAL(act_prop_value,exp_prop_value);
        if(act_prop_value != exp_prop_value)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation : Not an Expeccted Value"));
            CMDC_TEST_DEBUG(("Expected Sysloc Value : %d\n",exp_prop_value));
            CMDC_TEST_DEBUG(("Actual Sysloc Value : %d\n",act_prop_value));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation"));
        CMDC_TEST_DEBUG(("Expected Sysloc Value : %s\n",exp_prop_value));
        CMDC_TEST_DEBUG(("Actual Sysloc Value : %d\n",act_prop_value));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        #endif
    }while(0);
    if(NULL != exp_prop_value)
    {
        free(exp_prop_value);
    }
    /*Print the property name*/
    test_cmdc_PrintPropertyName(object_type,prop_id);

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

static SYSTEM_STATUS test_cmdc_VerifySysLang(uint32_t prop_id,
                                    uint32_t num_elmts,
                                    CMDC_API_Object_Handle object,
                                    TEST_CMDC_OBJECT_HANDLE expected_object,
                                    uint32_t object_type)
{

    SYSTEM_STATUS           status = TEST_CMDC_STATUS_FAILED;
    uint8_t                 *exp_prop_lang_str = NULL;
    SYSTEMLANG_ISO639       *act_prop_lang = NULL;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;
    uint8_t                 act_lang_str[4] = "";
    uint32_t                val = 0U;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_VerifySysLang");

    do
    {
        /*Retrieve Expected value of syslang property from XML file*/
        status = test_cmdc_xml_GetString((TEST_CMDC_OBJECT_HANDLE)expected_object, object_type, prop_id, &exp_prop_lang_str);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : test_cmdc_xml_GetString Failed"));
            break;
        }

        act_prop_lang = (SYSTEMLANG_ISO639 *)malloc(num_elmts*sizeof(SYSTEMLANG_ISO639));

        if(NULL == act_prop_lang)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : malloc Failed"));
            break;
        }

        /*Retrieve actual value of syslang property from CMDC*/
        status = CMDC_API_Create_PropertyLang(object, prop_id, 0, &num_elmts, act_prop_lang);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : CMDC_API_Create_PropertyLang Failed"));
            break;
        }

        if (SYSTEMLANG_GetIso639Code(*act_prop_lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_GetIso639Code failed"));
            status = TEST_CMDC_STATUS_FAILED;
            break;
        }
        else
        {
            (void)snprintf((char *)act_lang_str, 4, "%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
        }

        val = strcasecmp((char *)act_lang_str, (char *)exp_prop_lang_str);
        CU_ASSERT_EQUAL(val,0);
        if(0 != val)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : Data Validation: Not an Expeccted Value"));
            CMDC_TEST_ERROR(("Expected SysLang Value : %s\n",exp_prop_lang_str));
            CMDC_TEST_ERROR(("Actual SysLang Value : %s\n",act_lang_str));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }

        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_PRINT(("TEST_CMDC_BB_RESP : Data Validation : SUCCESS"));
        CMDC_TEST_ERROR(("Expected SysLang Value : %s\n",exp_prop_lang_str));
        CMDC_TEST_ERROR(("Actual SysLang Value : %s\n",act_lang_str));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));

        status = TEST_CMDC_STATUS_OK;

    }while(0);

    if(NULL != act_prop_lang)
    {
        free(act_prop_lang);
    }

    CMDC_TEST_FUNC_EXIT(status);
    return status;

}


SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE hdl, uint8_t **string)
{
    SYSTEM_STATUS   status = TEST_CMDC_STATUS_FAILED;
    uint32_t        byte_length = 0, actual_length = 0;
    uint8_t         *str = NULL;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_GetStringFromHandle\n"));
    do
    {
        status = SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &byte_length);
        CU_ASSERT_EQUAL(status,SYSTEMSTRING_STATUS_OK);

        if(SYSTEMSTRING_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMSTRING_GetByteLength failed\n"));
            break;
        }
        else if (byte_length == 0)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : String is NULL\n"));
            status = TEST_CMDC_STATUS_OK;
            break;
        }
        else
        {
            /*MISRA*/
        }
        if ((str = (uint8_t*)malloc((byte_length + 1))) == NULL)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : malloc failed; size = %d\n", (byte_length + 1)));
            break;
        }
        status = SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, byte_length, &actual_length, str);
        CU_ASSERT_EQUAL(status,SYSTEMSTRING_STATUS_OK);
        if(SYSTEMSTRING_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_RESP : SYSTEMSTRING_GetBytes failed\n"));
            break;
        }
        if(*(str + actual_length) != '\0')
        {
            *(str + actual_length) = '\0';
        }
        *string = (uint8_t*)malloc((strlen((char *)str)+1)*sizeof(uint8_t));
        if(NULL != *string)
        {
            strcpy((char *)*string, (char *)str);
        }
        status = TEST_CMDC_STATUS_OK;
    }while(0);
    if(NULL != str)
    {
        free(str);
    }
    CMDC_TEST_FUNC_EXIT (status);
    return status;
}



void test_cmdc_StrTok_Free(uint8_t **str,uint32_t num_elmts)
{
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_StrTok_Free"));

    for(i = 0;i < num_elmts; i++)
    {
        free(str[i]);
    }
    free(str);

    CMDC_TEST_FUNC_EXIT (0U);
}

