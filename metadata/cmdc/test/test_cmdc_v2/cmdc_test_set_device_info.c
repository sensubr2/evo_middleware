#include "test_cmdc_v2.h"
#include "cmdc_test.h"

static void cmdc_test_set_device_info_success(void);
static void cmdc_test_set_device_info_with_NULL_param(void);
static void cmdc_test_set_device_info_with_zero_num_filter_param(void);
static void cmdc_test_set_device_info_without_cmdc_init(void);
static void cmdc_test_set_device_version_success(void);

extern void Test_Set_RegionId(void);
extern void cmdc_pb_server_set(uint32_t isNull);


static void cmdc_test_set_device_info_success(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     location_id;
    SYSTEMSTRING_Handle     device_type;
    char                    locationStr[] = "12345";
    char                    deviceTypeStr[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;
    CMDC_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;


    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_device_info_success"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }

    cmdc_pb_server_set(0);
    Test_Set_RegionId();

    if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceTypeStr, (uint16_t)strlen((char *)deviceTypeStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &device_type) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)locationStr, (uint16_t)strlen((char *)locationStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &location_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        num_dev_prop = 2;

        device_info = malloc(num_dev_prop * sizeof(CMDC_API_DeviceInfo_t));

        device_info[0].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID;
        device_info[0].num_of_device_property_values = 1;
        device_info[0].cmdc_device_property_value.str_handles = &location_id;

        device_info[1].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE;
        device_info[1].num_of_device_property_values = 1;
        device_info[1].cmdc_device_property_value.str_handles = &device_type;

        status = CMDC_API_PB_SetDeviceInfo(num_dev_prop, device_info);
        sleep(10); /* This is because the cataogue self initiated request should go on */
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
        }

        SYSTEMSTRING_Destroy(device_type);
        SYSTEMSTRING_Destroy(location_id);

        free(device_info);
    }
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_set_device_version_success(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     device_version;
    char                    deviceversionString[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;
    CMDC_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;


    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_device_version_success"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }

    cmdc_pb_server_set(0);
    Test_Set_RegionId();

    if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceversionString, (uint16_t)strlen((char *)deviceversionString), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &device_version) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        num_dev_prop = 1;

        device_info = malloc(num_dev_prop * sizeof(CMDC_API_DeviceInfo_t));

        device_info[0].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_VERSION_CODE;
        device_info[0].num_of_device_property_values = 1;
        device_info[0].cmdc_device_property_value.str_handles = &device_version;

        status = CMDC_API_PB_SetDeviceInfo(num_dev_prop, device_info);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK == status)
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
        }

        SYSTEMSTRING_Destroy(device_version);

        free(device_info);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_set_device_info_with_NULL_param(void)
{
    SYSTEM_STATUS           status;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_device_info_with_NULL_param"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init failed"));
    }

    status = CMDC_API_PB_SetDeviceInfo(2, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_set_device_info_with_zero_num_filter_param(void)
{
    SYSTEM_STATUS           status;
    char                    locationStr[] = "12345";
    char                    deviceTypeStr[] = "6789";
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    CMDC_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;
    uint32_t                i;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_device_info_with_zero_num_filter_param"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Init failed"));
    }

    if(SYSTEMLANG_NONE == default_lang)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    else
    {
        num_dev_prop = 2;

        device_info = malloc(num_dev_prop * sizeof(CMDC_API_DeviceInfo_t));

        device_info[0].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID;
        device_info[0].num_of_device_property_values = 1;
        device_info[0].cmdc_device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

       if (SYSTEMSTRING_CreateLong((const uint8_t *)locationStr, (uint16_t)strlen((char *)locationStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(device_info[0].cmdc_device_property_value.str_handles[0])) != SYSTEMSTRING_STATUS_OK)
       {
           CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
       }

        device_info[1].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE;
        device_info[1].num_of_device_property_values = 1;
        device_info[1].cmdc_device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

        if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceTypeStr, (uint16_t)strlen((char *)deviceTypeStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(device_info[1].cmdc_device_property_value.str_handles[0])) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        }

        status = CMDC_API_PB_SetDeviceInfo(0, device_info);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
        if(CMDC_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
        }

    }
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);

    SYSTEMSTRING_Destroy(device_info[0].cmdc_device_property_value.str_handles[0]);
    SYSTEMSTRING_Destroy(device_info[1].cmdc_device_property_value.str_handles[0]);

    for(i =0;i < num_dev_prop;i++)
    {
        free(device_info[i].cmdc_device_property_value.str_handles);
    }
    free(device_info);

    status = CMDC_API_PB_Terminate();

    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_Terminate failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_set_device_info_without_cmdc_init(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_OK;
    CMDC_API_DeviceInfo_t    *device_info = (CMDC_API_DeviceInfo_t*)0x1;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_device_info_without_init"));

    status = CMDC_API_PB_SetDeviceInfo(1, device_info);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
    }
    else    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "SET DEVICE INFO SUCCESS",
    "SET DEVICE INFO WITH NULL PARAM",
    "SET DEVICE INFO WITH ZERO NUM OF DEV PROPS",
    "SET DEVICE INFO WITHOUT CMDC INIT",
    "SET DEVICE VERSION SUCCESS"
};

static const CU_TestFunc gSetDeviceInfoTestsArr[] =
{
    cmdc_test_set_device_info_success,
    cmdc_test_set_device_info_with_NULL_param,
    cmdc_test_set_device_info_with_zero_num_filter_param,
    cmdc_test_set_device_info_without_cmdc_init,
    cmdc_test_set_device_version_success
};

CU_ErrorCode test_v2_cmdc_test_add_test_suite_set_device_info(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("cmdc_test_add_test_suite_set_server_location"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gSetDeviceInfoTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}



