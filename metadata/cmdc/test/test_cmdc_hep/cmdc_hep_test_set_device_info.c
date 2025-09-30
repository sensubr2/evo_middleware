#include "cmdc_hep_test.h"

static void cmdc_hep_test_set_device_info_success(void);
static void cmdc_hep_test_set_device_info_with_NULL_param(void);
static void cmdc_hep_test_set_device_info_with_zero_num_filter_param(void);
static void cmdc_hep_test_set_device_info_with_invalid_device_household_id(void);
static void cmdc_hep_test_set_device_info_without_cmdc_hep_init(void);

static void cmdc_hep_test_set_device_info_success(void)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     household_id;
    SYSTEMSTRING_Handle     device_id;
    char                    householdStr[] = "12345";
    char                    deviceStr[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;
    CMDC_HEP_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_success"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceStr, (uint16_t)strlen((char *)deviceStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &device_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)householdStr, (uint16_t)strlen((char *)householdStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &household_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        num_dev_prop = 2;

        device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

        device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
        device_info[0].num_of_device_values = 1;
        device_info[0].device_property_value.str_handles = &household_id;

        device_info[1].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        device_info[1].num_of_device_values = 1;
        device_info[1].device_property_value.str_handles = &device_id;

        status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
        }

        SYSTEMSTRING_Destroy(device_id);
        SYSTEMSTRING_Destroy(household_id);
        free(device_info);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_device_info_with_invalid_value(void)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     household_id;
    SYSTEMSTRING_Handle     device_id;
    char                    householdStr[] = "12345";
    char                    deviceStr[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;
    CMDC_HEP_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_success"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceStr, (uint16_t)strlen((char *)deviceStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &device_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)householdStr, (uint16_t)strlen((char *)householdStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &household_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        num_dev_prop = 2;

        device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

        device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
        device_info[0].num_of_device_values = 1;
        device_info[0].device_property_value.str_handles = &household_id;

        device_info[1].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        device_info[1].num_of_device_values = 1;
        device_info[1].device_property_value.str_handles = &device_id;

        status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
        }
        /* Setting second time to hit the free code */
        status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);

        /* Setting invalid to free the previous valid value */
        status = CMDC_HEP_API_SetDeviceInfo(0, device_info);

        /* To hit the default value */
        device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_UNDEF;
        device_info[0].num_of_device_values = 1;
        device_info[0].device_property_value.str_handles = &household_id;        

        status = CMDC_HEP_API_SetDeviceInfo(1, device_info);

        SYSTEMSTRING_Destroy(device_id);
        SYSTEMSTRING_Destroy(household_id);
        free(device_info);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);



    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}


static void cmdc_hep_test_set_device_info_with_NULL_param(void)
{
    SYSTEM_STATUS           status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_with_NULL_param"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_SetDeviceInfo(2, NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_device_info_with_zero_num_filter_param(void)
{
    SYSTEM_STATUS           status;
    char                    householdStr[] = "12345";
    char                    deviceStr[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    CMDC_HEP_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;
    uint32_t                i;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_with_zero_num_filter_param"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    else
    {
        num_dev_prop = 2;

        device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

        device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
        device_info[0].num_of_device_values = 1;
        device_info[0].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));
       
       if (SYSTEMSTRING_CreateLong((const uint8_t *)householdStr, (uint16_t)strlen((char *)householdStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(device_info[0].device_property_value.str_handles[0])) != SYSTEMSTRING_STATUS_OK)
       {
           CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
       }

        device_info[1].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        device_info[1].num_of_device_values = 1;
        device_info[1].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));
        
        if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceStr, (uint16_t)strlen((char *)deviceStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(device_info[1].device_property_value.str_handles[0])) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        }

        status = CMDC_HEP_API_SetDeviceInfo(0, device_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
        }

    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    SYSTEMSTRING_Destroy(device_info[0].device_property_value.str_handles[0]);
    SYSTEMSTRING_Destroy(device_info[1].device_property_value.str_handles[0]);
    
    for(i =0;i < num_dev_prop;i++)
    {
        free(device_info[i].device_property_value.str_handles);
    }
    free(device_info);

    status = CMDC_HEP_API_Terminate();

    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }
       
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_device_info_with_invalid_device_household_id(void)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     household_id = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle     device_id = SYSTEMSTRING_NULL_HANDLE;
    CMDC_HEP_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_with_invalid_device_household_id"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    num_dev_prop = 2;

    device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

    device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
    device_info[0].num_of_device_values = 1;
    device_info[0].device_property_value.str_handles = &household_id;

    device_info[1].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
    device_info[1].num_of_device_values = 1;
    device_info[1].device_property_value.str_handles = &device_id;

    status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    free(device_info);

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_device_info_without_cmdc_hep_init(void)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_DeviceInfo_t    *device_info = (CMDC_HEP_API_DeviceInfo_t*)0x1;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_device_info_without_hep_init"));

    status = CMDC_HEP_API_SetDeviceInfo(1, device_info);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
    }
    else    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "SET DEVICE INFO SUCCESS",
    "SET DEVICE INFO WITH NULL PARAM",
    "SET DEVICE INFO WITH ZERO NUM OF DEV PROPS",
    "SET DEVICE INFO WITH INVALID DEVICE AND HOUSEHOLD IDs",
    "SET DEVICE INFO WITHOUT CMDC_HEP INIT",
    "SET DEVICE INFO MULTIPLE SET"
};

static const CU_TestFunc gSetDeviceInfoTestsArr[] =
{
    cmdc_hep_test_set_device_info_success,
    cmdc_hep_test_set_device_info_with_NULL_param,
    cmdc_hep_test_set_device_info_with_zero_num_filter_param,
    cmdc_hep_test_set_device_info_with_invalid_device_household_id,
    cmdc_hep_test_set_device_info_without_cmdc_hep_init,
    cmdc_hep_test_set_device_info_with_invalid_value
};

CU_ErrorCode cmdc_hep_test_add_test_suite_set_device_info(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_set_server_location"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gSetDeviceInfoTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

